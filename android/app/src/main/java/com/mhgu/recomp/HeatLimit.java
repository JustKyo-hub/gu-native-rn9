package com.mhgu.recomp;

import android.content.Context;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.IOException;
import java.util.Locale;

/**
 * The heat limit (v11, the suggestion "Extended heat limits": a gaming handheld with a fan): heat_limit.txt in the app's
 * folder, "high" or "normal" (none: normal, as the app comes). A file of its own because both sides write it: the game's
 * settings (Graphics & Audio: Heat limit, runtime/settings_panel.cpp, runtime/platform/android_perf.c's heat_limit.txt)
 * and the builder's screen (BuilderActivity). High: the phone build keeps all its compilers while the device is only warm
 * and pauses at a hotter battery (BuilderService.heatState's `high`), and the game keeps the frames before the heat
 * (android_perf.c). The same class as the MH4U, MH3U and MHXX apps'.
 */
final class HeatLimit {
    private HeatLimit() {}

    static File file(Context c) { return new File(AppHome.home(c), "heat_limit.txt"); }

    static boolean high(Context c) {
        try (BufferedReader r = new BufferedReader(new FileReader(file(c)))) {
            String line = r.readLine();
            return line != null && line.trim().toLowerCase(Locale.ROOT).equals("high");
        } catch (IOException e) {
            return false;
        }
    }

    static boolean set(Context c, boolean high) {
        try (FileWriter w = new FileWriter(file(c), false)) {
            w.write(high ? "high\n" : "normal\n");
            return true;
        } catch (IOException e) {
            return false;
        }
    }
}
