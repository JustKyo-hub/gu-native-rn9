package com.mhgu.recomp;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.util.Log;

import java.io.File;
import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.Arrays;
import java.util.Date;
import java.util.Locale;

/**
 * The save's backups (v11, E7: "a save lost when the app was uninstalled to update it"): before the game starts
 * (GameFolderActivity), the save folder (the game's own MHGURecomp/save/save_0, or the chosen one) is copied whole into the visible folder's backups/
 * (PublicFolder; without access to it, the app's own save_backups/) as <date>_update-<version> at the first start after
 * an install or an update, and as <date>_daily once a day while the save is in the app's own folder (Android/data, or
 * the private one), which an uninstall deletes. The last KEEP of each kind are kept, older ones of ours deleted; nothing
 * else in that folder is touched. save_backup_state.txt in the app's folder: the app's install time last backed up, and
 * when the last daily one was made. The same class as MHXX, MH4U and MH3U for Android's.
 */
final class SaveBackup {
    private static final String TAG = "MHGU";
    static final int KEEP = 5;
    static final long DAY_MS = 20 * 60 * 60_000L;    // (a little less than a day: a player who starts at the same hour)
    static final long MAX_BYTES = 512L << 20;        // (more than any of these games' save folders: something else is there)

    private SaveBackup() {}

    /** Whether a folder is inside the app's own storage (Android/data/<package>, or its private folder). */
    static boolean insideApp(Context c, File f) {
        String p = f.getAbsolutePath() + File.separator;
        File ext = c.getExternalFilesDir(null);
        if (ext != null && p.startsWith(ext.getParentFile().getAbsolutePath() + File.separator)) return true;
        return p.startsWith(c.getFilesDir().getParentFile().getAbsolutePath() + File.separator);
    }

    /** At each start, before the game reads the save: a backup when one is due (above). Returns what it did, for the log. */
    static String run(Context c) {
        File root = SaveFolder.active(c), sdmc = root;  // (MHGU: the save folder holds the save's files themselves)
        if (!sdmc.isDirectory()) return "no save";
        long installed = 0;
        String version = "?";
        try {
            PackageInfo info = c.getPackageManager().getPackageInfo(c.getPackageName(), 0);
            installed = info.lastUpdateTime;
            version = info.versionName;
        } catch (Exception ignored) {
        }
        File state = new File(AppHome.home(c), "save_backup_state.txt");
        long lastInstall = 0, lastDaily = 0;
        for (String line : AppHome.read(state).split("\n")) {
            try {
                if (line.startsWith("installed=")) lastInstall = Long.parseLong(line.substring(10).trim());
                if (line.startsWith("daily=")) lastDaily = Long.parseLong(line.substring(6).trim());
            } catch (NumberFormatException ignored) {
            }
        }
        long now = System.currentTimeMillis();
        boolean update = installed != 0 && installed != lastInstall, inside = insideApp(c, root);
        boolean daily = inside && (now - lastDaily >= DAY_MS || now < lastDaily);
        if (!update && !daily) return "none due";
        long size = sizeOf(sdmc);
        String kind = update ? "update-" + version.replaceAll("[^0-9A-Za-z.]", "") : "daily";
        String done;
        if (size > MAX_BYTES) {
            done = "skipped: the save folder holds " + (size >> 20) + " MB";
        } else {
            File base = PublicFolder.backups(c);
            if (base == null) base = SaveFolder.backups(c);
            String name = new SimpleDateFormat("yyyy-MM-dd_HHmm", Locale.ROOT).format(new Date(now)) + "_" + kind;
            File dest = new File(base, name), tmp = new File(base, name + ".part");
            try {
                base.mkdirs();
                deleteTree(tmp);
                copyTree(sdmc, new File(tmp, sdmc.getName()));
                deleteTree(dest);
                if (!tmp.renameTo(dest)) throw new IOException("can't name " + dest);
                prune(base, update ? "_update-" : "_daily");
                done = "the save backed up to " + dest + " (" + (size >> 10) + " KB" + (inside ? ", the save is in the app's own folder" : "") + ")";
            } catch (IOException e) {
                deleteTree(tmp);
                Log.w(TAG, "save backup: " + e);
                return "failed: " + e.getMessage();
            }
        }
        AppHome.writeText(state, "installed=" + installed + "\ndaily=" + (daily || inside ? now : lastDaily) + "\n");
        return done;
    }

    /** The last KEEP backups of a kind (their names end with it, after the date) kept; the older ones deleted. */
    private static void prune(File base, String kind) {
        File[] all = base.listFiles((d, n) -> n.matches("\\d{4}-\\d{2}-\\d{2}_\\d{4}" + kind + ".*") && !n.endsWith(".part"));
        if (all == null || all.length <= KEEP) return;
        Arrays.sort(all, (a, b) -> a.getName().compareTo(b.getName()));
        for (int i = 0; i < all.length - KEEP; i++) deleteTree(all[i]);
    }

    static long sizeOf(File f) {
        if (f.isFile()) return f.length();
        long n = 0;
        File[] kids = f.listFiles();
        if (kids != null) for (File k : kids) n += sizeOf(k);
        return n;
    }

    static void copyTree(File from, File to) throws IOException {
        if (from.isDirectory()) {
            if (!to.isDirectory() && !to.mkdirs()) throw new IOException("can't make " + to);
            File[] kids = from.listFiles();
            if (kids != null) for (File k : kids) copyTree(k, new File(to, k.getName()));
        } else if (from.isFile()) {
            PublicFolder.copy(from, to);
        }
    }

    static void deleteTree(File f) {
        File[] kids = f.listFiles();
        if (kids != null) for (File k : kids) deleteTree(k);
        f.delete();
    }
}
