package com.mhgu.recomp;

import android.Manifest;
import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Environment;
import android.util.Log;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.zip.CRC32;

/**
 * Settings -> Save folder: where the save is kept. By default the game's own folder (MHGURecomp/save/save_0 in the
 * app's folder); or a folder the player chooses, for example one a sync app shares with their other devices and the PC
 * version. The same files and rules as MH4U for Android's and the PC's (runtime/savefolder.c reads the same files):
 *
 *   save_folder.txt          the chosen folder (the one holding system and system_backup); none: the game's own
 *   save_folder_pending.txt  folder=<path or nothing: the game's own>, keep=folder|device: a change chosen while the
 *                            game ran, applied before it starts again (applyPending), as an imported save is
 *   save_folder_state.txt    the folder's save as last seen (size, time): an empty folder that had one is a problem
 *   save_folder_missed.txt   (runtime/savefolder.c) the folder couldn't be reached at a save, so it went here
 *   device.txt               id=, name=: this device, for the in-use marker
 *   <folder>/.mhgu-in-use    id=, name=, time=: a device has the game open with that save (savefolder.c keeps it
 *                            fresh every few minutes and closes it at a clean exit)
 *
 * Nothing is overwritten without asking: when both places have a save the player chooses, and the save not chosen
 * goes to the app's own MHGURecomp/save_backups/<date>, never into the shared folder. Files in the chosen folder are
 * never deleted (but the conflict copies a sync app left, after they are backed up). Backups and bonus/ stay local.
 *
 * 1.2, khorne-ports: one folder for the saves of every port (MHGU, MHXX, MH4U, MH3U, NFSC), a folder of its own for each
 * game, which a sync app carries between the player's phones and PCs. "Use khorne-ports" makes <storage>/khorne-ports/MHGU
 * (and its README) and moves the save there as Choose folder would: copied, checked, backed up, then used. The start's
 * card offers it when another port made the folder. Also, at the start:
 *   save_folder_seen.txt     folder=, sum=: the folder's save as this device last left it (each time the game goes to the
 *                            background, and at the start): changed since, and not by this device's own last run (its
 *                            in-use mark still there), the game says it came from another device (start_notice.txt,
 *                            which runtime/savefolder.c shows over the game)
 *   khorne_offer.txt         answer=yes|no, ports=: the start's card answered (1.2: asked once, whatever the answer;
 *                            1.1's "never" reads the same)
 *   khorne_lift.txt          answer=auto|yes|cancel, folder=: 1.1's <SUB> in khorne-ports/<PORT> moved up by itself (no
 *                            save in it), or asked once and answered
 *   sync_copies_seen.txt     the sync app's other copies (system_backup (1), MHGU (1), ... conflicted copy) already shown:
 *                            told once each, never deleted
 * khorne_root_test.txt (a debuggable build's only) names another khorne-ports folder, for tests.
 */
final class SaveFolder {
    private static final String TAG = "MHGU";
    static final String SUB = "MHGU save", MARKER = ".mhgu-in-use";

    // (1.2) The in-use mark under a visible name too: a sync app's default (Autosync: "exclude hidden files") leaves the
    // dot one out, so the other devices never saw it. Both are written and taken out (1.1's devices read the dot one);
    // the newer one is read.
    static final String MARK_FILE = "mhgu-in-use.txt";
    static Map<String, String> markOf(File folder) {
        Map<String, String> a = keys(new File(folder, MARK_FILE)), b = keys(new File(folder, MARKER));
        return parse(b.get("time")) > parse(a.get("time")) ? b : a;
    }
    static void writeMark(Context c, File folder, long time) {
        String t = "id=" + deviceId(c) + "\nname=" + deviceName(c) + "\ntime=" + time + "\n";
        AppHome.writeText(new File(folder, MARK_FILE), t);
        AppHome.writeText(new File(folder, MARKER), t);
    }
    /** (1.2) closed= (as new as its time= or newer): the mark rewritten at a clean exit or for the background (unmark, the
     *  game's own at its exit): nobody has the game open there. */
    static boolean closed(Map<String, String> m) {
        long shut = parse(m.get("closed"));
        return shut > 0 && shut >= parse(m.get("time"));
    }
    // (the save's size is fixed; the same mark at +0x14 in saves from a console, the emulators and this port)
    static final int SIZE = 5159100, MARK_AT = 0x14;
    private static final byte[] MARK = {0x74, (byte) 0xee, (byte) 0xb2, 0x36};
    static final String[] FILES = {"system", "system_backup"};
    static final long FRESH_S = 15 * 60;  // (the marker is renewed every 5 minutes: older than this, nobody has it open)

    private SaveFolder() {}

    static File home(Context c) { return AppHome.home(c); }
    static File local(Context c) { return new File(home(c), "MHGURecomp/save/save_0"); }
    static File backups(Context c) { return new File(home(c), "MHGURecomp/save_backups"); }
    private static File file(Context c, String name) { return new File(home(c), name); }

    /** The chosen folder, or null: the game's own. */
    static File chosen(Context c) {
        String p = AppHome.read(file(c, "save_folder.txt"));
        return p.isEmpty() ? null : new File(p);
    }

    /** Where the save is now: the chosen folder, else the game's own. */
    static File active(Context c) {
        File f = chosen(c);
        return f != null ? f : local(c);
    }

    // ---- a save and what is in it
    static final class Info {
        boolean valid;
        long time, size;  // (size: system and system_backup)
        String names = "";
    }

    static boolean isSave(File f) {
        if (f.length() != SIZE) return false;
        byte[] head = new byte[MARK_AT + MARK.length];
        try (FileInputStream in = new FileInputStream(f)) {
            if (in.read(head) != head.length) return false;
        } catch (IOException e) {
            return false;
        }
        return Arrays.equals(Arrays.copyOfRange(head, MARK_AT, head.length), MARK);
    }

    /** The save in dir (its file system): valid, when it was saved, and the hunters' names. */
    static Info describe(File dir) {
        Info i = describeFile(new File(dir, "system"));
        if (i.valid) i.size = new File(dir, "system").length() + new File(dir, "system_backup").length();
        return i;
    }

    static String size(long b) {
        return b >= 1 << 20 ? String.format(Locale.ROOT, "%.1f MB", b / 1048576.0) : Math.max(1, (b + 1023) / 1024) + " KB";
    }

    /** The same for one save file (a sync app's other version of system has another name). */
    static Info describeFile(File f) {
        Info i = new Info();
        if (!isSave(f)) return i;
        i.valid = true;
        i.time = f.lastModified();
        // (the three character slots: u32 at +0x34/+0x38/+0x3c, from 0x24; a hunter's name is the slot's first 32 bytes)
        StringBuilder names = new StringBuilder();
        try (RandomAccessFile r = new RandomAccessFile(f, "r")) {
            for (int at = 0x34; at <= 0x3c; at += 4) {
                r.seek(at);
                byte[] b4 = new byte[4];
                r.readFully(b4);
                long slot = ((b4[0] & 0xffL) | (b4[1] & 0xffL) << 8 | (b4[2] & 0xffL) << 16 | (b4[3] & 0xffL) << 24) + 0x24;
                if (slot + 32 > SIZE) continue;
                byte[] name = new byte[32];
                r.seek(slot);
                r.readFully(name);
                int n = 0;
                while (n < name.length && name[n] != 0) n++;
                String s = new String(name, 0, n, StandardCharsets.UTF_8).trim();
                if (!s.isEmpty()) names.append(names.length() > 0 ? ", " : "").append(s);
            }
        } catch (IOException ignored) {
        }
        i.names = names.toString();
        return i;
    }

    static String when(long time) {
        return new SimpleDateFormat("yyyy-MM-dd HH:mm", Locale.ROOT).format(new Date(time));
    }

    /** "KHORNE, Anbernic · saved 2026-11-09 18:30", or "no save". */
    static String line(Info i, boolean es) {
        if (!i.valid) return es ? "sin partida" : "no save";
        String who = i.names.isEmpty() ? (es ? "una partida" : "a save") : i.names;
        return who + (es ? " · guardada el " : " · saved ") + when(i.time) + (i.size > 0 ? " · " + size(i.size) : "");
    }

    // ---- choosing a folder
    /**
     * The folder the save goes in, for a folder the player picked (lenient, as the game folder's "one level off"):
     * one with a save in it (an Export folder, another device's) as it is; else its "MHGU save" folder, made if it
     * isn't there, so one shared folder can hold MHGU's and MH4U's saves and nothing loose lands in Download.
     */
    static File resolve(File picked) {
        // (1.2) khorne-ports: its folder for this port as it is (the PC and the other devices use it so), never a
        // "MHGU save" inside it
        if (picked.getName().equals(KP_PORT) && picked.getParentFile() != null && inKhorne(picked)) return picked;
        if (picked.getName().equals(KP) || picked.getName().equals(KP + "-test")) return new File(picked, KP_PORT);
        if (isSave(new File(picked, "system"))) return picked;
        File sub = new File(picked, SUB);
        if (sub.isDirectory()) return sub;
        if (picked.getName().equals(SUB)) return picked;
        return sub;
    }

    /** The browser's ✓: a folder that holds a save, itself or in its MHGU save folder. */
    static boolean holdsSave(File dir) {
        return isSave(new File(dir, "system")) || isSave(new File(dir, SUB + "/system"));
    }

    /** Why the picked folder can't be the save folder, or null when it can. */
    static String refusal(Context c, File picked, boolean es) {
        String p = picked.getAbsolutePath();
        if (p.contains("/Android/data/") || p.endsWith("/Android/data") || p.contains("/Android/obb"))
            return es ? "Esa carpeta es de una app y Android la mantiene cerrada. Elige otra."
                      : "That folder belongs to an app, and Android keeps it closed. Choose another one.";
        String own = home(c).getAbsolutePath();
        if (p.equals(own) || p.startsWith(own + "/"))
            return es ? "Esa es la carpeta propia del juego. Elige otra, o usa \"Usar la carpeta propia del juego\"."
                      : "That is the game's own folder. Choose another one, or use \"Use the game's own folder\".";
        if (!picked.isDirectory() || AppHome.probe(picked) != 0)
            return es ? "El juego no puede escribir en esa carpeta. Elige una en la memoria del teléfono."
                      : "The game can't write in that folder. Choose one in the phone's storage.";
        return null;
    }

    /** The all-files access the save folder needs (Android 9 and 10: reading and writing the storage). */
    static boolean hasAccess(Context c) {
        if (Build.VERSION.SDK_INT >= 30) return Environment.isExternalStorageManager();
        return c.checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED
            && c.checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED;
    }

    /** A change, for the next start (null folder: back to the game's own). keepFolder: the folder's save stays. */
    static boolean setPending(Context c, File folder, boolean keepFolder) {
        return AppHome.writeText(file(c, "save_folder_pending.txt"),
                "folder=" + (folder == null ? "" : folder.getAbsolutePath()) + "\nkeep=" + (keepFolder ? "folder" : "device") + "\n");
    }

    static boolean hasPending(Context c) { return file(c, "save_folder_pending.txt").isFile(); }

    private static Map<String, String> keys(File f) {
        Map<String, String> m = new LinkedHashMap<>();
        for (String l : AppHome.read(f).split("\n")) {
            int eq = l.indexOf('=');
            if (eq > 0) m.put(l.substring(0, eq).trim(), l.substring(eq + 1).trim());
        }
        return m;
    }

    /**
     * Before the game starts (GameFolderActivity, and GameActivity for a start without it): the change chosen last time.
     * The saves are copied first (checked), save_folder.txt is written last. null: done, or nothing to do; else why it
     * couldn't be (nothing was changed; the change is dropped, so the game starts as before).
     */
    static synchronized String applyPending(Context c) {
        File pend = file(c, "save_folder_pending.txt");
        if (!pend.isFile()) return null;
        boolean es = Look.es();
        Map<String, String> k = keys(pend);
        String path = k.containsKey("folder") ? k.get("folder") : "";
        boolean keepFolder = "folder".equals(k.get("keep"));
        File now = chosen(c), from = active(c);
        String error = null;
        try {
            if (!path.isEmpty()) {
                File to = new File(path);
                if (!to.isDirectory() && !to.mkdirs()) throw new IOException(es ? "no se pudo crear " + to : "couldn't make " + to);
                if (AppHome.probe(to) != 0) throw new IOException(es ? "no se puede escribir en " + to : "can't write in " + to);
                Info there = describe(to), here = describe(from);
                if (!to.equals(from)) {
                    if (!keepFolder || !there.valid) {
                        // (1.2: also files there that aren't a whole save - a sync app's half-brought one -: never written over unkept)
                        if (there.valid || new File(to, "system").exists() || new File(to, "system_backup").exists()) backup(c, to, "folder");
                        if (here.valid) {
                            // (1.2: copied, checked byte for byte, and a copy of it kept too; only then the folder is used)
                            copySave(from, to);
                            verifySave(from, to);
                            backup(c, from, "moved");
                        }
                    } else if (here.valid) {
                        backup(c, from, "device");
                    }
                }
                AppHome.write(file(c, "save_folder.txt"), to.getAbsolutePath());
                if (now != null && !now.equals(to)) unmark(c, now);
                Log.i(TAG, "save folder: " + to + (keepFolder ? " (its save kept)" : " (this device's save copied there)"));
            } else if (now != null) {
                File own = local(c);
                Info there = describe(now), here = describe(own);
                if (keepFolder && there.valid) {
                    if (!own.isDirectory() && !own.mkdirs()) throw new IOException(es ? "no se pudo crear " + own : "couldn't make " + own);
                    if (here.valid) backup(c, own, "device");
                    copySave(now, own);
                }
                if (!file(c, "save_folder.txt").delete() && file(c, "save_folder.txt").exists())
                    throw new IOException("save_folder.txt");
                unmark(c, now);
                Log.i(TAG, "save folder: back to the game's own" + (keepFolder ? " (the folder's save copied)" : ""));
            }
            file(c, "save_folder_state.txt").delete();
            file(c, "save_folder_missed.txt").delete();
        } catch (IOException e) {
            Log.e(TAG, "save folder: " + e.getMessage());
            error = e.getMessage();
        }
        pend.delete();
        return error;
    }

    /** The save's files from one folder into another: each copied beside its place, checked, and renamed over it. */
    static void copySave(File from, File to) throws IOException {
        if (!to.isDirectory() && !to.mkdirs()) throw new IOException("couldn't make " + to);
        File system = new File(from, "system");
        for (String name : FILES) {
            File src = new File(from, name);
            if (!src.isFile()) src = system;  // (no system_backup: the game keeps one, so system takes its place)
            copyChecked(src, new File(to, name));
        }
    }

    /** The save's files in `to` are those of `from`, the same bytes (what copySave just made): else why not. */
    static void verifySave(File from, File to) throws IOException {
        File system = new File(from, "system");
        for (String name : FILES) {
            File a = new File(from, name), b = new File(to, name);
            if (!a.isFile()) a = system;
            if (!b.isFile() || a.length() != b.length() || crc(a) != crc(b)) throw new IOException("the copy of " + name + " differs: " + b);
        }
    }

    static long crc(File f) {
        CRC32 c = new CRC32();
        byte[] buf = new byte[1 << 16];
        try (FileInputStream in = new FileInputStream(f)) {
            for (int n; (n = in.read(buf)) > 0; ) c.update(buf, 0, n);
        } catch (IOException e) {
            return -1;
        }
        return c.getValue();
    }

    static void copyChecked(File src, File dst) throws IOException {
        File parent = dst.getParentFile();
        if (parent != null && !parent.isDirectory() && !parent.mkdirs()) throw new IOException("couldn't make " + parent);
        File tmp = new File(dst.getParentFile(), dst.getName() + ".mhgu-copy");
        tmp.delete();
        AppHome.copy(src, tmp);
        if (isSave(src) && !isSave(tmp)) { tmp.delete(); throw new IOException("the copy of " + src + " is not right"); }  // (1.2: system_backup has another mark)
        if (!tmp.renameTo(dst) && !(dst.delete() && tmp.renameTo(dst))) {
            tmp.delete();
            throw new IOException("couldn't replace " + dst);
        }
        dst.setLastModified(src.lastModified());
    }

    /** A copy of the save in dir in the app's own save_backups/<date>-<what>. */
    static File backup(Context c, File dir, String what) throws IOException {
        String stamp = new SimpleDateFormat("yyyy-MM-dd_HH-mm-ss", Locale.US).format(new Date());
        File keep = new File(backups(c), stamp + "-" + what);
        for (int n = 2; keep.exists(); n++) keep = new File(backups(c), stamp + "-" + what + "-" + n);
        if (!keep.mkdirs()) throw new IOException("couldn't make " + keep);
        for (String name : FILES) {
            File f = new File(dir, name);
            if (f.isFile()) AppHome.copy(f, new File(keep, name));
        }
        Log.i(TAG, "save folder: the save of " + dir + " kept in " + keep);
        return keep;
    }

    // ---- the start gate
    static final int NOT_FOUND = 1, NO_PERMISSION = 2, EMPTY = 3, CONFLICT = 4, MISSED = 5, IN_USE = 6;

    static final class Problem {
        int kind;
        File folder;
        List<File> copies = new ArrayList<>();  // CONFLICT: system and the sync app's other versions
        String device;                          // IN_USE: which one has it open, and since when
        long since;
    }

    /** Is something wrong with the save folder before the game starts? null: nothing (or no folder chosen). */
    static Problem check(Context c, boolean ignoreInUse) {
        File f = chosen(c);
        if (f == null) return null;
        Problem p = new Problem();
        p.folder = f;
        if (!f.isDirectory() || !f.canWrite()) {
            p.kind = hasAccess(c) ? NOT_FOUND : NO_PERMISSION;
            return p;
        }
        if (file(c, "save_folder_missed.txt").isFile()) {
            p.kind = MISSED;
            return p;
        }
        p.copies = conflicts(f);
        if (p.copies.size() > 1 || (p.copies.size() == 1 && !p.copies.get(0).getName().equals("system"))) {
            p.kind = CONFLICT;
            return p;
        }
        Info i = describe(f);
        if (!i.valid) {
            if (!AppHome.read(file(c, "save_folder_state.txt")).isEmpty()) {
                p.kind = EMPTY;
                return p;
            }
            return null;  // (a new folder that never had a save: the game makes the first one there)
        }
        if (!ignoreInUse) {
            Map<String, String> m = markOf(f);
            long time = parse(m.get("time"));
            long now = System.currentTimeMillis() / 1000;
            if (time > 0 && !closed(m) && now - time < FRESH_S && now >= time - 60 && m.containsKey("id") && !m.get("id").equals(deviceId(c))) {
                p.kind = IN_USE;
                p.device = m.containsKey("name") ? m.get("name") : "?";
                p.since = time * 1000;
                return p;
            }
        }
        return null;
    }

    private static long parse(String s) {
        try {
            return s == null ? 0 : Long.parseLong(s.trim());
        } catch (NumberFormatException e) {
            return 0;
        }
    }

    /** system and the other versions of it a sync app left beside it ("system.sync-conflict-...", "system (1)"...). */
    static List<File> conflicts(File dir) {
        List<File> out = new ArrayList<>();
        File main = new File(dir, "system");
        if (isSave(main)) out.add(main);
        File[] kids = dir.listFiles(File::isFile);
        if (kids == null) return out;
        Arrays.sort(kids, (a, b) -> a.getName().compareTo(b.getName()));
        for (File k : kids) {
            String n = k.getName();
            if (!n.startsWith("system") || n.equals("system") || n.startsWith("system_backup")) continue;
            if (n.endsWith(".mhgu-tmp") || n.endsWith(".mhgu-commit") || n.endsWith(".mhgu-copy")) continue;
            if (isSave(k)) out.add(k);
        }
        return out;
    }

    /** The version chosen becomes system (and system_backup); the others are backed up here, then removed there. */
    static void keepVersion(Context c, File dir, File chosen) throws IOException {
        String stamp = new SimpleDateFormat("yyyy-MM-dd_HH-mm-ss", Locale.US).format(new Date());
        File keep = new File(backups(c), stamp + "-conflict");
        if (!keep.isDirectory() && !keep.mkdirs()) throw new IOException("couldn't make " + keep);
        File[] kids = dir.listFiles(File::isFile);
        List<File> others = new ArrayList<>();
        if (kids != null)
            for (File k : kids) {
                String n = k.getName();
                if (!n.startsWith("system") || k.equals(chosen)) continue;
                if (n.endsWith(".mhgu-tmp") || n.endsWith(".mhgu-commit") || n.endsWith(".mhgu-copy")) continue;
                AppHome.copy(k, new File(keep, n));
                if (!n.equals("system") && !n.equals("system_backup")) others.add(k);
            }
        if (!chosen.getName().equals("system")) {
            File staged = new File(keep, "chosen-" + chosen.getName());
            AppHome.copy(chosen, staged);
            for (String name : FILES) {
                copyChecked(staged, new File(dir, name));
                new File(dir, name).setLastModified(chosen.lastModified());
            }
            others.add(chosen);
        }
        for (File o : others) if (!o.delete()) Log.w(TAG, "save folder: couldn't remove " + o);
        Log.i(TAG, "save folder: kept " + chosen.getName() + ", the other versions in " + keep);
    }

    /** This device's in-use mark in a folder it no longer uses, or left for the background (another device's stays). (1.2)
     *  The visible one rewritten with closed=, not taken out: a sync app (Autosync) uploads a change at once but a
     *  removal only at its next run, and meanwhile the other devices read the old mark as open. 1.1's taken out. */
    static void unmark(Context c, File folder) {
        File v = new File(folder, MARK_FILE), h = new File(folder, MARKER);
        Map<String, String> m = keys(v);
        if (deviceId(c).equals(m.get("id")) && !closed(m)) {
            long now = System.currentTimeMillis() / 1000;
            AppHome.writeText(v, "id=" + deviceId(c) + "\nname=" + deviceName(c) + "\ntime=" + now + "\nclosed=" + now + "\n");
        }
        if (deviceId(c).equals(keys(h).get("id"))) h.delete();
    }

    /** After the gate: what was seen of the folder's save, and this device's mark that the save is open here. */
    static void started(Context c) {
        File f = chosen(c);
        if (f == null) return;
        Info i = describe(f);
        if (i.valid) AppHome.writeText(file(c, "save_folder_state.txt"), "size=" + SIZE + "\ntime=" + i.time + "\n");
        writeMark(c, f, System.currentTimeMillis() / 1000);
    }

    /** MISSED: the save went to this device last time; keepDevice: it goes to the folder (the folder's backed up). */
    static void settleMissed(Context c, boolean keepDevice) throws IOException {
        File f = chosen(c), own = local(c);
        if (f != null) {
            if (keepDevice) {
                if (describe(f).valid) backup(c, f, "folder");
                copySave(own, f);
            } else if (describe(own).valid) {
                backup(c, own, "device");
            }
        }
        file(c, "save_folder_missed.txt").delete();
    }

    /** When the save went to this device instead (runtime/savefolder.c writes time=, in seconds). */
    static long missedAt(Context c) {
        long t = parse(keys(file(c, "save_folder_missed.txt")).get("time"));
        return t > 0 ? t * 1000 : describe(local(c)).time;
    }

    /** Stops using the folder (the game's own folder again; nothing copied, the folder left as it is). */
    static void forget(Context c) {
        file(c, "save_folder.txt").delete();
        file(c, "save_folder_state.txt").delete();
        file(c, "save_folder_missed.txt").delete();
    }

    // ---- khorne-ports (1.2)
    static final String KP = "khorne-ports", KP_PORT = "MHGU";
    /** Every port: its folder in khorne-ports, its Android app, its name (the start's card lists the others). */
    static final String[][] KP_PORTS = {
        {"MHGU", "com.mhgu.recomp", "Monster Hunter Generations Ultimate"},
        {"MHXX", "com.mhxx.native", "Monster Hunter XX"},
        {"MH4U", "com.mh4u.native", "Monster Hunter 4 Ultimate"},
        {"MH3U", "com.mh3u.native", "Monster Hunter 3 Ultimate"},
        {"NFSC", "com.nfsc.native", "Need for Speed: Carbon"},
    };

    /** <storage>/khorne-ports; a debuggable build's khorne_root_test.txt can name another (tests: never the player's). */
    static File khorneRoot(Context c) {
        if ((c.getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0) {
            String t = AppHome.read(file(c, "khorne_root_test.txt"));
            if (!t.isEmpty()) return new File(t);
            // (a test's file this app can't read - adb wrote it without read access -: a folder of its own, never the player's)
            if (file(c, "khorne_root_test.txt").exists()) return new File(c.getCacheDir(), "khorne-ports-test-unreadable");
        }
        return new File(Environment.getExternalStorageDirectory(), KP);
    }
    static File khorneFolder(Context c) { return new File(khorneRoot(c), KP_PORT); }
    static boolean usesKhorne(Context c) { return khorneFolder(c).equals(chosen(c)); }

    /** khorne-ports/MHGU made, with the README beside it (written only when missing: a sync app carries each change). */
    static boolean makeKhorne(Context c) {
        File root = khorneRoot(c), mine = new File(root, KP_PORT);
        if (!mine.isDirectory() && !mine.mkdirs()) return false;
        if (!new File(root, "README.txt").exists()) AppHome.writeText(new File(root, "README.txt"), README_EN);
        if (!new File(root, "LEEME.txt").exists()) AppHome.writeText(new File(root, "LEEME.txt"), README_ES);
        return AppHome.probe(mine) == 0;
    }

    static final String README_EN =
        "khorne-ports: the saves of the KHORNE Native Ports (MHGU, MHXX, MH4U, MH3U, NFSC), a folder for each game.\r\n\r\n"
        + "To carry them between your devices, sync this whole folder with the app you like:\r\n"
        + "- PC: Google Drive for desktop. Keep khorne-ports in My Drive (G:\\My Drive\\khorne-ports) and make it\r\n"
        + "  \"Available offline\" (right click in File Explorer).\r\n"
        + "- Android: a folder sync app (for example Autosync for Google Drive, or FolderSync) syncing\r\n"
        + "  /sdcard/khorne-ports both ways with the same folder of your cloud.\r\n\r\n"
        + "Rules:\r\n"
        + "- Play on one device at a time.\r\n"
        + "- Before you open a game on another device, wait until the sync app has uploaded the save.\r\n"
        + "- A copy the sync app leaves (\"system (1)\", \"... conflicted copy ...\") is shown at the game's start; nothing is\r\n"
        + "  deleted.\r\n\r\n"
        + "Each game copies your save here before it uses this folder, and keeps the save it replaces in its own\r\n"
        + "save_backups. The games ask for no account and upload nothing: the sync app you choose does that.\r\n";
    static final String README_ES =
        "khorne-ports: las partidas de los KHORNE Native Ports (MHGU, MHXX, MH4U, MH3U, NFSC), una carpeta por juego.\r\n\r\n"
        + "Para llevarlas entre tus dispositivos, sincroniza esta carpeta entera con la app que prefieras:\r\n"
        + "- PC: Google Drive para PC. Deja khorne-ports en Mi unidad (G:\\Mi unidad\\khorne-ports) y márcala\r\n"
        + "  \"Disponible sin conexión\" (clic derecho en el Explorador de archivos).\r\n"
        + "- Android: una app de sincronización de carpetas (por ejemplo Autosync for Google Drive o FolderSync)\r\n"
        + "  con /sdcard/khorne-ports en los dos sentidos, con la misma carpeta de tu nube.\r\n\r\n"
        + "Reglas:\r\n"
        + "- Juega en un dispositivo a la vez.\r\n"
        + "- Antes de abrir un juego en otro dispositivo, espera a que la app de sincronización haya subido la partida.\r\n"
        + "- Si la app de sincronización deja una copia (\"system (1)\", \"... conflicted copy ...\"), el juego lo avisa al\r\n"
        + "  empezar; no se borra nada.\r\n\r\n"
        + "Cada juego copia tu partida aquí antes de usar esta carpeta, y guarda la que reemplaza en sus propios\r\n"
        + "save_backups. Los juegos no piden cuentas ni suben nada: eso lo hace la app de sincronización que elijas.\r\n";

    /** Another port, as the start's card shows it: its app installed here, its folder in khorne-ports with files in it. */
    static final class Other {
        String port, name;
        boolean installed, used;
    }

    static List<Other> others(Context c) {
        List<Other> out = new ArrayList<>();
        File root = khorneRoot(c);
        for (String[] p : KP_PORTS) {
            if (p[0].equals(KP_PORT)) continue;
            Other o = new Other();
            o.port = p[0];
            o.name = p[2];
            try {
                c.getPackageManager().getPackageInfo(p[1], 0);  // (the manifest's <queries> lets this app see the ports' apps)
                o.installed = true;
            } catch (PackageManager.NameNotFoundException e) {
                o.installed = false;
            }
            String[] in = new File(root, p[0]).list();
            o.used = in != null && in.length > 0;
            out.add(o);
        }
        return out;
    }

    private static String usedPorts(List<Other> list) {
        StringBuilder s = new StringBuilder();
        for (Other o : list) if (o.used) s.append(s.length() > 0 ? "," : "").append(o.port);
        return s.toString();
    }

    /** The start's card is due: khorne-ports is there with another port's saves, this port doesn't use it (1.1's <SUB> in
     *  it counts as using it), never answered (1.2: asked once, whatever the answer: the Save folder screen's button stays). */
    static boolean offerDue(Context c) {
        if (usesKhorne(c) || inKhorneSub(c) || !khorneRoot(c).isDirectory()) return false;
        if (usedPorts(others(c)).isEmpty()) return false;
        return !keys(file(c, "khorne_offer.txt")).containsKey("answer");
    }

    static void answerOffer(Context c, String answer) {
        AppHome.writeText(file(c, "khorne_offer.txt"), "answer=" + answer + "\nports=" + usedPorts(others(c)) + "\n");
    }

    // ---- 1.2: the save came from another device
    /** The save in root as one number: its files (system, system_backup) by name, size and contents. 0: none. */
    static long fingerprint(File root) {
        List<File> files = new ArrayList<>();
        for (String n : FILES) if (new File(root, n).isFile()) files.add(new File(root, n));
        if (files.isEmpty()) return 0;
        files.sort((a, b) -> a.getPath().compareTo(b.getPath()));
        CRC32 all = new CRC32();
        int from = root.getPath().length();  // (the paths inside root: two folders with the same save have the same number)
        for (File f : files) {
            all.update(f.getPath().substring(from).getBytes(java.nio.charset.StandardCharsets.UTF_8));
            long v = crc(f) ^ (f.length() << 32);
            for (int s = 0; s < 64; s += 8) all.update((int) (v >>> s));
        }
        return all.getValue() | ((long) files.size() << 32);
    }

    /** This device's last look at the folder's save (at the start, and each time the game goes to the background). */
    static synchronized void remember(Context c) {
        File f = chosen(c);
        if (f == null || !f.isDirectory()) return;
        AppHome.writeText(file(c, "save_folder_seen.txt"), "folder=" + f.getAbsolutePath() + "\nsum=" + Long.toHexString(fingerprint(f)) + "\n");
    }

    /**
     * At the start, before this device marks the folder: the save there changed since this device last left it, and the
     * last run on it wasn't this device's (its in-use mark, left by a run Android ended, would still be there).
     */
    static boolean updatedElsewhere(Context c) {
        File f = chosen(c);
        if (f == null) return false;
        Map<String, String> seen = keys(file(c, "save_folder_seen.txt"));
        if (!f.getAbsolutePath().equals(seen.get("folder")) || seen.get("sum") == null) return false;
        Map<String, String> m = markOf(f);
        if (deviceId(c).equals(m.get("id")) && !closed(m)) return false;  // (1.2: closed=: that run ended, its save remembered)
        long now = fingerprint(f);
        return now != 0 && !Long.toHexString(now).equals(seen.get("sum"));
    }

    /** A short notice over the game, for its first pictures (android_main.cpp reads start_notice.txt once). */
    static void inGame(Context c, String en, String es) {
        AppHome.writeText(file(c, "start_notice.txt"), "en=" + en + "\nes=" + es + "\n");
    }

    /** A sync app's copy: "x (1)", "x (Sam's conflicted copy 2026-12-12)", "x.sync-conflict-...", "x-conflict"... */
    static boolean syncCopy(String name) {
        String n = name.toLowerCase(Locale.ROOT);
        if (n.contains("-in-use") || n.startsWith("readme") || n.startsWith("leeme")) return false;  // (a mark's, the README's)
        return n.contains("conflict") || n.contains("conflicto") || n.matches(".+ \\(\\d+\\)(\\.[^. ]+)?");
    }

    /**
     * The sync app's copies in the save folder the conflict screen doesn't take (that one: the versions of system):
     * system_backup's, a folder's, or the folder's own beside it (MHGU (1)), not shown before. Only told: nothing is
     * deleted, the game goes on with the save as it is.
     */
    static List<File> newSyncCopies(Context c) {
        File f = chosen(c);
        List<File> found = new ArrayList<>();
        if (f == null || !f.isDirectory()) return found;
        File parent = f.getParentFile();
        String[] beside = parent == null ? null : parent.list();
        if (beside != null)
            for (String n : beside) if (!n.equals(f.getName()) && n.startsWith(f.getName()) && syncCopy(n)) found.add(new File(parent, n));
        strays(f, found, 0);
        List<String> shown = Arrays.asList(AppHome.read(file(c, "sync_copies_seen.txt")).split("\n"));
        List<File> fresh = new ArrayList<>();
        StringBuilder all = new StringBuilder();
        for (File k : found) {
            all.append(k.getAbsolutePath()).append('\n');
            if (!shown.contains(k.getAbsolutePath())) fresh.add(k);
        }
        AppHome.writeText(file(c, "sync_copies_seen.txt"), all.toString());
        return fresh;
    }

    private static void strays(File dir, List<File> out, int depth) {
        File[] kids = dir.listFiles();
        if (kids == null || depth > 12) return;
        for (File k : kids) {
            if (k.getName().startsWith(".")) continue;
            boolean saveFile = k.isFile() && depth == 0 && k.getName().startsWith("system") && !k.getName().startsWith("system_backup") && isSave(k);
            if (syncCopy(k.getName()) && !saveFile) out.add(k);
            else if (k.isDirectory()) strays(k, out, depth + 1);
        }
    }

    /** In khorne-ports (or a test's khorne-ports-test): the control profiles stay on each device (touch.cpp profiles_dir). */
    static boolean inKhorne(File f) {
        for (File p = f; p != null; p = p.getParentFile())
            if (p.getName().equals(KP) || p.getName().equals(KP + "-test")) return true;
        return false;
    }

    /** 1.1 made "<SUB>" in an empty khorne-ports/<PORT>: the save goes up to khorne-ports/<PORT>, where the PC and the other devices look. */
    static boolean legacyKhorne(Context c) {
        return inKhorneSub(c) && !liftAnswered(c);
    }
    /** (1.2) The save folder is khorne-ports/<PORT>/<SUB>, 1.1's: in khorne-ports already. */
    static boolean inKhorneSub(Context c) {
        File f = chosen(c);
        return f != null && f.getName().equals(SUB) && khorneFolder(c).equals(f.getParentFile());
    }
    /** (1.2) Moving 1.1's <SUB> up: done by itself (no save in it) or asked, for this folder (khorne_lift.txt): not again. */
    static boolean liftAnswered(Context c) {
        Map<String, String> k = keys(file(c, "khorne_lift.txt"));
        File f = chosen(c);
        return k.containsKey("answer") && f != null && f.getAbsolutePath().equals(k.get("folder"));
    }
    static void answerLift(Context c, String answer) {
        File f = chosen(c);
        AppHome.writeText(file(c, "khorne_lift.txt"), "answer=" + answer + "\nfolder=" + (f == null ? "" : f.getAbsolutePath()) + "\n");
    }

    // ---- 1.2: the game in the background (GameActivity's onStop and onStart, in this order on one thread)
    static final java.util.concurrent.ExecutorService IO = java.util.concurrent.Executors.newSingleThreadExecutor();
    static final int BACK_FINE = 0, BACK_CHANGED = 1, BACK_OPEN = 2;
    static String otherDevice;  // (BACK_OPEN: which one)

    /** Gone to the background: the save as it is now, and this device's mark out of the folder (closed from there, none stays). */
    static void away(Context c) {
        File f = chosen(c);
        if (f == null) return;
        remember(c);
        unmark(c, f);
    }

    /** Back: another device's fresh mark there (BACK_OPEN: this one's not written over), the save changed meanwhile
     *  (BACK_CHANGED, said once), else this device's mark again. */
    static int back(Context c) {
        File f = chosen(c);
        if (f == null || !f.isDirectory()) return BACK_FINE;
        Map<String, String> m = markOf(f);
        long time = parse(m.get("time")), now = System.currentTimeMillis() / 1000;
        if (time > 0 && !closed(m) && now - time < FRESH_S && now >= time - 60 && m.containsKey("id") && !m.get("id").equals(deviceId(c))) {
            otherDevice = m.containsKey("name") ? m.get("name") : "?";
            return BACK_OPEN;
        }
        Map<String, String> seen = keys(file(c, "save_folder_seen.txt"));
        long sum = fingerprint(f);
        boolean changed = f.getAbsolutePath().equals(seen.get("folder")) && seen.get("sum") != null && sum != 0
                && !Long.toHexString(sum).equals(seen.get("sum"));
        writeMark(c, f, now);
        if (changed) remember(c);
        return changed ? BACK_CHANGED : BACK_FINE;
    }

    // ---- this device, for the marker (device.txt, shared with runtime/savefolder.c)
    private static Map<String, String> device(Context c) {
        File f = file(c, "device.txt");
        Map<String, String> m = keys(f);
        if (!m.containsKey("id") || m.get("id").isEmpty()) {
            byte[] b = new byte[8];
            new SecureRandom().nextBytes(b);
            StringBuilder hex = new StringBuilder();
            for (byte x : b) hex.append(String.format(Locale.ROOT, "%02x", x));
            m.put("id", hex.toString());
            m.put("name", Build.MODEL == null || Build.MODEL.isEmpty() ? "Android" : Build.MODEL);
            AppHome.writeText(f, "id=" + m.get("id") + "\nname=" + m.get("name") + "\n");
        }
        return m;
    }
    static String deviceId(Context c) { return device(c).get("id"); }
    static String deviceName(Context c) {
        String n = device(c).get("name");
        return n == null || n.isEmpty() ? Build.MODEL : n;
    }
}
