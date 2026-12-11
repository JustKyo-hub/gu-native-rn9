// GLSL -> SPIR-V (shaderc, Vulkan 1.2 environment), descriptor layouts from the SPIR-V itself, built-in shaders.
// Ported from LAS Recomp's runtime/nvn/vulkan/shaders.c (without its post-processing passes).
#include <pthread.h>
#include <shaderc/shaderc.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "shaders.h"

extern bool maxwell_no_int64;  // (nvn/maxwell/translate.c)

void vk_shaders_init(void) {  // (compilers are per thread: check shaderc works at all)
    shaderc_compiler_t c = shaderc_compiler_initialize();
    if (!c) FATAL("shaderc_compiler_initialize failed\n");
    shaderc_compiler_release(c);
}

static shaderc_shader_kind kind_of(int stage) {
    return stage == STAGE_VERTEX ? shaderc_vertex_shader : stage == STAGE_FRAGMENT ? shaderc_fragment_shader : shaderc_compute_shader;
}

// SPIR-V disk cache: cache/spirv/<hash of stage + source>.spv, so a known shader costs a file read instead of a
// GLSL compile (the driver's pipeline cache only covers the step after this one).
static uint64_t src_hash(const char *src, size_t len, int stage) {
    uint64_t h = (0xcbf29ce484222325ull ^ (uint64_t)stage) + 3;  // + version of the post-processing (no_contraction)
    for (size_t i = 0; i < len; i++) { h ^= (uint8_t)src[i]; h *= 0x100000001B3ull; }
    return h;
}

static uint32_t *cache_load(uint64_t h, size_t *nwords) {
    char path[64];
    snprintf(path, sizeof path, "cache/spirv/%016llx.spv", (unsigned long long)h);
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t *d = n > 20 && n % 4 == 0 ? malloc((size_t)n) : NULL;
    if (d && fread(d, 1, (size_t)n, f) != (size_t)n) { free(d); d = NULL; }
    fclose(f);
    if (d && d[0] != 0x07230203) { free(d); d = NULL; }
    if (d) *nwords = (size_t)n / 4;
    return d;
}

static void cache_store(uint64_t h, const uint32_t *spv, size_t nwords) {
    static int made;
    if (!made) { made = 1; mkdir("cache", 0755); mkdir("cache/spirv", 0755); }
    char path[64], tmp[80];
    snprintf(path, sizeof path, "cache/spirv/%016llx.spv", (unsigned long long)h);
    snprintf(tmp, sizeof tmp, "%s.%llx", path, (unsigned long long)(uintptr_t)&made ^ (unsigned long long)(uintptr_t)spv);
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    bool ok = fwrite(spv, 4, nwords, f) == nwords;
    fclose(f);
    if (!ok || rename(tmp, path) != 0) remove(tmp);  // (another thread may have stored it first)
}

// Vertex shaders: every float add/sub/mul/div/fma gets NoContraction, so no compiler fuses or splits them. Depth
// pre-pass and colour pass are different shaders computing the same position, and the colour pass tests EQUAL:
// any difference in fusing leaves holes (foliage flickered black). GLSL's `precise gl_Position` only covers what
// glslang traces back from the position, which the translated register code defeats.
static bool float_arith(const uint32_t *w, uint32_t wc, uint32_t op) {
    switch (op) {
    case 127: case 129: case 131: case 133: case 136:  // FNegate FAdd FSub FMul FDiv
    case 142: case 143: case 144: case 145: case 146: case 148:  // vector/matrix products, Dot
        return true;
    case 12: return wc >= 5 && w[4] == 50;  // ExtInst GLSL.std.450 Fma
    default: return false;
    }
}

static uint32_t *no_contraction(uint32_t *spv, size_t *nwords) {
    enum { OP_DECORATE = 71, DEC_NO_CONTRACTION = 42 };
    size_t n = *nwords, insert = 0, count = 0;
    uint32_t bound = spv[3];
    uint8_t *done = calloc(bound, 1);  // already decorated (glslang does it for what it traces from precise)
    for (size_t i = 5; i < n;) {
        uint32_t wc = spv[i] >> 16, op = spv[i] & 0xFFFF;
        if (!wc) break;
        if (!insert && op >= 19 && op <= 39) insert = i;  // first type declaration: end of the annotations
        if (op == OP_DECORATE && wc >= 3 && spv[i + 2] == DEC_NO_CONTRACTION && spv[i + 1] < bound) done[spv[i + 1]] = 1;
        i += wc;
    }
    for (size_t i = 5; i < n;) {
        uint32_t wc = spv[i] >> 16, op = spv[i] & 0xFFFF;
        if (!wc) break;
        if (float_arith(spv + i, wc, op) && spv[i + 2] < bound && !done[spv[i + 2]]) count++;
        i += wc;
    }
    if (!insert || !count) { free(done); return spv; }
    uint32_t *out = malloc((n + count * 3) * 4);
    memcpy(out, spv, insert * 4);
    size_t o = insert;
    for (size_t i = 5; i < n;) {
        uint32_t wc = spv[i] >> 16, op = spv[i] & 0xFFFF;
        if (!wc) break;
        if (float_arith(spv + i, wc, op) && spv[i + 2] < bound && !done[spv[i + 2]]) {
            done[spv[i + 2]] = 1;
            out[o++] = 3u << 16 | OP_DECORATE;
            out[o++] = spv[i + 2];  // result id
            out[o++] = DEC_NO_CONTRACTION;
        }
        i += wc;
    }
    memcpy(out + o, spv + insert, (n - insert) * 4);
    *nwords = o + (n - insert);
    free(done);
    free(spv);
    return out;
}

// Include resolver for the shaders that have headers (fsr3_glsl.c): the file's text or NULL, *len set.
static shaderc_include_result *inc_resolve(void *ud, const char *requested, int type, const char *requesting, size_t depth) {
    (void)type, (void)requesting, (void)depth;
    VkGlslInclude fn = ud;
    shaderc_include_result *r = calloc(1, sizeof *r);
    size_t len = 0;
    const char *text = fn(requested, &len);
    if (!text) { r->content = "file not found"; r->content_length = 14; r->source_name = ""; return r; }  // (empty name: an error)
    r->source_name = requested, r->source_name_length = strlen(requested);
    r->content = text, r->content_length = len;
    return r;
}
static void inc_release(void *ud, shaderc_include_result *r) { (void)ud; free(r); }

// SPIR-V words of src, or NULL (error logged with the source). *nwords set on success. Thread-safe: one shaderc
// compiler per thread (a shared one behind a lock serialised all the pipeline workers).
// No spirv-opt by default: it rewrote the depth pre-pass and colour-pass vertex shaders differently enough that
// their depths stopped matching (EQUAL test: black holes in foliage), and it was most of the compile time; the
// driver optimises anyway. MHGU_VK_OPT=1 turns it back on (experiments).
// vk_glsl_to_spirv_ex adds -D macros and #include (inc); salt stands for what the includes contain, as the disk cache key.
// opt (there only) is 0 for none or 1 for spirv-opt at the size level (which strips the OpNames), whatever MHGU_VK_OPT says.
static uint32_t *glsl_compile(const char *src, size_t srclen, int stage, const char *name, const char *const *defs, int ndefs,
                              VkGlslInclude inc, uint64_t salt, int opt, size_t *nwords) {
    uint64_t h = src_hash(src, srclen, stage);
    if (ndefs || inc) {  // (plain callers keep their old keys)
        h ^= salt * 0x9E3779B97F4A7C15ull + 1 + (uint64_t)opt;
        for (int i = 0; i < ndefs; i++)
            for (const char *p = defs[i]; ; p++) { h ^= (uint8_t)*p; h *= 0x100000001B3ull; if (!*p) break; }
    }
    if (!g_vk.api12) h ^= 0x5D1F0B2C7A914E63ull;  // (SPIR-V 1.3, not 1.5: other entries in the disk cache)
    static int nocache = -1;
    if (nocache < 0) nocache = getenv("MHGU_VK_NO_SPIRV_CACHE") != NULL;
    uint64_t t0 = HITCH_ON ? plat_now_ns() : 0;
    uint32_t *out = nocache ? NULL : cache_load(h, nwords);
    if (out && HITCH_ON) hitch_add(HC_SPIRV_DISK, plat_now_ns() - t0, *nwords * 4);
    if (out) return out;
    static __thread shaderc_compiler_t comp;
    if (!comp) comp = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan,
                                           g_vk.api12 ? shaderc_env_version_vulkan_1_2 : shaderc_env_version_vulkan_1_1);
    shaderc_compile_options_set_optimization_level(o, ndefs || inc ? opt ? shaderc_optimization_level_size : shaderc_optimization_level_zero
                                                   : getenv("MHGU_VK_OPT") ? shaderc_optimization_level_performance
                                                                           : shaderc_optimization_level_zero);
    for (int i = 0; i < ndefs; i++) {
        const char *eq = strchr(defs[i], '=');
        size_t nl = eq ? (size_t)(eq - defs[i]) : strlen(defs[i]);
        shaderc_compile_options_add_macro_definition(o, defs[i], nl, eq ? eq + 1 : "1", eq ? strlen(eq + 1) : 1);
    }
    if (inc) shaderc_compile_options_set_include_callbacks(o, inc_resolve, inc_release, inc);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(comp, src, srclen, kind_of(stage), name, "main", o);
    shaderc_compile_options_release(o);
    if (shaderc_result_get_compilation_status(r) != shaderc_compilation_status_success) {
        static int nlog;
        if (nlog++ < 20) LOG("[shader] %s: GLSL compile failed:\n%s\n%s\n", name, shaderc_result_get_error_message(r), ndefs ? "" : src);
    } else {
        size_t n = shaderc_result_get_length(r);
        out = malloc(n);
        memcpy(out, shaderc_result_get_bytes(r), n);
        *nwords = n / 4;
        if (stage == STAGE_VERTEX) out = no_contraction(out, nwords);
        if (maxwell_no_int64) {  // (a shader that still asks for them would not run on such a driver)
            static int nlog;
            for (size_t i = 5; i + 1 < *nwords && (out[i] & 0xFFFF) == 17; i += 2)  // (OpCapability, first in a module)
                if (out[i + 1] == 11 && nlog++ < 5) LOG("[shader] %s still uses 64-bit integers\n", name);
        }
        if (!nocache) cache_store(h, out, *nwords);
    }
    shaderc_result_release(r);
    if (HITCH_ON) hitch_add(HC_SPIRV_COMPILE, plat_now_ns() - t0, srclen);
    return out;
}

uint32_t *vk_glsl_to_spirv(const char *src, int stage, const char *name, size_t *nwords) {
    return glsl_compile(src, strlen(src), stage, name, NULL, 0, NULL, 0, 0, nwords);
}

uint32_t *vk_glsl_to_spirv_ex(const char *src, size_t srclen, const char *name, const char *const *defs, int ndefs,
                              VkGlslInclude inc, uint64_t salt, int opt, size_t *nwords) {
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    uint32_t *r = glsl_compile(src, srclen, STAGE_COMPUTE, name, defs, ndefs, inc, salt, opt, nwords);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    LOG("[shader] %s: %s in %.1f ms\n", name, r ? "ready" : "FAILED", (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) * 1e-6);
    return r;
}

VkShaderModule vk_module(const uint32_t *spv, size_t nwords) {
    VkShaderModuleCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = nwords * 4, .pCode = spv};
    VkShaderModule m;
    return vkCreateShaderModule(g_vk.dev, &ci, NULL, &m) == VK_SUCCESS ? m : VK_NULL_HANDLE;
}

VkShaderModule vk_compile_glsl(const char *src, int stage, const char *name) {
    size_t n;
    uint32_t *spv = vk_glsl_to_spirv(src, stage, name, &n);
    if (!spv) return VK_NULL_HANDLE;
    VkShaderModule m = vk_module(spv, n);
    free(spv);
    return m;
}

// ================================================================== reflection
// Just enough SPIR-V parsing to list the descriptor bindings a module declares (set, binding, type).
enum { OP_TYPE_IMAGE = 25, OP_TYPE_SAMPLER = 26, OP_TYPE_SAMPLED_IMAGE = 27, OP_TYPE_ARRAY = 28, OP_TYPE_RUNTIME_ARRAY = 29,
       OP_TYPE_STRUCT = 30, OP_TYPE_POINTER = 32, OP_VARIABLE = 59, OP_DECORATE = 71 };
enum { DEC_BLOCK = 2, DEC_BUFFER_BLOCK = 3, DEC_BINDING = 33, DEC_SET = 34 };
enum { SC_UNIFORM_CONSTANT = 0, SC_UNIFORM = 2, SC_STORAGE_BUFFER = 12 };

int vk_reflect(const uint32_t *spv, size_t n, VkBindingInfo *out, int max) {
    if (n < 5 || spv[0] != 0x07230203) return 0;
    uint32_t bound = spv[3];
    int32_t *binding = malloc(bound * sizeof *binding), *set = malloc(bound * sizeof *set);
    uint8_t *flags = calloc(bound, 1);    // 1 Block, 2 BufferBlock
    uint32_t *op = calloc(bound, sizeof *op), *ref = calloc(bound, sizeof *ref), *sc = calloc(bound, sizeof *sc);
    for (uint32_t i = 0; i < bound; i++) binding[i] = set[i] = -1;
    for (size_t i = 5; i < n;) {
        uint32_t wc = spv[i] >> 16, o = spv[i] & 0xFFFF;
        if (!wc) break;
        const uint32_t *w = spv + i;
        if (o == OP_DECORATE && wc >= 3 && w[1] < bound) {
            if (w[2] == DEC_BINDING && wc >= 4) binding[w[1]] = (int32_t)w[3];
            else if (w[2] == DEC_SET && wc >= 4) set[w[1]] = (int32_t)w[3];
            else if (w[2] == DEC_BLOCK) flags[w[1]] |= 1;
            else if (w[2] == DEC_BUFFER_BLOCK) flags[w[1]] |= 2;
        } else if ((o == OP_TYPE_IMAGE || o == OP_TYPE_SAMPLER || o == OP_TYPE_SAMPLED_IMAGE || o == OP_TYPE_STRUCT) && wc >= 2 && w[1] < bound) {
            op[w[1]] = o;
        } else if ((o == OP_TYPE_ARRAY || o == OP_TYPE_RUNTIME_ARRAY) && wc >= 3 && w[1] < bound) {
            op[w[1]] = o;
            ref[w[1]] = w[2];
        } else if (o == OP_TYPE_POINTER && wc >= 4 && w[1] < bound) {
            op[w[1]] = o;
            sc[w[1]] = w[2];
            ref[w[1]] = w[3];
        } else if (o == OP_VARIABLE && wc >= 4 && w[2] < bound && w[1] < bound) {
            op[w[2]] = o;
            ref[w[2]] = w[1];  // pointer type
            sc[w[2]] = w[3];
        }
        i += wc;
    }
    int cnt = 0;
    for (uint32_t id = 0; id < bound && cnt < max; id++) {
        if (op[id] != OP_VARIABLE || binding[id] < 0) continue;
        uint32_t t = ref[ref[id]];  // pointee
        while (t < bound && (op[t] == OP_TYPE_ARRAY || op[t] == OP_TYPE_RUNTIME_ARRAY)) t = ref[t];
        VkDescriptorType dt;
        if (t >= bound) continue;
        if (op[t] == OP_TYPE_SAMPLED_IMAGE) dt = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        else if (op[t] == OP_TYPE_IMAGE) dt = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        else if (op[t] == OP_TYPE_SAMPLER) dt = VK_DESCRIPTOR_TYPE_SAMPLER;
        else if (op[t] == OP_TYPE_STRUCT && (sc[id] == SC_STORAGE_BUFFER || (flags[t] & 2))) dt = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        else if (op[t] == OP_TYPE_STRUCT && sc[id] == SC_UNIFORM) dt = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        else continue;
        out[cnt++] = (VkBindingInfo){(uint32_t)(set[id] < 0 ? 0 : set[id]), (uint32_t)binding[id], dt};
    }
    free(binding); free(set); free(flags); free(op); free(ref); free(sc);
    return cnt;
}

VkDescriptorSetLayout vk_set_layout(const VkBindingInfo *b, int n, uint32_t set, VkShaderStageFlags stages) {
    VkDescriptorSetLayoutBinding lb[96];
    uint32_t k = 0;
    for (int i = 0; i < n && k < 96; i++)
        if (b[i].set == set) lb[k++] = (VkDescriptorSetLayoutBinding){b[i].binding, b[i].type, 1, stages, NULL};
    VkDescriptorSetLayoutCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = k, .pBindings = lb};
    VkDescriptorSetLayout l;
    VK_CHECK(vkCreateDescriptorSetLayout(g_vk.dev, &ci, NULL, &l));
    return l;
}

// ================================================================== built-in shaders
static const char *builtin_src(const char *name, int *stage) {
    if (!strcmp(name, "present.vert")) {
        *stage = STAGE_VERTEX;
        // pv[0].x: flip (lower-left origin), pv[0].y: the window image's quarter turns (0, 1: 90 degrees, 3: 270; device.c
        // MHGU_PERF_PREROTATE: the picture sampled turned back), pv[1]: uv crop (origin, size). Fullscreen triangle; Vulkan
        // NDC y points down.
        return "#version 450\n"
               "layout(push_constant) uniform P { vec4 a; vec4 crop; } pc;\n"
               "layout(location = 0) out vec2 uv;\n"
               "void main() {\n"
               "  vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);\n"
               "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
               "  if (pc.a.y > 2.5) p = vec2(1.0 - p.y, p.x); else if (pc.a.y > 0.5) p = vec2(p.y, 1.0 - p.x);\n"
               "  vec2 u = vec2(p.x, pc.a.x > 0.5 ? 1.0 - p.y : p.y);\n"
               "  uv = pc.crop.xy + u * pc.crop.zw;\n"
               "}\n";
    }
    if (!strcmp(name, "present.frag")) {
        *stage = STAGE_FRAGMENT;
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D t;\n"
               "layout(location = 0) in vec2 uv;\n"
               "layout(location = 0) out vec4 o;\n"
               "void main() { o = vec4(texture(t, uv).rgb, 1.0); }\n";
    }
    // present.frag with the colour filter ([Colour], runtime/colour_filter.h; exec.c vk_present_draw), and present.hdr with
    // it and the HDR output's encoding (HDR10: BT.2020, SMPTE ST 2084). Push constants after the vertex stage's 32 bytes:
    // the filter's three rows (rgb weights, offset), g.x its gamma exponent; h (HDR): x the paper white in 10000s of nits,
    // y where the SDR white goes (in paper whites), z the knee above which the picture's light is spread up to y; s (the PS1
    // filter's scanlines, [Graphics] PS1Filter; x 0: none): y the picture's lines, darker by up to w between them, z the field
    // (1: a quarter of w less, on every other picture: the flicker, as MH4U for Android's); g.y (v11, [Colour] Vignette): the
    // vignette's darkening at the corners (0: none), g.z the picture's width over its height (runtime/vignette.h's rule)
    if (!strcmp(name, "present.color") || !strcmp(name, "present.hdr")) {
        *stage = STAGE_FRAGMENT;
        if (name[8] == 'c')
            return "#version 450\n"
                   "layout(set = 0, binding = 0) uniform sampler2D t;\n"
                   "layout(location = 0) in vec2 uv;\n"
                   "layout(location = 0) out vec4 o;\n"
                   "layout(push_constant) uniform P { layout(offset = 32) vec4 r0; vec4 r1; vec4 r2; vec4 g; vec4 h; vec4 s; } pc;\n"
                   "void main() {\n"
                   "  vec4 c = vec4(pow(max(texture(t, uv).rgb, vec3(0.0)), vec3(pc.g.x)), 1.0);\n"
                   "  vec3 s = clamp(vec3(dot(pc.r0, c), dot(pc.r1, c), dot(pc.r2, c)), 0.0, 1.0);\n"
                   "  if (pc.s.x > 0.5) s *= 1.0 - (0.5 - 0.5 * cos(6.2831853 * uv.y * pc.s.y)) * pc.s.w * (1.0 - 0.25 * pc.s.z);\n"
                   "  if (pc.g.y > 0.0) {\n"  // (v11: the vignette, g.y its strength, g.z the picture's width over its height)
                   "    vec2 q = (uv - 0.5) * vec2(pc.g.z, 1.0);\n"
                   "    float t = clamp((length(q) / length(vec2(pc.g.z, 1.0) * 0.5) - 0.4) / 0.6, 0.0, 1.0);\n"
                   "    s *= 1.0 - pc.g.y * t * t * (3.0 - 2.0 * t);\n"
                   "  }\n"
                   "  o = vec4(s, 1.0);\n"
                   "}\n";
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D t;\n"
               "layout(location = 0) in vec2 uv;\n"
               "layout(location = 0) out vec4 o;\n"
               "layout(push_constant) uniform P { layout(offset = 32) vec4 r0; vec4 r1; vec4 r2; vec4 g; vec4 h; vec4 s; } pc;\n"
               "vec3 pq(vec3 l) {\n"
               "  vec3 p = pow(max(l, vec3(0.0)), vec3(0.1593017578125));\n"
               "  return pow((0.8359375 + 18.8515625 * p) / (1.0 + 18.6875 * p), vec3(78.84375));\n"
               "}\n"
               "void main() {\n"
               "  vec4 c = vec4(pow(max(texture(t, uv).rgb, vec3(0.0)), vec3(pc.g.x)), 1.0);\n"
               "  vec3 s = clamp(vec3(dot(pc.r0, c), dot(pc.r1, c), dot(pc.r2, c)), 0.0, 1.0);\n"
               "  if (pc.s.x > 0.5) s *= 1.0 - (0.5 - 0.5 * cos(6.2831853 * uv.y * pc.s.y)) * pc.s.w * (1.0 - 0.25 * pc.s.z);\n"
               "  if (pc.g.y > 0.0) {\n"  // (v11: the vignette, g.y its strength, g.z the picture's width over its height)
               "    vec2 q = (uv - 0.5) * vec2(pc.g.z, 1.0);\n"
               "    float t = clamp((length(q) / length(vec2(pc.g.z, 1.0) * 0.5) - 0.4) / 0.6, 0.0, 1.0);\n"
               "    s *= 1.0 - pc.g.y * t * t * (3.0 - 2.0 * t);\n"
               "  }\n"
               "  vec3 l = pow(s, vec3(2.2));\n"  // (the light, in paper whites: an SDR screen's gamma)
               "  float m = max(l.r, max(l.g, l.b));\n"
               "  if (m > pc.h.z) { float x = (m - pc.h.z) / (1.0 - pc.h.z); l *= (m + (pc.h.y - 1.0) * x * x) / m; }\n"
               "  l = mat3(0.6274039, 0.0690973, 0.0163914, 0.3292830, 0.9195404, 0.0880133, 0.0433131, 0.0113623, 0.8955953) * l;\n"
               "  o = vec4(pq(l * pc.h.x), 1.0);\n"
               "}\n";
    }
    if (!strcmp(name, "clear.vert")) {
        *stage = STAGE_VERTEX;
        return "#version 450\n"
               "layout(push_constant) uniform P { vec4 c; vec4 d; } pc;\n"
               "void main() {\n"
               "  vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);\n"
               "  gl_Position = vec4(p * 2.0 - 1.0, pc.d.x, 1.0);\n"
               "}\n";
    }
    // clear.frag.<f|i|u><index>: writes the push-constant colour to colour target <index>
    if (!strncmp(name, "clear.frag.", 11)) {
        *stage = STAGE_FRAGMENT;
        static __thread char buf[512];
        char k = name[11];
        int idx = atoi(name + 12);
        const char *ty = k == 'i' ? "ivec4" : k == 'u' ? "uvec4" : "vec4";
        const char *cv = k == 'i' ? "floatBitsToInt(pc.c)" : k == 'u' ? "floatBitsToUint(pc.c)" : "pc.c";
        snprintf(buf, sizeof buf,
                 "#version 450\n"
                 "layout(push_constant) uniform P { vec4 c; vec4 d; } pc;\n"
                 "layout(location = %d) out %s o;\n"
                 "void main() { o = %s; }\n", idx, ty, cv);
        return buf;
    }
    // fill.frag.<index>: a picture scaled over colour target <index> as vkCmdBlitImage LINEAR does it, each pixel's centre
    // sampled bilinearly (exec.c fill_draw; push constant: 1 / the target's size)
    if (!strncmp(name, "fill.frag.", 10)) {
        *stage = STAGE_FRAGMENT;
        static __thread char buf[400];
        snprintf(buf, sizeof buf,
                 "#version 450\n"
                 "layout(set = 0, binding = 0) uniform sampler2D t;\n"
                 "layout(push_constant) uniform P { vec4 a; } pc;\n"
                 "layout(location = %d) out vec4 o;\n"
                 "void main() { o = texture(t, gl_FragCoord.xy * pc.a.xy); }\n", atoi(name + 10));
        return buf;
    }
    // copy.frag.<index>: a picture of the target's size copied over colour target <index>, each texel fetched (exec.c fill_draw)
    if (!strncmp(name, "copy.frag.", 10)) {
        *stage = STAGE_FRAGMENT;
        static __thread char buf[400];
        snprintf(buf, sizeof buf,
                 "#version 450\n"
                 "layout(set = 0, binding = 0) uniform sampler2D t;\n"
                 "layout(location = %d) out vec4 o;\n"
                 "void main() { o = texelFetch(t, ivec2(gl_FragCoord.xy), 0); }\n", atoi(name + 10));
        return buf;
    }
    // ps1.frag (the PS1 filter's 3D picture, exec.c vk_ps1_dither), the picture copied back as the console's TV showed it:
    //  - on a grid of about 240 lines (PS1_LINES): each virtual pixel k x k of the picture's (k = its height / 240, a whole
    //    number, 1 at the least) takes the colour at its centre, so the dots and the colour steps are as big as the
    //    console's (at full resolution they were too fine to see);
    //  - the colours of a TV of then: PS1_SATURATION more saturated (around the luma) and PS1_CONTRAST more contrast
    //    (around the middle grey);
    //  - each channel to 5 bits (32 levels) with a 4x4 ordered dither on the virtual pixels: the Bayer matrix's threshold,
    //    (m + 0.5) / 16, added before rounding down. Black and white stay as they are.
    // (The MH4U port's filter uses the same grid and amounts)
    if (!strcmp(name, "ps1.frag")) {
        *stage = STAGE_FRAGMENT;
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D t;\n"
               "layout(location = 0) out vec4 o;\n"
               "#define PS1_LINES 240\n"
               "#define PS1_SATURATION 1.35\n"
               "#define PS1_CONTRAST 1.15\n"
               "const float bayer[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0,\n"
               "                                  3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);\n"
               "void main() {\n"
               "  ivec2 size = textureSize(t, 0);\n"
               "  int k = max(1, size.y / PS1_LINES);\n"
               "  ivec2 v = ivec2(gl_FragCoord.xy) / k;\n"
               "  vec4 c = texelFetch(t, min(v * k + k / 2, size - 1), 0);\n"
               "  vec3 x = clamp(c.rgb, 0.0, 1.0);\n"
               "  x = mix(vec3(dot(x, vec3(0.299, 0.587, 0.114))), x, PS1_SATURATION);\n"
               "  x = clamp((x - 0.5) * PS1_CONTRAST + 0.5, 0.0, 1.0);\n"
               "  float d = (bayer[(v.y & 3) * 4 + (v.x & 3)] + 0.5) / 16.0;\n"
               "  o = vec4(floor(x * 31.0 + d) / 31.0, c.a);\n"
               "}\n";
    }
    // FSR 1 (1.0.2, [Display] UpscaleFilter FSR1: exec.c vk_fsr1_scale), the GLSL of AMD FidelityFX Super Resolution 1.0's
    // ffx_fsr1.h (github.com/GPUOpen-Effects/FidelityFX-FSR, MIT, THIRD_PARTY_NOTICES), its 32-bit paths, with the same
    // numbers and approximations, each pass a full-screen triangle drawn into its target:
    //  - fsr1_easu.frag (FsrEasuF): the 3D picture scaled up to the target, a 12-tap Lanczos-like kernel turned along the
    //    local edge and stretched with it, clamped to its 4 nearest pixels (no ringing). pc.c0..c3: FsrEasuCon's numbers,
    //    whole picture in, whole target out. Alpha: the bilinear one, as the plain blit's;
    //  - fsr1_rcas.frag (FsrRcasF, without FSR_RCAS_DENOISE): robust contrast-adaptive sharpening of EASU's picture, the
    //    5-tap cross's lobe solved so that nothing clips. pc.c.x: FsrRcasCon's sharpness, exp2(-stops). Alpha kept.
    // Both read the picture as it is stored (the game's gamma-encoded colours: FSR 1's perceptual space)
    if (!strcmp(name, "fsr1_easu.frag")) {
        *stage = STAGE_FRAGMENT;
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D t;\n"
               "layout(push_constant) uniform P { vec4 c0; vec4 c1; vec4 c2; vec4 c3; } pc;\n"
               "layout(location = 0) out vec4 o;\n"
               "float rcp_lo(float a) { return uintBitsToFloat(0x7ef07ebbu - floatBitsToUint(a)); }\n"
               "float rsq_lo(float a) { return uintBitsToFloat(0x5f347d74u - (floatBitsToUint(a) >> 1u)); }\n"
               "void tap(inout vec3 ac, inout float aw, vec2 off, vec2 dir, vec2 len, float lob, float clp, vec3 c) {\n"
               "  vec2 v = vec2(off.x * dir.x + off.y * dir.y, off.x * -dir.y + off.y * dir.x) * len;\n"
               "  float d2 = min(v.x * v.x + v.y * v.y, clp);\n"
               "  float wb = 2.0 / 5.0 * d2 - 1.0, wa = lob * d2 - 1.0;\n"
               "  wb *= wb; wa *= wa;\n"
               "  wb = 25.0 / 16.0 * wb - (25.0 / 16.0 - 1.0);\n"
               "  float w = wb * wa;\n"
               "  ac += c * w; aw += w;\n"
               "}\n"
               "void set(inout vec2 dir, inout float len, float w, float la, float lb, float lc, float ld, float le) {\n"
               "  float dc = ld - lc, cb = lc - lb;\n"
               "  float lenx = rcp_lo(max(abs(dc), abs(cb)));\n"
               "  float dirx = ld - lb;\n"
               "  dir.x += dirx * w;\n"
               "  lenx = clamp(abs(dirx) * lenx, 0.0, 1.0); lenx *= lenx;\n"
               "  len += lenx * w;\n"
               "  float ec = le - lc, ca = lc - la;\n"
               "  float leny = rcp_lo(max(abs(ec), abs(ca)));\n"
               "  float diry = le - la;\n"
               "  dir.y += diry * w;\n"
               "  leny = clamp(abs(diry) * leny, 0.0, 1.0); leny *= leny;\n"
               "  len += leny * w;\n"
               "}\n"
               "void main() {\n"
               "  vec2 pp = floor(gl_FragCoord.xy) * pc.c0.xy + pc.c0.zw;\n"
               "  vec2 fp = floor(pp);\n"
               "  pp -= fp;\n"
               "  vec2 p0 = fp * pc.c1.xy + pc.c1.zw;\n"
               "  vec2 p1 = p0 + pc.c2.xy, p2 = p0 + pc.c2.zw, p3 = p0 + pc.c3.xy;\n"
               "  vec4 bczzR = textureGather(t, p0, 0), bczzG = textureGather(t, p0, 1), bczzB = textureGather(t, p0, 2);\n"
               "  vec4 ijfeR = textureGather(t, p1, 0), ijfeG = textureGather(t, p1, 1), ijfeB = textureGather(t, p1, 2);\n"
               "  vec4 klhgR = textureGather(t, p2, 0), klhgG = textureGather(t, p2, 1), klhgB = textureGather(t, p2, 2);\n"
               "  vec4 zzonR = textureGather(t, p3, 0), zzonG = textureGather(t, p3, 1), zzonB = textureGather(t, p3, 2);\n"
               "  vec4 bczzL = bczzB * 0.5 + (bczzR * 0.5 + bczzG);\n"
               "  vec4 ijfeL = ijfeB * 0.5 + (ijfeR * 0.5 + ijfeG);\n"
               "  vec4 klhgL = klhgB * 0.5 + (klhgR * 0.5 + klhgG);\n"
               "  vec4 zzonL = zzonB * 0.5 + (zzonR * 0.5 + zzonG);\n"
               "  float bL = bczzL.x, cL = bczzL.y, iL = ijfeL.x, jL = ijfeL.y, fL = ijfeL.z, eL = ijfeL.w;\n"
               "  float kL = klhgL.x, lL = klhgL.y, hL = klhgL.z, gL = klhgL.w, oL = zzonL.z, nL = zzonL.w;\n"
               "  vec2 dir = vec2(0.0);\n"
               "  float len = 0.0;\n"
               "  set(dir, len, (1.0 - pp.x) * (1.0 - pp.y), bL, eL, fL, gL, jL);\n"
               "  set(dir, len, pp.x * (1.0 - pp.y), cL, fL, gL, hL, kL);\n"
               "  set(dir, len, (1.0 - pp.x) * pp.y, fL, iL, jL, kL, nL);\n"
               "  set(dir, len, pp.x * pp.y, gL, jL, kL, lL, oL);\n"
               "  vec2 dir2 = dir * dir;\n"
               "  float dirr = dir2.x + dir2.y;\n"
               "  bool zro = dirr < 1.0 / 32768.0;\n"
               "  dirr = rsq_lo(dirr);\n"
               "  dirr = zro ? 1.0 : dirr;\n"
               "  dir.x = zro ? 1.0 : dir.x;\n"
               "  dir *= vec2(dirr);\n"
               "  len = len * 0.5;\n"
               "  len *= len;\n"
               "  float stretch = (dir.x * dir.x + dir.y * dir.y) * rcp_lo(max(abs(dir.x), abs(dir.y)));\n"
               "  vec2 len2 = vec2(1.0 + (stretch - 1.0) * len, 1.0 - 0.5 * len);\n"
               "  float lob = 0.5 + ((1.0 / 4.0 - 0.04) - 0.5) * len;\n"
               "  float clp = rcp_lo(lob);\n"
               "  vec3 min4 = min(min(min(vec3(ijfeR.z, ijfeG.z, ijfeB.z), vec3(klhgR.w, klhgG.w, klhgB.w)),\n"
               "                      vec3(ijfeR.y, ijfeG.y, ijfeB.y)), vec3(klhgR.x, klhgG.x, klhgB.x));\n"
               "  vec3 max4 = max(max(max(vec3(ijfeR.z, ijfeG.z, ijfeB.z), vec3(klhgR.w, klhgG.w, klhgB.w)),\n"
               "                      vec3(ijfeR.y, ijfeG.y, ijfeB.y)), vec3(klhgR.x, klhgG.x, klhgB.x));\n"
               "  vec3 ac = vec3(0.0);\n"
               "  float aw = 0.0;\n"
               "  tap(ac, aw, vec2( 0.0, -1.0) - pp, dir, len2, lob, clp, vec3(bczzR.x, bczzG.x, bczzB.x));\n"
               "  tap(ac, aw, vec2( 1.0, -1.0) - pp, dir, len2, lob, clp, vec3(bczzR.y, bczzG.y, bczzB.y));\n"
               "  tap(ac, aw, vec2(-1.0,  1.0) - pp, dir, len2, lob, clp, vec3(ijfeR.x, ijfeG.x, ijfeB.x));\n"
               "  tap(ac, aw, vec2( 0.0,  1.0) - pp, dir, len2, lob, clp, vec3(ijfeR.y, ijfeG.y, ijfeB.y));\n"
               "  tap(ac, aw, vec2( 0.0,  0.0) - pp, dir, len2, lob, clp, vec3(ijfeR.z, ijfeG.z, ijfeB.z));\n"
               "  tap(ac, aw, vec2(-1.0,  0.0) - pp, dir, len2, lob, clp, vec3(ijfeR.w, ijfeG.w, ijfeB.w));\n"
               "  tap(ac, aw, vec2( 1.0,  1.0) - pp, dir, len2, lob, clp, vec3(klhgR.x, klhgG.x, klhgB.x));\n"
               "  tap(ac, aw, vec2( 2.0,  1.0) - pp, dir, len2, lob, clp, vec3(klhgR.y, klhgG.y, klhgB.y));\n"
               "  tap(ac, aw, vec2( 2.0,  0.0) - pp, dir, len2, lob, clp, vec3(klhgR.z, klhgG.z, klhgB.z));\n"
               "  tap(ac, aw, vec2( 1.0,  0.0) - pp, dir, len2, lob, clp, vec3(klhgR.w, klhgG.w, klhgB.w));\n"
               "  tap(ac, aw, vec2( 1.0,  2.0) - pp, dir, len2, lob, clp, vec3(zzonR.z, zzonG.z, zzonB.z));\n"
               "  tap(ac, aw, vec2( 0.0,  2.0) - pp, dir, len2, lob, clp, vec3(zzonR.w, zzonG.w, zzonB.w));\n"
               "  vec3 pix = min(max4, max(min4, ac * (1.0 / aw)));\n"
               "  float a = texture(t, (floor(gl_FragCoord.xy) * pc.c0.xy + pc.c0.zw + 0.5) * pc.c1.xy).a;\n"
               "  o = vec4(pix, a);\n"
               "}\n";
    }
    if (!strcmp(name, "fsr1_rcas.frag")) {
        *stage = STAGE_FRAGMENT;
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D t;\n"
               "layout(push_constant) uniform P { vec4 c; } pc;\n"
               "layout(location = 0) out vec4 o;\n"
               "#define FSR_RCAS_LIMIT (0.25 - (1.0 / 16.0))\n"
               "float rcp_med(float a) { float b = uintBitsToFloat(0x7ef19fffu - floatBitsToUint(a)); return b * (-b * a + 2.0); }\n"
               "void main() {\n"
               "  ivec2 sp = ivec2(gl_FragCoord.xy), hi = textureSize(t, 0) - 1;\n"
               "  vec3 b = texelFetch(t, clamp(sp + ivec2(0, -1), ivec2(0), hi), 0).rgb;\n"
               "  vec3 d = texelFetch(t, clamp(sp + ivec2(-1, 0), ivec2(0), hi), 0).rgb;\n"
               "  vec4 ee = texelFetch(t, sp, 0);\n"
               "  vec3 e = ee.rgb;\n"
               "  vec3 f = texelFetch(t, clamp(sp + ivec2(1, 0), ivec2(0), hi), 0).rgb;\n"
               "  vec3 h = texelFetch(t, clamp(sp + ivec2(0, 1), ivec2(0), hi), 0).rgb;\n"
               "  vec3 mn4 = min(min(min(b, d), f), h);\n"
               "  vec3 mx4 = max(max(max(b, d), f), h);\n"
               "  vec3 hitmin = min(mn4, e) / max(4.0 * mx4, vec3(1e-6));\n"
               "  vec3 hitmax = (1.0 - max(mx4, e)) / min(4.0 * mn4 - 4.0, vec3(-1e-6));\n"
               "  vec3 lobe3 = max(-hitmin, hitmax);\n"
               "  float lobe = max(-FSR_RCAS_LIMIT, min(max(max(lobe3.r, lobe3.g), lobe3.b), 0.0)) * pc.c.x;\n"
               "  float rcpl = rcp_med(4.0 * lobe + 1.0);\n"
               "  o = vec4((lobe * b + lobe * d + lobe * h + lobe * f + e) * rcpl, ee.a);\n"
               "}\n";
    }
    // SGSR 1 (v11, [Display] UpscaleFilter SGSR1: exec.c vk_fsr1_scale's one pass): Snapdragon Game Super Resolution 1,
    // github.com/SnapdragonGameStudios/snapdragon-gsr sgsr/v1/include/glsl/sgsr1_shader_mobile.frag (BSD-3-Clause, Qualcomm
    // Innovation Center: THIRD_PARTY_NOTICES, licenses/SGSR1.txt), its RGBA mode (the green as the luma), edge threshold
    // 8/255, the 23/255 clamp, for Vulkan (its UseUniformBlock: here push constants). The 3D picture scaled up to the target
    // in one full-screen draw, its edges sharpened. pc.view: 1 / the picture's size, its size; pc.o: 1 / the target's size,
    // z its edge sharpness (1 + the sharpness row, 1..2)
    if (!strcmp(name, "sgsr1.frag")) {
        *stage = STAGE_FRAGMENT;
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D t;\n"
               "layout(push_constant) uniform P { vec4 view; vec4 o; } pc;\n"
               "layout(location = 0) out vec4 o;\n"
               "float fastLanczos2(float x) { float wA = x - 4.0; float wB = x * wA - wA; wA *= wA; return wB * wA; }\n"
               "vec2 weightY(float dx, float dy, float c, float std) {\n"
               "  float x = ((dx * dx) + (dy * dy)) * 0.55 + clamp(abs(c) * std, 0.0, 1.0);\n"
               "  float w = fastLanczos2(x);\n"
               "  return vec2(w, w * c);\n"
               "}\n"
               "void main() {\n"
               "  vec2 uv = gl_FragCoord.xy * pc.o.xy;\n"
               "  vec4 color = vec4(textureLod(t, uv, 0.0).rgb, 0.0);\n"
               "  vec2 imgCoord = uv * pc.view.zw + vec2(-0.5, 0.5);\n"
               "  vec2 imgCoordPixel = floor(imgCoord);\n"
               "  vec2 coord = imgCoordPixel * pc.view.xy;\n"
               "  vec2 pl = imgCoord - imgCoordPixel;\n"
               "  vec4 left = textureGather(t, coord, 1);\n"
               "  float edgeVote = abs(left.z - left.y) + abs(color.g - left.y) + abs(color.g - left.z);\n"
               "  if (edgeVote > 8.0 / 255.0) {\n"
               "    coord.x += pc.view.x;\n"
               "    vec4 right = textureGather(t, coord + vec2(pc.view.x, 0.0), 1);\n"
               "    vec4 upDown;\n"
               "    upDown.xy = textureGather(t, coord + vec2(0.0, -pc.view.y), 1).wz;\n"
               "    upDown.zw = textureGather(t, coord + vec2(0.0, pc.view.y), 1).yx;\n"
               "    float mean = (left.y + left.z + right.x + right.w) * 0.25;\n"
               "    left = left - vec4(mean);\n"
               "    right = right - vec4(mean);\n"
               "    upDown = upDown - vec4(mean);\n"
               "    color.w = color.g - mean;\n"
               "    float sum = (((((abs(left.x) + abs(left.y)) + abs(left.z)) + abs(left.w)) + (((abs(right.x) + abs(right.y)) + abs(right.z)) + abs(right.w))) + (((abs(upDown.x) + abs(upDown.y)) + abs(upDown.z)) + abs(upDown.w)));\n"
               "    float std = 2.181818 / sum;\n"
               "    vec2 aWY = weightY(pl.x, pl.y + 1.0, upDown.x, std);\n"
               "    aWY += weightY(pl.x - 1.0, pl.y + 1.0, upDown.y, std);\n"
               "    aWY += weightY(pl.x - 1.0, pl.y - 2.0, upDown.z, std);\n"
               "    aWY += weightY(pl.x, pl.y - 2.0, upDown.w, std);\n"
               "    aWY += weightY(pl.x + 1.0, pl.y - 1.0, left.x, std);\n"
               "    aWY += weightY(pl.x, pl.y - 1.0, left.y, std);\n"
               "    aWY += weightY(pl.x, pl.y, left.z, std);\n"
               "    aWY += weightY(pl.x + 1.0, pl.y, left.w, std);\n"
               "    aWY += weightY(pl.x - 1.0, pl.y - 1.0, right.x, std);\n"
               "    aWY += weightY(pl.x - 2.0, pl.y - 1.0, right.y, std);\n"
               "    aWY += weightY(pl.x - 2.0, pl.y, right.z, std);\n"
               "    aWY += weightY(pl.x - 1.0, pl.y, right.w, std);\n"
               "    float finalY = aWY.y / aWY.x;\n"
               "    float maxY = max(max(left.y, left.z), max(right.x, right.w));\n"
               "    float minY = min(min(left.y, left.z), min(right.x, right.w));\n"
               "    finalY = clamp(pc.o.z * finalY, minY, maxY);\n"
               "    float deltaY = clamp(finalY - color.w, -23.0 / 255.0, 23.0 / 255.0);\n"
               "    color.rgb = clamp(color.rgb + deltaY, 0.0, 1.0);\n"
               "  }\n"
               "  o = vec4(color.rgb, 1.0);\n"
               "}\n";
    }
    if (!strcmp(name, "clear.frag.none")) {
        *stage = STAGE_FRAGMENT;
        return "#version 450\nvoid main() {}\n";
    }
    // MSAA depth resolve (exec.c vk_ms_resolve): a fullscreen triangle writing sample 0's depth (and stencil, ".s":
    // VK_EXT_shader_stencil_export), as the single-sample image would have it
    if (!strcmp(name, "resolve.vert")) {
        *stage = STAGE_VERTEX;
        return "#version 450\n"
               "void main() {\n"
               "  vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);\n"
               "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
               "}\n";
    }
    // FXAA 3.11 Quality (Timothy Lottes'), preset 39, over the game's FXAA input, which holds its luma in alpha (exec.c
    // fxaa_311). No sub-pixel blur and edge thresholds of 0.063 / 0.0312: edges smoothed, textures left sharp.
    // "fxaa.frag.models": the same over 3D models menus draw into the finished picture (exec.c models_fxaa_end): luma
    // from the colour, and only the pixels the models changed (binding 1: the picture before them) and their neighbours.
    if (!strcmp(name, "fxaa.frag") || !strcmp(name, "fxaa.frag.models")) {
        *stage = STAGE_FRAGMENT;
        static __thread char buf[6144];
        snprintf(buf, sizeof buf, "#version 450\n%s%s", name[9] ? "#define MODELS\n" : "",
               "layout(set = 0, binding = 0) uniform sampler2D t;\n"
               "layout(location = 0) out vec4 o;\n"
               "#ifdef MODELS\n"
               "layout(set = 0, binding = 1) uniform sampler2D before;\n"
               "#define LUMA(c) dot((c).rgb, vec3(0.299, 0.587, 0.114))\n"
               "#else\n"
               "#define LUMA(c) (c).a\n"
               "#endif\n"
               "const float STEP[12] = float[](1.0, 1.0, 1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 4.0, 8.0);\n"
               "float luma(vec2 uv) { return LUMA(textureLod(t, uv, 0.0)); }\n"
               "#define AT(x, y) LUMA(textureLodOffset(t, pos, 0.0, ivec2(x, y)))\n"
               "void main() {\n"
               "#ifdef MODELS\n"
               "  ivec2 p = ivec2(gl_FragCoord.xy), hi = textureSize(t, 0) - 1;\n"
               "  bool changed = false;\n"
               "  for (int y = -1; y <= 1; y++)\n"
               "    for (int x = -1; x <= 1; x++) {\n"
               "      ivec2 q = clamp(p + ivec2(x, y), ivec2(0), hi);\n"
               "      changed = changed || texelFetch(t, q, 0).rgb != texelFetch(before, q, 0).rgb;\n"
               "    }\n"
               "  if (!changed) discard;\n"
               "#endif\n"
               "  vec2 rcp = 1.0 / vec2(textureSize(t, 0)), pos = gl_FragCoord.xy * rcp;\n"
               "  vec4 rgbyM = textureLod(t, pos, 0.0);\n"
               "  float lumaM = LUMA(rgbyM), lumaN = AT(0, -1), lumaS = AT(0, 1), lumaW = AT(-1, 0), lumaE = AT(1, 0);\n"
               "  float rangeMax = max(max(max(lumaN, lumaW), max(lumaE, lumaS)), lumaM);\n"
               "  float range = rangeMax - min(min(min(lumaN, lumaW), min(lumaE, lumaS)), lumaM);\n"
               "  if (range < max(0.0312, rangeMax * 0.063)) { o = rgbyM; return; }\n"
               "  float lumaNW = AT(-1, -1), lumaNE = AT(1, -1), lumaSW = AT(-1, 1), lumaSE = AT(1, 1);\n"
               "  float lumaNS = lumaN + lumaS, lumaWE = lumaW + lumaE;\n"
               "  float edgeHorz = abs(lumaNW + lumaSW - 2.0 * lumaW) + 2.0 * abs(lumaNS - 2.0 * lumaM) + abs(lumaNE + lumaSE - 2.0 * lumaE);\n"
               "  float edgeVert = abs(lumaSW + lumaSE - 2.0 * lumaS) + 2.0 * abs(lumaWE - 2.0 * lumaM) + abs(lumaNW + lumaNE - 2.0 * lumaN);\n"
               "  bool horzSpan = edgeHorz >= edgeVert;\n"
               "  float lengthSign = horzSpan ? rcp.y : rcp.x;\n"
               "  if (!horzSpan) { lumaN = lumaW; lumaS = lumaE; }\n"
               "  float gradientN = lumaN - lumaM, gradientS = lumaS - lumaM;\n"
               "  bool pairN = abs(gradientN) >= abs(gradientS);\n"
               "  float gradientScaled = max(abs(gradientN), abs(gradientS)) * 0.25;\n"
               "  if (pairN) lengthSign = -lengthSign;\n"
               "  float lumaHalf = ((pairN ? lumaN : lumaS) + lumaM) * 0.5;\n"
               "  vec2 posB = pos + (horzSpan ? vec2(0.0, lengthSign) : vec2(lengthSign, 0.0)) * 0.5;\n"
               "  vec2 off = horzSpan ? vec2(rcp.x, 0.0) : vec2(0.0, rcp.y);\n"
               "  vec2 posN = posB - off * STEP[0], posP = posB + off * STEP[0];\n"
               "  float endN = luma(posN) - lumaHalf, endP = luma(posP) - lumaHalf;\n"
               "  bool doneN = abs(endN) >= gradientScaled, doneP = abs(endP) >= gradientScaled;\n"
               "  for (int i = 1; i < 12 && !(doneN && doneP); i++) {  // the last step is taken without a look\n"
               "    if (!doneN) posN -= off * STEP[i];\n"
               "    if (!doneP) posP += off * STEP[i];\n"
               "    if (i == 11) break;\n"
               "    if (!doneN) { endN = luma(posN) - lumaHalf; doneN = abs(endN) >= gradientScaled; }\n"
               "    if (!doneP) { endP = luma(posP) - lumaHalf; doneP = abs(endP) >= gradientScaled; }\n"
               "  }\n"
               "  float dstN = horzSpan ? pos.x - posN.x : pos.y - posN.y, dstP = horzSpan ? posP.x - pos.x : posP.y - pos.y;\n"
               "  bool goodSpan = ((dstN < dstP ? endN : endP) < 0.0) != (lumaM < lumaHalf);\n"
               "  float offset = (goodSpan ? 0.5 - min(dstN, dstP) / (dstN + dstP) : 0.0) * lengthSign;\n"
               "  o = vec4(textureLod(t, pos + (horzSpan ? vec2(0.0, offset) : vec2(offset, 0.0)), 0.0).rgb, lumaM);\n"
               "}\n");
        return buf;
    }
    if (!strcmp(name, "resolve.frag.depth") || !strcmp(name, "resolve.frag.depth.s")) {
        *stage = STAGE_FRAGMENT;
        if (name[18] == '.')
            return "#version 450\n"
                   "#extension GL_ARB_shader_stencil_export : require\n"
                   "layout(set = 0, binding = 0) uniform sampler2DMS d;\n"
                   "layout(set = 0, binding = 1) uniform usampler2DMS s;\n"
                   "void main() {\n"
                   "  ivec2 p = ivec2(gl_FragCoord.xy);\n"
                   "  gl_FragDepth = texelFetch(d, p, 0).r;\n"
                   "  gl_FragStencilRefARB = int(texelFetch(s, p, 0).r);\n"
                   "}\n";
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2DMS d;\n"
               "void main() { gl_FragDepth = texelFetch(d, ivec2(gl_FragCoord.xy), 0).r; }\n";
    }
    if (!strcmp(name, "expand.frag")) {  // (MSAA: a picture into every sample of a multisampled image, exec.c ms_expand)
        *stage = STAGE_FRAGMENT;
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D c;\n"
               "layout(location = 0) out vec4 o;\n"
               "void main() { o = texelFetch(c, ivec2(gl_FragCoord.xy), 0); }\n";
    }
    if (!strcmp(name, "expand.frag.depth") || !strcmp(name, "expand.frag.depth.s")) {  // (the same for depth / stencil)
        *stage = STAGE_FRAGMENT;
        if (name[17] == '.')
            return "#version 450\n"
                   "#extension GL_ARB_shader_stencil_export : require\n"
                   "layout(set = 0, binding = 0) uniform sampler2D d;\n"
                   "layout(set = 0, binding = 1) uniform usampler2D s;\n"
                   "void main() {\n"
                   "  ivec2 p = ivec2(gl_FragCoord.xy);\n"
                   "  gl_FragDepth = texelFetch(d, p, 0).r;\n"
                   "  gl_FragStencilRefARB = int(texelFetch(s, p, 0).r);\n"
                   "}\n";
        return "#version 450\n"
               "layout(set = 0, binding = 0) uniform sampler2D d;\n"
               "void main() { gl_FragDepth = texelFetch(d, ivec2(gl_FragCoord.xy), 0).r; }\n";
    }
    return NULL;
}

VkShaderModule vk_builtin_shader(const char *name) {
    static struct { char name[32]; VkShaderModule m; } cache[64];
    static int n;
    for (int i = 0; i < n; i++) if (!strcmp(cache[i].name, name)) return cache[i].m;
    int stage = 0;
    const char *src = builtin_src(name, &stage);
    if (!src) FATAL("no built-in shader %s\n", name);
    VkShaderModule m = vk_compile_glsl(src, stage, name);
    if (!m) FATAL("built-in shader %s failed to compile\n", name);
    if (n < 64) { snprintf(cache[n].name, sizeof cache[n].name, "%s", name); cache[n++].m = m; }
    return m;
}
