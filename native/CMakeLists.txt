# MHGU Recomp: el runtime y el código del juego recompilado (generado desde el dump propio), equivalente al Makefile del port.
#   Android: libmain.so (lo que carga SDLActivity) y libmhgugame.so: native/build_native.sh
#   Windows: MHGU.exe y mhgugame.dll, con llvm-mingw: native/build_windows.sh
#
#   cmake -DMHGU_SRC=<repo> -DDEPS=<deps/out/<abi>> -DGAMELIB_ID=... -DSHADER_ID=... -DMHGU_VERSION=...
cmake_minimum_required(VERSION 3.22)
project(mhgurecomp_android C CXX ASM)
if(WIN32)
  enable_language(RC)  # (MHGU.exe's icon and version: native/windows/MHGU.rc, llvm-mingw's windres)
endif()

set(S ${MHGU_SRC})
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)

if(WIN32)
  # x86-64-v2 (SSE4.2, POPCNT: any 64-bit processor from 2009 on). The game code has no fused multiply-add, and AVX2/BMI2
  # (x86-64-v3) measured no faster on translated functions, with the same results: they only shut out older processors
  set(GENARCH -march=x86-64-v2)
elseif(ANDROID_ABI STREQUAL "arm64-v8a")
  # ARMv8.2: LSE atomics (the guest's exclusives are compare-and-swap), fp16, dotprod; any phone since ~2018
  set(GENARCH -march=armv8.2-a)
else()
  set(GENARCH "")
endif()

# ---------------------------------------------------------------- runtime (libmain.so / MHGU.exe)
file(GLOB RT_SRC ${S}/runtime/*.c ${S}/runtime/hle/*.c ${S}/runtime/services/*.c ${S}/runtime/net/*.c
                 ${S}/runtime/nvn/vulkan/*.c)
list(APPEND RT_SRC
  ${S}/runtime/nvn/objects.c ${S}/runtime/nvn/cmdbuf.c ${S}/runtime/nvn/nvn_args.c ${S}/runtime/nvn/tegra.c
  ${S}/runtime/nvn/formats.c ${S}/runtime/nvn/backend_null.c ${S}/runtime/nvn/astc.c ${S}/runtime/nvn/bcn.c ${S}/runtime/nvn/maxwell/translate.c
  ${S}/third_party/volk/volk.c
  ${S}/updater/sha256.c)
if(WIN32)
  # (win_stats.c: the performance readout's PC figures; gdi32 and pdh.dll are looked up at run time, nothing to link)
  list(APPEND RT_SRC ${S}/runtime/platform/windows.c ${S}/runtime/platform/win_stats.c)
else()
  list(APPEND RT_SRC ${S}/runtime/platform/android.c ${S}/runtime/platform/android_gpu.c ${S}/runtime/platform/android_perf.c)
endif()

set(IMGUI ${S}/third_party/cimgui)
set(IMGUI_SRC ${IMGUI}/cimgui.cpp ${IMGUI}/imgui/imgui.cpp ${IMGUI}/imgui/imgui_draw.cpp ${IMGUI}/imgui/imgui_tables.cpp
              ${IMGUI}/imgui/imgui_widgets.cpp ${IMGUI}/imgui/imgui_demo.cpp ${IMGUI}/imgui/backends/imgui_impl_vulkan.cpp)

set(FSR ${S}/third_party/fsr-vulkan)
set(FFX ${FSR}/upstream/ffx-1.1.4/sdk)
set(FSR_C   ${FSR}/src/ffx_vk_portable.c ${FSR}/src/ffx_fsr3_glsl.c)
set(FSR_CXX ${FSR}/src/ffx_vk_fsr3_portable.cpp ${FSR}/src/ffx_fsr3_shaderblobs.cpp
            ${FFX}/src/shared/ffx_assert.cpp ${FFX}/src/shared/ffx_message.cpp ${FFX}/src/shared/ffx_object_management.cpp
            ${FFX}/src/shared/ffx_breadcrumbs_list.cpp ${FFX}/src/components/fsr3upscaler/ffx_fsr3upscaler.cpp
            ${FFX}/src/backends/vk/ffx_vk.cpp ${FFX}/src/backends/shared/ffx_shader_blobs.cpp)

set(RT_ALL ${RT_SRC} ${S}/runtime/overlay.cpp ${S}/runtime/settings_panel.cpp ${S}/runtime/touch.cpp
           ${S}/runtime/perfstats.cpp ${S}/runtime/hunt_overlay.cpp ${S}/runtime/weapon_tree_ui.cpp ${S}/runtime/weapon_tree_panel.cpp
           ${S}/runtime/item_wheel.cpp ${S}/runtime/item_wheel_panel.cpp ${S}/runtime/profile_port.cpp
           ${IMGUI_SRC} ${S}/runtime/nvn/vulkan/vma.cpp ${FSR_C} ${FSR_CXX})
# The port's chat (runtime/chat, the same files as the MH4U port's app_native/chat; runtime/chat_port.cpp is MHGU's side of
# it): its keys and signatures with libsecp256k1 (third_party/secp256k1, MIT), its relays through the system's TLS
set(CHAT_DIR ${S}/runtime/chat)
set(CHAT_SRC ${CHAT_DIR}/chat.cpp ${CHAT_DIR}/chat_crypto.cpp ${CHAT_DIR}/chat_json.cpp ${CHAT_DIR}/chat_text.cpp ${CHAT_DIR}/chat_overlay.cpp
             ${CHAT_DIR}/chat_ws_android.cpp ${CHAT_DIR}/chat_ws_win.cpp ${CHAT_DIR}/chat_ws_none.cpp
             ${CHAT_DIR}/chat_secp256k1.c ${S}/runtime/chat_port.cpp)
list(APPEND RT_ALL ${CHAT_SRC})
set_property(SOURCE ${CHAT_SRC} APPEND PROPERTY INCLUDE_DIRECTORIES ${CHAT_DIR} ${S}/third_party/secp256k1
             ${S}/third_party/secp256k1/include)
set_source_files_properties(${CHAT_DIR}/chat_secp256k1.c PROPERTIES COMPILE_OPTIONS "-O2;-w")
if(WIN32)
  # (el ejecutable exporta sus funciones: el código del juego, mhgugame.dll, las importa de él por nombre; ENABLE_EXPORTS
  # deja su biblioteca de importación, libMHGU.dll.a)
  # (WIN32: a GUI program, so a double-click opens no console window; runtime/platform/windows.c keeps the log in the
  # terminal that starts it)
  set(RC ${CMAKE_CURRENT_LIST_DIR}/windows/MHGU.rc)
  # (the game folder screen before the game's window, with Dear ImGui's SDL3 and SDL_Renderer backends: runtime/launcher.cpp)
  set(LAUNCHER_SRC ${S}/runtime/launcher.cpp ${IMGUI}/imgui/backends/imgui_impl_sdl3.cpp
                   ${IMGUI}/imgui/backends/imgui_impl_sdlrenderer3.cpp)
  set_source_files_properties(${LAUNCHER_SRC} PROPERTIES COMPILE_OPTIONS "-O2;-fvisibility=hidden;-w")
  # (1.2) the in-app update: runtime/pc_update.cpp (the same file as the other ports') and its glue, runtime/pc_updates.cpp.
  # Only our release build can update itself: MH_OFFICIAL_RELEASE=1 in the release's environment when it is configured
  # (build_windows.sh doesn't set it, so a build anyone else makes keeps the plain notice). MH_UPDATER_TEST=1: the test
  # build, whose updater asks a server on this PC (http://127.0.0.1:8765) instead of GitHub; never with the release's flag.
  set(UPDATE_SRC ${S}/runtime/pc_update.cpp ${S}/runtime/pc_updates.cpp)
  add_executable(main WIN32 ${RT_ALL} ${LAUNCHER_SRC} ${UPDATE_SRC} ${RC})
  set_target_properties(main PROPERTIES OUTPUT_NAME MHGU ENABLE_EXPORTS ON)
  if("$ENV{MH_OFFICIAL_RELEASE}" STREQUAL "1" AND "$ENV{MH_UPDATER_TEST}" STREQUAL "1")
    message(FATAL_ERROR "MH_UPDATER_TEST is a test build's: never with MH_OFFICIAL_RELEASE")
  elseif("$ENV{MH_OFFICIAL_RELEASE}" STREQUAL "1")
    set_property(SOURCE ${UPDATE_SRC} APPEND PROPERTY COMPILE_DEFINITIONS PC_OFFICIAL_BUILD=1)  # (only the two files that read it)
    message(STATUS "MHGU.exe: the release's build (it can update itself)")
  elseif("$ENV{MH_UPDATER_TEST}" STREQUAL "1")
    set_property(SOURCE ${UPDATE_SRC} APPEND PROPERTY COMPILE_DEFINITIONS PC_UPDATER_TEST=1)  # (only the two files that read it)
    message(STATUS "MHGU.exe: the UPDATER TEST build (its updater asks http://127.0.0.1:8765)")
  endif()
  # MHGU-updater.exe, beside MHGU.exe: the in-app update's helper (windows/update_helper.c), which puts the new version's
  # files in once the program has closed and opens it again. A window-less program of its own, with nothing of the game in it
  add_executable(updater WIN32 ${CMAKE_CURRENT_LIST_DIR}/windows/update_helper.c ${CMAKE_CURRENT_LIST_DIR}/windows/update_helper.rc)
  set_target_properties(updater PROPERTIES OUTPUT_NAME MHGU-updater)
  target_compile_definitions(updater PRIVATE UNICODE _UNICODE)
  target_link_options(updater PRIVATE -municode -static)
  target_link_libraries(updater PRIVATE shell32)
  add_dependencies(main updater)
  # (the version resource: VERSION's text and its numbers, 0.1.6 -> 0,1,6,0, unquoted: see MHGU.rc)
  string(REGEX MATCHALL "[0-9]+" RC_NUMBERS "${MHGU_VERSION}")
  list(APPEND RC_NUMBERS 0 0 0 0)
  list(SUBLIST RC_NUMBERS 0 4 RC_NUMBERS)
  string(REPLACE ";" "," RC_NUMBERS "${RC_NUMBERS}")
  set_source_files_properties(${RC} PROPERTIES COMPILE_DEFINITIONS "MHGU_RC_NUMBERS=${RC_NUMBERS};MHGU_RC_TEXT=${MHGU_VERSION}"
                              OBJECT_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/windows/MHGU.ico)
else()
  add_library(main SHARED ${RT_ALL})
endif()

set(LIB_INC ${DEPS}/sdl3/include ${DEPS}/shaderc/include ${DEPS}/ffmpeg/include)
if(WIN32)
  list(APPEND LIB_INC ${DEPS}/vulkan/include)  # (los encabezados de Vulkan: en Android, los del NDK)
  # (XeSS-SR: the SDK's headers, MIT; libxess.dll is loaded at run time, nothing to link: runtime/nvn/vulkan/xess.c)
  list(APPEND LIB_INC ${S}/third_party/xess/inc)
endif()
target_include_directories(main PRIVATE ${S}/runtime ${S}/third_party/vk_mem_alloc ${IMGUI} ${IMGUI}/imgui
                           ${FSR}/include ${S}/third_party/ffx-api ${LIB_INC})

# Crossplay with the yuzu family's rooms (runtime/net/xroom.c): ENet 1.3.18 (MIT), the rooms' transport, and the decoder of
# zstd 1.5.6 (BSD), for the game packets those rooms carry in zstd frames. Unmodified upstream files (THIRD_PARTY_NOTICES),
# as a static library: on Android none of their symbols leaves libmain.so (--exclude-libs)
set(ENET ${S}/third_party/enet)
set(ZSTD ${S}/third_party/zstd)
add_library(mhgunet STATIC ${ENET}/callbacks.c ${ENET}/compress.c ${ENET}/host.c ${ENET}/list.c ${ENET}/packet.c
            ${ENET}/peer.c ${ENET}/protocol.c ${ENET}/unix.c ${ENET}/win32.c
            ${ZSTD}/common/debug.c ${ZSTD}/common/entropy_common.c ${ZSTD}/common/error_private.c
            ${ZSTD}/common/fse_decompress.c ${ZSTD}/common/xxhash.c ${ZSTD}/common/zstd_common.c
            ${ZSTD}/decompress/huf_decompress.c ${ZSTD}/decompress/zstd_ddict.c ${ZSTD}/decompress/zstd_decompress.c
            ${ZSTD}/decompress/zstd_decompress_block.c)
target_include_directories(mhgunet PUBLIC ${ENET}/include ${ZSTD})
target_compile_definitions(mhgunet PRIVATE ZSTD_DISABLE_ASM=1 ZSTD_LEGACY_SUPPORT=0 ZSTD_NO_TRACE=1)
if(NOT WIN32)  # (what ENet's configure finds on Linux and Android)
  target_compile_definitions(mhgunet PRIVATE HAS_FCNTL=1 HAS_POLL=1 HAS_GETADDRINFO=1 HAS_GETNAMEINFO=1 HAS_INET_PTON=1
                             HAS_INET_NTOP=1 HAS_MSGHDR_FLAGS=1 HAS_SOCKLEN_T=1)
endif()
target_compile_options(mhgunet PRIVATE -O2 -w -fvisibility=hidden)
target_link_libraries(main PRIVATE mhgunet)
target_compile_definitions(main PRIVATE GAMELIB_ID="${GAMELIB_ID}" SHADER_ID="${SHADER_ID}" MHGU_VERSION="${MHGU_VERSION}"
                           FSR4_DRIVER_PATCH=0 CIMGUI_NO_EXPORT)
if(WIN32)  # (los del Makefile para Windows)
  target_compile_definitions(main PRIVATE _FILE_OFFSET_BITS=64 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_RAND_S
                             _POSIX_THREAD_SAFE_FUNCTIONS)
endif()
target_compile_options(main PRIVATE $<$<COMPILE_LANGUAGE:C>:-O3 -fno-strict-aliasing -Wall -Wno-unused-function
                       -Wno-unused-variable -Wno-unused-but-set-variable> -ffile-prefix-map=${S}=mhgu)
if(MHGU_DEV)  # (test builds: files/env.txt, files/control.txt; a public build reads neither)
  target_compile_definitions(main PRIVATE MHGU_DEV=1)
endif()
# Dear ImGui / FSR: as the Makefile's IMGUIFLAGS / FSRFLAGS
set_source_files_properties(${IMGUI_SRC} ${S}/runtime/overlay.cpp ${S}/runtime/settings_panel.cpp ${S}/runtime/touch.cpp
  ${S}/runtime/perfstats.cpp ${S}/runtime/hunt_overlay.cpp ${S}/runtime/weapon_tree_ui.cpp ${S}/runtime/weapon_tree_panel.cpp
  ${S}/runtime/item_wheel.cpp ${S}/runtime/item_wheel_panel.cpp ${S}/runtime/profile_port.cpp PROPERTIES
  COMPILE_OPTIONS "-O2;-fvisibility=hidden;-w")
set_source_files_properties(${S}/runtime/nvn/vulkan/vma.cpp PROPERTIES COMPILE_OPTIONS "-O2;-w")
set_source_files_properties(${FSR_C} PROPERTIES COMPILE_OPTIONS "-O2;-w;-std=c11")
if(WIN32)
  set(FSR_PORTABILITY ${FSR}/src/ffx_mingw_portability.hpp)
else()
  set(FSR_PORTABILITY ${FSR}/src/ffx_1_1_4_portability.hpp)
endif()
set_source_files_properties(${FSR_CXX} PROPERTIES COMPILE_OPTIONS
  "-O2;-w;-std=c++17;-include;${FSR_PORTABILITY}")
set(FSR_DEFS FFX_VK_PORTABLE_HAS_FSR3_UPSCALER=1 FFX_FSR3UPSCALER=1 DISABLE_FFX_DEBUG_BREAK=1)
set_property(SOURCE ${FSR_C} ${FSR_CXX} APPEND PROPERTY COMPILE_DEFINITIONS ${FSR_DEFS})
set_property(SOURCE ${FSR_C} ${FSR_CXX} APPEND PROPERTY INCLUDE_DIRECTORIES
  ${FSR}/include ${FFX}/include ${FFX}/src/shared ${FFX}/src/components ${FFX}/src/backends/shared
  ${FFX}/src/backends/shared/blob_accessors)
# (ffx_fsr3_glsl.c embeds the GLSL with .incbin: absolute paths here)
set_property(SOURCE ${FSR}/src/ffx_fsr3_glsl.c APPEND PROPERTY COMPILE_DEFINITIONS
  FFX_GPU_DIR="${FFX}/include/FidelityFX/gpu" FFX_PASS_DIR="${FFX}/src/backends/vk/shaders/fsr3upscaler")

set(FFMPEG_LIBS ${DEPS}/ffmpeg/lib/libavformat.a ${DEPS}/ffmpeg/lib/libavcodec.a ${DEPS}/ffmpeg/lib/libavutil.a)
# FFmpeg (LGPL) as a library of its own beside the runtime, not inside it: anyone can replace it with their own build
add_library(mhguffmpeg SHARED ${CMAKE_CURRENT_LIST_DIR}/ffmpeg_shared.c)
set_target_properties(mhguffmpeg PROPERTIES LINK_DEPENDS "${FFMPEG_LIBS}")  # (they are link options: a new build of them must relink it)
# The game code library binds the runtime's functions (rt_dispatch, the NEON helpers...) by name: all exported.
# The static libraries stay inside.
if(WIN32)
  # (mhguffmpeg.dll exporta todo FFmpeg; MHGU.exe exporta todo lo suyo para el código del juego. -static: libc++,
  # libunwind y winpthreads adentro, sin sus DLL)
  set_target_properties(mhguffmpeg PROPERTIES PREFIX "")
  target_link_options(mhguffmpeg PRIVATE -Wl,--whole-archive ${FFMPEG_LIBS} -Wl,--no-whole-archive -Wl,--export-all-symbols -static)
  target_link_libraries(mhguffmpeg PRIVATE bcrypt)
  target_compile_definitions(main PRIVATE VK_NO_PROTOTYPES VMA_STATIC_VULKAN_FUNCTIONS=1 VMA_DYNAMIC_VULKAN_FUNCTIONS=0)
  target_include_directories(main PRIVATE ${S}/third_party/volk)
  target_compile_options(main PRIVATE "$<$<COMPILE_LANGUAGE:C,CXX>:SHELL:-include ${S}/third_party/volk/volk.h>")
  target_link_libraries(main PRIVATE ${DEPS}/sdl3/lib/libSDL3.dll.a mhguffmpeg ${DEPS}/shaderc/lib/libshaderc_combined.a
    pthread winmm version ole32 shell32 uuid ws2_32 iphlpapi bcrypt winhttp)
  target_link_options(main PRIVATE -Wl,--export-all-symbols -Wl,--stack,16777216 -static)
else()
  # (-Bsymbolic: as FFmpeg's own shared build, for its assembly)
  target_link_options(mhguffmpeg PRIVATE -Wl,--whole-archive ${FFMPEG_LIBS} -Wl,--no-whole-archive -Wl,-Bsymbolic
    -Wl,-z,max-page-size=16384)
  target_link_libraries(mhguffmpeg PRIVATE m)
  add_library(SDL3 SHARED IMPORTED)
  set_target_properties(SDL3 PROPERTIES IMPORTED_LOCATION ${DEPS}/sdl3/lib/libSDL3.so)
  # (the vk* of everything in it are volk's pointers, filled by runtime/platform/android_gpu.c: the system's driver, or the
  # player's own through libadrenotools)
  set(ADRENOTOOLS_GEN OFF)
  add_subdirectory(${S}/third_party/libadrenotools adrenotools)
  # 16 KB pages for Android 15+ devices, as the MT ports' hooks (Android 17 warns at a debuggable APK with 4 KB ones)
  foreach(hook hook_impl main_hook file_redirect_hook gsl_alloc_hook)
    if(TARGET ${hook})
      target_link_options(${hook} PRIVATE -Wl,-z,max-page-size=16384)
    endif()
  endforeach()
  target_compile_definitions(main PRIVATE VK_NO_PROTOTYPES VK_USE_PLATFORM_ANDROID_KHR VMA_STATIC_VULKAN_FUNCTIONS=1
                             VMA_DYNAMIC_VULKAN_FUNCTIONS=0)
  target_include_directories(main PRIVATE ${S}/third_party/volk)
  target_compile_options(main PRIVATE "$<$<COMPILE_LANGUAGE:C,CXX>:SHELL:-include ${S}/third_party/volk/volk.h>")
  target_link_libraries(main PRIVATE SDL3 mhguffmpeg adrenotools
    ${DEPS}/shaderc/lib/libshaderc_combined.a android log dl m z)
  target_link_options(main PRIVATE -Wl,--exclude-libs,ALL -Wl,--export-dynamic -Wl,-z,nostart-stop-gc)
endif()

# ---------------------------------------------------------------- game code (libmhgugame.so / mhgugame.dll)
if(EXISTS ${GEN}/main)
  file(GLOB GEN_SRC ${GEN}/main/*.c ${GEN}/sdk/*.c)
  add_library(mhgugame SHARED ${GEN_SRC} ${S}/tools/gamelib_entry.c)
  target_include_directories(mhgugame PRIVATE ${S}/runtime)
  # (exactly the Makefile's GENFLAGS, but for this CPU; the same string goes into GAMELIB_ID)
  target_compile_options(mhgugame PRIVATE -O2 -fno-strict-aliasing -ffp-contract=off -fno-math-errno -Wno-return-type
    -Wno-unused-label -Wno-parentheses-equality -Wno-unused-value -fvisibility=hidden ${GENARCH} -w
    -fno-stack-protector -U_FORTIFY_SOURCE -g0)  # (the NDK adds stack checks and debug info: not for this code)
  set_property(SOURCE ${S}/tools/gamelib_entry.c APPEND PROPERTY COMPILE_DEFINITIONS GAMELIB_ID="${GAMELIB_ID}")
  target_link_libraries(mhgugame PRIVATE main)
  if(WIN32)
    target_compile_definitions(mhgugame PRIVATE _FILE_OFFSET_BITS=64)
    set_target_properties(mhgugame PROPERTIES PREFIX "")
    target_link_options(mhgugame PRIVATE -static)
  else()
    target_compile_options(mhgugame PRIVATE -fno-plt)
    # the recompiled code jumps far: no range limits from the linker's thunks matter, but keep sections apart
    target_link_options(mhgugame PRIVATE -Wl,-z,max-page-size=16384)
  endif()
endif()
if(NOT WIN32)
  target_link_options(main PRIVATE -Wl,-z,max-page-size=16384)
endif()

# ---------------------------------------------------------------- the on-phone builder's launchers (Android)
# builder/toolrun.c (the same file as MH4U for Android's): programs named lib*.so so that they go into the APK's native
# library folder, the one place Android lets an app run a program from. libpyrun.so runs the CPython for Android the
# builder downloads, libzigcc.so runs Zig's C compiler (BuilderService.java); build_native.sh copies them into jniLibs.
if(ANDROID AND ANDROID_ABI STREQUAL "arm64-v8a")
  foreach(tool pyrun zigcc)
    add_executable(${tool} ${CMAKE_CURRENT_LIST_DIR}/builder/toolrun.c)
    set_target_properties(${tool} PROPERTIES OUTPUT_NAME lib${tool} SUFFIX ".so")
    target_link_options(${tool} PRIVATE -Wl,-z,max-page-size=16384)
  endforeach()
  target_compile_definitions(pyrun PRIVATE TOOLRUN_PYTHON)
  target_link_libraries(pyrun PRIVATE dl)
  target_compile_definitions(zigcc PRIVATE TOOLRUN_ZIG)
endif()

# ---- RN9 Helio G85 (Cortex-A75 + ARMv8.2-A dotprod/fp16 + ThinLTO) ----
if(ANDROID AND ANDROID_ABI STREQUAL "arm64-v8a")
  set(RN9_OPT_FLAGS -O3 -march=armv8.2-a+dotprod+fp16 -mtune=cortex-a75)
  target_compile_options(main PRIVATE ${RN9_OPT_FLAGS} $<$<COMPILE_LANGUAGE:C,CXX>:-flto=thin>)
  target_link_options(main PRIVATE -flto=thin -Wl,--icf=safe)
  set_property(SOURCE ${FSR}/src/ffx_fsr3_glsl.c APPEND PROPERTY COMPILE_OPTIONS "-fno-lto")
  set_property(SOURCE ${S}/runtime/nvn/vulkan/exec.c APPEND PROPERTY COMPILE_DEFINITIONS "_GNU_SOURCE")
  target_compile_options(mhgunet PRIVATE ${RN9_OPT_FLAGS} -flto=thin)
  target_compile_options(mhguffmpeg PRIVATE ${RN9_OPT_FLAGS})
endif()
