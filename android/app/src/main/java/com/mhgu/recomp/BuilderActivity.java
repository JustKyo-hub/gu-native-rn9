package com.mhgu.recomp;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.os.StatFs;
import android.text.SpannableStringBuilder;
import android.text.Spanned;
import android.text.style.ForegroundColorSpan;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.util.Arrays;

/**
 * "Build the game code on this phone" (Settings, Game folder; or the game folder screen when the game code is missing
 * or from another version): the player's own exefs (1.4.0) from the chosen folder makes the game code here, with no PC. BuilderService does the work; this screen shows what it uses, what it
 * needs (the download, the space, the time, the heat), and then how it goes, stage by stage, and what to do if it stops.
 * The same screen and texts as MH4U for Android's (for the files each game needs).
 *
 * The idea of building the game code on the phone is Klark231's (github.com/klark231/mh4u-builder, for MH4U); this is
 * the ports' own implementation of it.
 */
public class BuilderActivity extends Activity {
    static final String EXTRA_FOLDER = "folder";
    /** Started from the game's settings: the game is running and has to start again to load the new library. */
    static final String EXTRA_FROM_GAME = "from_game";

    private boolean es, fromGame;
    private File folder, main, romfs;
    private boolean version;  // (exefs/main is 1.4.0's)
    private static final byte[] BUILD_ID = {(byte) 0xfb, 0x08, (byte) 0xf1, (byte) 0xd2, 0x0f, (byte) 0xd1, 0x20, 0x4f};
    private LinearLayout stagesBox;
    private TextView summary, status, detail, rightTitle;
    private ProgressBar bar;
    private Button go, close, free, again, anyway, heat, visible;
    private final Runnable refresh = this::show;
    /** While a build runs, the screen is shown again every second: its time goes on even when the build says nothing
     *  for a while (before, the whole screen stood still until the next line, which looked like a build stuck at 10 %). */
    private final android.os.Handler ticker = new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable tick = new Runnable() {
        @Override
        public void run() {
            if (BuilderService.job.active()) show();
            ticker.postDelayed(this, 1000);
        }
    };

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        es = Look.es();
        fromGame = getIntent().getBooleanExtra(EXTRA_FROM_GAME, false);
        String path = getIntent().getStringExtra(EXTRA_FOLDER);
        if (path == null && !BuilderService.job.folder.isEmpty()) path = BuilderService.job.folder;  // (from the notification)
        if (path == null) path = BuilderTools.readText(new File(AppHome.home(this), "game_folder.txt"));
        folder = path.isEmpty() ? null : new File(path);
        look();
        build();
        if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED)
            requestPermissions(new String[] {Manifest.permission.POST_NOTIFICATIONS}, 1);
    }

    @Override
    protected void onResume() {
        super.onResume();
        BuilderService.listen(refresh);
        show();
        ticker.postDelayed(tick, 1000);
        resumeCut();
    }

    /** A build is going on by itself once per process (resumeCut), not again if it stops. */
    private static boolean resumedOnce;

    /**
     * A build the app was closed in (state.txt still says running: Android ended the app, or the phone turned off) goes
     * on by itself when this screen opens again for the same game folder, from what it had done (BuilderService); once
     * per process, so a run that stops again waits for Go on.
     */
    private void resumeCut() {
        if (resumedOnce || BuilderService.job.active() || folder == null || main == null || romfs == null || !version) return;
        String state = BuilderService.interrupted(this);
        if (state == null) return;
        String[] w = state.split(String.valueOf((char) 10));
        if (w.length < 2 || !w[1].trim().equals(folder.getAbsolutePath())) return;
        resumedOnce = true;
        android.util.Log.i(BuilderService.TAG, "builder: the last run was cut with the app closed: it goes on by itself");
        press();
    }

    @Override
    protected void onPause() {
        super.onPause();
        BuilderService.unlisten(refresh);
        ticker.removeCallbacks(tick);
    }

    /** The folder's exefs/main (its version) and romfs. */
    private void look() {
        main = romfs = null;
        version = false;
        if (folder == null) return;
        for (File w : new File[] {folder, new File(folder, "data")})
            if (new File(w, "exefs/main").isFile()) { folder = w; break; }
        File m = new File(folder, "exefs/main"), r = new File(folder, "romfs");
        if (m.isFile()) main = m;
        if (r.isDirectory()) romfs = r;
        if (main != null) {
            byte[] head = new byte[0x48];
            try (java.io.FileInputStream in = new java.io.FileInputStream(main)) {
                version = in.read(head) == head.length && head[0] == 'N' && head[1] == 'S' && head[2] == 'O' && head[3] == '0'
                        && Arrays.equals(Arrays.copyOfRange(head, 0x40, 0x48), BUILD_ID);
            } catch (Exception ignored) {
            }
        }
    }

    // ---- the screen
    private void build() {
        int pad = Look.dp(this, 14);
        LinearLayout page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setPadding(pad * 2, Look.dp(this, 8), pad * 2, Look.dp(this, 6));
        TextView title = Look.text(this, es ? "CREAR EL CÓDIGO DEL JUEGO" : "BUILD THE GAME CODE", 20, Look.GOLD, true);
        title.setGravity(Gravity.CENTER);
        page.addView(title);
        TextView intro = Look.text(this, es
                ? "El código del juego se crea una vez, en este teléfono, desde tu propia copia. No se envía nada a ningún lado."
                : "The game's code is made once, on this phone, from your own copy. Nothing is sent anywhere.", 14, Look.CREAM, false);
        intro.setGravity(Gravity.CENTER);
        intro.setPadding(0, Look.dp(this, 2), 0, Look.dp(this, 8));
        page.addView(intro);

        LinearLayout columns = new LinearLayout(this);
        columns.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout left = panel(es ? "QUÉ USA" : "WHAT IT USES");
        summary = Look.text(this, "", 13, Look.CREAM, false);
        summary.setLineSpacing(Look.dp(this, 2), 1);
        left.addView(summary);
        // (the tools stay for the next build: this gives their space back; a later build downloads them again)
        free = Look.button(this, "", false);
        free.setOnClickListener(v -> {
            if (BuilderService.job.active()) return;
            long size = BuilderTools.used(this);
            Look.notice(this, es ? "BORRAR LAS HERRAMIENTAS" : "DELETE THE TOOLS", es
                            ? "Se borran las herramientas y lo que haya quedado de una creación (" + mb(size) + "). La librería que "
                              + "ya creaste queda en tu carpeta. Si vuelves a crearla, se descargan otra vez."
                            : "The tools and anything left from a build are deleted (" + mb(size) + "). The library you already "
                              + "made stays in your folder. If you build it again, they are downloaded again.",
                    new Look.Choice(es ? "Borrar" : "Delete", true, () -> {
                        BuilderTools.deleteTree(BuilderTools.root(this));
                        show();
                    }),
                    new Look.Choice(es ? "Cancelar" : "Cancel", false, null));
        });
        LinearLayout.LayoutParams fb = Look.fit(this, free, LinearLayout.LayoutParams.WRAP_CONTENT, 0, 38);
        fb.setMargins(0, Look.dp(this, 6), 0, 0);
        left.addView(free, fb);
        // (v11: the suggestion "Extended heat limits"; 1.2: No limit) the heat limit, as the game's settings have it
        // (HeatLimit): chooseHeatLimit
        heat = Look.button(this, "", false);
        heat.setOnClickListener(v -> chooseHeatLimit());
        LinearLayout.LayoutParams hb = Look.fit(this, heat, LinearLayout.LayoutParams.WRAP_CONTENT, 0, 38);
        hb.setMargins(0, Look.dp(this, 6), 0, 0);
        left.addView(heat, hb);
        // (v11, E8: "where are the builder's tools?") the visible folder (PublicFolder): the tools' archives, the logs and
        // the save's backups where any file manager opens them; another folder can be chosen
        visible = Look.button(this, "", false);
        visible.setOnClickListener(v -> visibleFolder());
        LinearLayout.LayoutParams vb = Look.fit(this, visible, LinearLayout.LayoutParams.WRAP_CONTENT, 0, 38);
        vb.setMargins(0, Look.dp(this, 6), 0, 0);
        left.addView(visible, vb);
        columns.addView(left, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1));

        // (the right panel: what a build needs, before the first one; then its stages and how it goes, or why it stopped)
        LinearLayout right = panel("");
        rightTitle = (TextView) right.getChildAt(0);
        stagesBox = new LinearLayout(this);
        stagesBox.setOrientation(LinearLayout.VERTICAL);
        right.addView(stagesBox);
        detail = Look.text(this, "", 13, Look.CREAM, false);
        detail.setPadding(0, Look.dp(this, 6), 0, 0);
        detail.setLineSpacing(Look.dp(this, 2), 1);
        right.addView(detail);
        LinearLayout.LayoutParams gap = new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1);
        gap.setMargins(Look.dp(this, 10), 0, 0, 0);
        columns.addView(right, gap);
        page.addView(columns);

        ScrollView scroll = new ScrollView(this);
        scroll.addView(page);
        LinearLayout whole = new LinearLayout(this);
        whole.setOrientation(LinearLayout.VERTICAL);
        whole.setBackgroundColor(Look.WINE);
        whole.addView(scroll, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1));

        bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(100);
        bar.setProgressTintList(android.content.res.ColorStateList.valueOf(Look.GOLD));
        bar.setProgressBackgroundTintList(android.content.res.ColorStateList.valueOf(Look.BRONZE));
        LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, Look.dp(this, 10));
        bp.setMargins(pad * 2, Look.dp(this, 4), pad * 2, 0);
        whole.addView(bar, bp);
        status = Look.text(this, "", 14, Look.GOLD, false);
        status.setGravity(Gravity.CENTER);
        status.setPadding(pad * 2, Look.dp(this, 4), pad * 2, Look.dp(this, 6));
        whole.addView(status);

        LinearLayout row = new LinearLayout(this);
        row.setGravity(Gravity.CENTER);
        go = Look.button(this, "", true);
        go.setOnClickListener(v -> press());
        LinearLayout.LayoutParams size = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, Look.dp(this, 46));
        size.setMargins(Look.dp(this, 8), 0, Look.dp(this, 8), 0);
        row.addView(go, size);
        close = Look.button(this, "", false);
        close.setOnClickListener(v -> leave());
        // (Start over, 1.0.1: a build half done forgotten, from the beginning next time; the tools kept unless chosen)
        again = Look.button(this, es ? "Empezar de cero" : "Start over", false);
        again.setOnClickListener(v -> startOver());
        row.addView(again, new LinearLayout.LayoutParams(size));
        row.addView(close, new LinearLayout.LayoutParams(size));
        // (paused for the battery's heat or charge: the player may go on, one compiler, BuilderService.ACTION_ANYWAY)
        anyway = Look.button(this, es ? "Seguir igual" : "Go on anyway", false);
        anyway.setOnClickListener(v -> startService(new Intent(this, BuilderService.class).setAction(BuilderService.ACTION_ANYWAY)));
        row.addView(anyway, new LinearLayout.LayoutParams(size));
        anyway.setVisibility(View.GONE);
        row.setPadding(0, 0, 0, Look.dp(this, 10));
        whole.addView(row);
        whole.setOnApplyWindowInsetsListener((v, insets) -> {
            v.setPadding(insets.getSystemWindowInsetLeft(), insets.getSystemWindowInsetTop(), insets.getSystemWindowInsetRight(),
                    insets.getSystemWindowInsetBottom());
            return insets;
        });
        setContentView(whole);
        go.requestFocus();
    }

    private LinearLayout panel(String head) {
        LinearLayout p = new LinearLayout(this);
        p.setOrientation(LinearLayout.VERTICAL);
        p.setBackground(Look.plate(this, Look.PANEL, 6));
        int pad = Look.dp(this, 12);
        p.setPadding(pad, Look.dp(this, 8), pad, Look.dp(this, 10));
        p.addView(Look.text(this, head, 13, Look.GOLD, true));
        return p;
    }

    private static String mb(long bytes) { return (bytes >> 20) + " MB"; }

    private long free() {
        try {
            return new StatFs(getFilesDir().getAbsolutePath()).getAvailableBytes();
        } catch (Exception e) {
            return Long.MAX_VALUE;
        }
    }

    /** The space a run needs now: the tools still missing, the work folder (it shrinks to nothing after a run). */
    private long needed() {
        long work = BuilderService.work(this).exists() ? BuilderTools.sizeOf(BuilderService.work(this)) : 0;
        return BuilderTools.toInstall(this) + Math.max(0, (1500L << 20) - work);
    }

    private void show() {
        BuilderService.Job j = BuilderService.job;
        boolean active = j.active();
        // what it uses
        SpannableStringBuilder s = new SpannableStringBuilder();
        line(s, es ? "Carpeta: " : "Folder: ", folder == null ? (es ? "ninguna elegida" : "none chosen") : folder.getAbsolutePath(), folder != null);
        line(s, "exefs/main: ", main == null ? (es ? "no está" : "missing") : version ? (es ? "versión 1.4.0" : "version 1.4.0")
                : (es ? "no es de la versión 1.4.0" : "not version 1.4.0"), main != null && version);
        line(s, "romfs: ", romfs == null ? (es ? "no está" : "missing") : (es ? "está" : "found"), romfs != null);
        line(s, es ? "Crea: " : "Makes: ", BuilderService.LIBRARY + es(" (+ .id), en la carpeta", " (+ .id), in the folder"), true);
        summary.setText(s);

        // the stages (once a build ran: before, the panel says what one needs)
        String interruptedRun = BuilderService.interrupted(this);
        boolean showStages = !j.status.equals("idle") || interruptedRun != null;
        rightTitle.setText(showStages ? (es ? "CÓMO VA" : "HOW IT GOES") : (es ? "QUÉ HACE FALTA" : "WHAT IT NEEDS"));
        stagesBox.setVisibility(showStages ? View.VISIBLE : View.GONE);
        stagesBox.removeAllViews();
        int at = Arrays.asList(BuilderService.STAGES).indexOf(j.stage);
        boolean ran = !j.status.equals("idle");
        for (int i = 0; i < BuilderService.STAGES.length; i++) {
            String name = BuilderService.STAGES[i];
            String mark;
            int color;
            if (!ran) { mark = "·"; color = Look.CREAM; }
            else if (j.status.equals("done") || i < at) { mark = "✓"; color = Look.GOLD; }
            else if (i == at && active) { mark = "▶"; color = Look.GOLD; }
            else if (i == at && j.status.equals("failed")) { mark = "✗"; color = Look.ALERT; }
            else { mark = "·"; color = Look.CREAM; }
            TextView t = Look.text(this, mark + "  " + BuilderText.stage(name, es)
                    + (name.equals("tools") && BuilderTools.toDownload(this) == 0 && (!ran || i < at) ? (es ? " (ya están)" : " (already here)") : ""),
                    13, color, i == at && active);
            t.setPadding(0, Look.dp(this, 3), 0, 0);
            stagesBox.addView(t);
        }

        // below: what it needs, or how it is going, or why it stopped
        long elapsed = System.currentTimeMillis() - j.started;
        String interrupted = BuilderService.interrupted(this);
        if (active) {
            detail.setTextColor(Look.CREAM);
            detail.setText((es ? "Tiempo: " : "Time: ") + BuilderText.minutes(elapsed, es) + eta(j)
                    + (es ? "\nSigue aunque apagues la pantalla o uses otra app. Deja el teléfono cargando."
                          : "\nIt goes on with the screen off or in another app. Keep the phone charging."));
        } else if (j.status.equals("failed")) {
            detail.setTextColor(Look.ALERT);
            detail.setText(BuilderText.failure(j.errorStage, j.errorText, es) + "\n\n" + (es ? "Detalle: " : "Details: ") + j.errorText);
        } else if (j.status.equals("done")) {
            detail.setTextColor(Look.CREAM);
            detail.setText((es ? "Listo en " : "Done in ") + BuilderText.minutes(elapsed, es) + ". " + (es
                    ? "El código del juego quedó en tu carpeta, junto a exefs y romfs."
                    : "The game code is in your folder, beside exefs and romfs."));
        } else {
            long dl = BuilderTools.toDownload(this), need = needed(), free = free();
            StringBuilder t = new StringBuilder();
            if (interrupted != null) t.append(es ? "La última creación se interrumpió: sigue desde donde quedó.\n\n"
                                                 : "The last build was interrupted: it goes on from where it stopped.\n\n");
            t.append(dl > 0 ? (es ? "• La primera vez descarga las herramientas, unos " + mb(dl) + ": Python (python.org) y Zig (PyPI), "
                                    + "software libre. Nunca descarga nada del juego.\n"
                                  : "• The first time it downloads the tools, about " + mb(dl) + ": Python (python.org) and Zig (PyPI), "
                                    + "free software. It never downloads anything of the game.\n")
                            : (es ? "• Las herramientas ya están en el teléfono.\n" : "• The tools are already on the phone.\n"));
            t.append(es ? "• Espacio: hacen falta " + mb(need) + " libres mientras se crea (hay " + mb(free) + "). Al terminar se "
                          + "borra lo temporal y quedan las herramientas (" + mb(BuilderTools.INSTALLED_SIZE) + ").\n"
                        : "• Space: it needs " + mb(need) + " free while it builds (there are " + mb(free) + "). When it ends the "
                          + "temporary files go and the tools stay (" + mb(BuilderTools.INSTALLED_SIZE) + ").\n");
            t.append(es ? "• Tiempo: de 10 minutos a unas 2 horas según el teléfono. Sigue con la "
                          + "pantalla apagada y, si se corta, sigue desde donde quedó.\n"
                        : "• Time: 10 minutes to about 2 hours depending on the phone. It goes on with the "
                          + "screen off and, if it is cut, it goes on from where it stopped.\n");
            t.append(es ? "• El teléfono se calienta: déjalo cargando, sin funda si puedes. Caliente, va más despacio; con la "
                          + "batería muy caliente se pausa unos minutos y sigue sola."
                        : "• The phone gets warm: keep it charging, out of its case if you can. Warm, it goes slower; with the "
                          + "battery too hot it pauses for a few minutes and goes on by itself.");
            detail.setTextColor(Look.CREAM);
            detail.setText(t);
        }

        int percent = j.status.equals("done") ? 100 : ran ? BuilderText.percent(j) : 0;
        bar.setIndeterminate(active && percent < 0);
        bar.setProgress(Math.max(0, percent));
        bar.setVisibility(ran ? View.VISIBLE : View.INVISIBLE);
        status.setTextColor(j.status.equals("failed") ? Look.ALERT : Look.GOLD);
        status.setText(active ? BuilderText.status(j, es) + (percent >= 0 ? "  (" + percent + " %)" : "")
                : j.status.equals("failed") ? (es ? "Se detuvo en: " : "Stopped at: ") + BuilderText.stage(j.stage, es)
                : j.status.equals("cancelled") ? (es ? "Cancelada. Puedes seguir cuando quieras." : "Cancelled. You can go on whenever you like.")
                : j.status.equals("done") ? (es ? "El código del juego está listo." : "The game code is ready.")
                : missing());

        boolean ready = folder != null && main != null && version && romfs != null;
        if (active) {
            go.setText(es ? "Cancelar" : "Cancel");
            go.setEnabled(true);
        } else if (j.status.equals("done")) {
            go.setText(fromGame ? (es ? "Reiniciar el juego" : "Restart the game") : (es ? "Jugar" : "Play"));
            go.setEnabled(true);
        } else {
            go.setText(j.status.equals("failed") || j.status.equals("cancelled") || interrupted != null
                    ? (es ? "Seguir" : "Go on") : (es ? "Crear" : "Build"));
            go.setEnabled(ready);
        }
        close.setText(active ? (es ? "Ocultar" : "Hide") : (es ? "Volver" : "Back"));
        anyway.setVisibility(active && j.status.startsWith("paused") && !j.anyway ? View.VISIBLE : View.GONE);
        again.setVisibility(BuilderService.halfDone(this) ? View.VISIBLE : View.GONE);
        long used = active ? 0 : BuilderTools.used(this);
        free.setText((es ? "Borrar las herramientas (" : "Delete the tools (") + mb(used) + ")");
        final int limit = HeatLimit.level(this);  // (v11; 1.2: No limit, its label red)
        heat.setText((es ? "Límite de calor: " : "Heat limit: ") + heatName(limit, es));
        if (heatInk == null) heatInk = heat.getTextColors();
        heat.setTextColor(limit != HeatLimit.NONE ? heatInk : new android.content.res.ColorStateList(
                new int[][] {{-android.R.attr.state_enabled}, {}},
                new int[] {heatInk.getColorForState(new int[] {-android.R.attr.state_enabled}, RISK), RISK}));
        heat.setEnabled(!active);
        visible.setText((es ? "Carpeta visible: " : "Visible folder: ")
                        + (SaveFolder.hasAccess(this) ? PublicFolder.shown(this) : (es ? "falta el acceso" : "no access yet")));
        visible.setEnabled(!active);
        free.setVisibility(used > (1 << 20) ? View.VISIBLE : View.GONE);
    }

    /** (1.2) No limit's warning, in red */
    private static final int RISK = android.graphics.Color.rgb(255, 84, 72);
    /** (1.2) The heat button's own colours (Look's: greyed while off), its label red with No limit */
    private android.content.res.ColorStateList heatInk;

    /** (1.2) A heat limit's name, on its button and in its notices */
    private static String heatName(int limit, boolean es) {
        return limit == HeatLimit.HIGH ? (es ? "Alto (ventilador)" : "High (fan)")
                : limit == HeatLimit.NONE ? (es ? "Sin límite" : "No limit") : "Normal";
    }

    /**
     * (v11, 1.2) The heat limit, as the game's settings have it (HeatLimit): Normal at once; High after its notice, for a
     * device with a fan (askHigh); No limit after its warning in red, at the player's own risk (askNone).
     */
    private void chooseHeatLimit() {
        final int now = HeatLimit.level(this);
        Look.notice(this, es ? "LÍMITE DE CALOR" : "HEAT LIMIT", es
                        ? "Cuánto calor aceptan la creación y el juego antes de aflojar. Ahora: " + heatName(now, true) + ".\n\n"
                          + "Normal, como viene: para teléfonos.\nAlto: para equipos con ventilador, como las consolas "
                          + "portátiles.\nSin límite: la app no afloja nada por el calor; bajo tu riesgo.\n\nAndroid y el "
                          + "fabricante frenan por su cuenta un equipo que se calienta demasiado, elijas lo que elijas: eso no "
                          + "se puede quitar desde la app."
                        : "How much heat the build and the game allow before they ease off. Now: " + heatName(now, false)
                          + ".\n\nNormal, as it comes: for phones.\nHigh: for devices with a fan, such as gaming "
                          + "handhelds.\nNo limit: the app eases off for no heat at all; at your own risk.\n\nAndroid and "
                          + "the device's maker slow a device that gets too hot down on their own, whatever you choose: that "
                          + "can't be turned off from the app.",
                new Look.Choice("Normal", now == HeatLimit.NORMAL, () -> {
                    HeatLimit.set(this, HeatLimit.NORMAL);
                    show();
                }),
                new Look.Choice(heatName(HeatLimit.HIGH, es), now == HeatLimit.HIGH, this::askHigh),
                new Look.Choice(heatName(HeatLimit.NONE, es), now == HeatLimit.NONE, this::askNone),
                new Look.Choice(es ? "Cancelar" : "Cancel", false, null));
    }

    /** (v11) High only after its notice, for a device with a fan */
    private void askHigh() {
        Look.notice(this, es ? "LÍMITE DE CALOR ALTO" : "HIGH HEAT LIMIT", es
                        ? "Solo para equipos con ventilador, como las consolas portátiles. La creación sigue con todos sus "
                          + "compiladores mientras el equipo solo está tibio, y se pausa con la batería a "
                          + (int) BuilderService.BATTERY_HOT_HIGH + " °C en vez de " + (int) BuilderService.BATTERY_HOT
                          + " °C. El juego también pone los cuadros antes que el calor.\n\nEn un teléfono sin ventilador "
                          + "puede calentarse demasiado y gastar la batería más rápido: bajo tu responsabilidad. Se "
                          + "cambia también en los ajustes del juego (Gráficos y audio, Límite de calor)."
                        : "Only for devices with a fan, such as gaming handhelds. The build keeps all its compilers while "
                          + "the device is only warm, and pauses with the battery at " + (int) BuilderService.BATTERY_HOT_HIGH
                          + " °C instead of " + (int) BuilderService.BATTERY_HOT + " °C. The game also keeps the frames "
                          + "before the heat.\n\nOn a phone without a fan it can get too hot and drain the battery "
                          + "faster: at your own risk. It is also in the game's settings (Graphics & Audio, Heat limit).",
                new Look.Choice(es ? "Usar Alto (tengo ventilador)" : "Use High (I have a fan)", true, () -> {
                    HeatLimit.set(this, HeatLimit.HIGH);
                    show();
                }),
                new Look.Choice(es ? "Cancelar" : "Cancel", false, null));
    }

    /** (1.2) No limit only after its warning, in red, and the player's yes */
    private void askNone() {
        String risk = es
                ? "Bajo tu riesgo. Ni la creación ni el juego aflojan por el calor: la creación usa todos sus compiladores "
                  + "y nunca se pausa por la temperatura de la batería, y el juego no usa los núcleos de ahorro y pide más "
                  + "velocidad antes.\n\nEl equipo puede calentarse mucho y gastar mucha más batería. Android y el "
                  + "fabricante lo siguen frenando por su cuenta si se calienta demasiado: eso no se puede quitar desde la app."
                : "At your own risk. Neither the build nor the game eases off for the heat: the build uses all its "
                  + "compilers and never pauses for the battery's temperature, and the game keeps off the power-saving cores "
                  + "and asks for more speed sooner.\n\nThe device can get very hot and use much more battery. Android and "
                  + "the device's maker still slow it down on their own when it gets too hot: that can't be turned off from "
                  + "the app.";
        SpannableStringBuilder s = new SpannableStringBuilder(risk);
        s.setSpan(new ForegroundColorSpan(RISK), 0, risk.length(), Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        s.append(es ? "\n\nSe cambia también en los ajustes del juego (Gráficos y audio, Límite de calor)."
                    : "\n\nIt is also in the game's settings (Graphics & Audio, Heat limit).");
        Look.notice(this, es ? "SIN LÍMITE DE CALOR" : "NO HEAT LIMIT", s,
                new Look.Choice(es ? "Usar Sin límite (bajo mi riesgo)" : "Use No limit (at my own risk)", true, () -> {
                    HeatLimit.set(this, HeatLimit.NONE);
                    show();
                }),
                new Look.Choice(es ? "Cancelar" : "Cancel", false, null));
    }

    private String es(String spanish, String english) { return es ? spanish : english; }

    private String eta(BuilderService.Job j) {
        if (!j.stage.equals("compile") || j.done < 3 || j.total <= j.done) return "";
        long spent = System.currentTimeMillis() - j.stageStarted;
        long left = spent * (j.total - j.done) / j.done;
        return (es ? " · quedan unos " : " · about ") + BuilderText.minutes(left, es) + (es ? "" : " left");
    }

    private String missing() {
        if (folder == null) return es ? "Primero elige la carpeta del juego." : "Choose the game's folder first.";
        if (main == null || romfs == null)
            return es ? "En la carpeta faltan exefs o romfs." : "exefs or romfs is missing from the folder.";
        if (!version) return es ? "Este exefs no es de la versión 1.4.0." : "This exefs is not version 1.4.0.";
        return es ? "Toca Crear para empezar." : "Tap Build to start.";
    }

    private void line(SpannableStringBuilder s, String label, String value, boolean ok) {
        int at = s.length();
        s.append(label);
        s.setSpan(new ForegroundColorSpan(Look.GOLD), at, s.length(), Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        at = s.length();
        s.append(value).append("\n");
        s.setSpan(new ForegroundColorSpan(ok ? Look.CREAM : Look.ALERT), at, s.length(), Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
    }

    private void press() {
        BuilderService.Job j = BuilderService.job;
        if (j.active()) {
            Look.notice(this, es ? "¿CANCELAR?" : "CANCEL?", es
                            ? "Lo ya hecho se guarda: la próxima vez sigue desde donde quedó."
                            : "What is done is kept: the next time it goes on from where it stopped.",
                    new Look.Choice(es ? "Cancelar la creación" : "Cancel the build", true,
                            () -> startService(new Intent(this, BuilderService.class).setAction(BuilderService.ACTION_CANCEL))),  // (running: no foreground start needed)
                    new Look.Choice(es ? "Seguir creando" : "Keep building", false, null));
            return;
        }
        if (j.status.equals("done")) {
            j.status = "idle";
            if (fromGame) {  // (the game holds the old code: the app starts again, as Import save does)
                // (the game runs the copy in the app's own folder: without it, the start looks at the folder again and
                // copies the new one, GameFolderActivity.verify / keepLib)
                new File(getFilesDir(), "game/libmhgugame.so").delete();
                startActivity(new Intent(this, PhoenixActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                        .putExtra(PhoenixActivity.EXTRA_PID, android.os.Process.myPid()));
                finish();
                return;
            }
            setResult(RESULT_OK);
            finish();
            return;
        }
        long need = needed(), free = free();
        if (free < need) {
            Look.notice(this, es ? "FALTA ESPACIO" : "NOT ENOUGH SPACE", es
                            ? "Hacen falta " + mb(need) + " libres en el teléfono y hay " + mb(free) + ". Libera espacio y vuelve a intentarlo."
                            : "It needs " + mb(need) + " free on the phone and there are " + mb(free) + ". Free some space and try again.",
                    new Look.Choice(es ? "Entendido" : "OK", true, null));
            return;
        }
        Intent run = new Intent(this, BuilderService.class).putExtra(BuilderService.EXTRA_GAME, folder.getAbsolutePath());
        if (Build.VERSION.SDK_INT >= 26) startForegroundService(run);
        else startService(run);
    }

    /** Start over: what the build has done is deleted, asked first; the tools stay unless the player deletes them too. */
    private void startOver() {
        if (BuilderService.job.active()) return;
        File work = BuilderService.work(this);
        long size = work.exists() ? BuilderTools.sizeOf(work) : 0;
        Look.notice(this, es ? "¿EMPEZAR DE CERO?" : "START OVER?", es
                        ? "Se borra lo que esta creación lleva hecho (" + mb(size) + "), y la próxima empieza desde el principio. Tu "
                          + "carpeta del juego, sus archivos y el código del juego que ya hayas creado quedan como están. Las "
                          + "herramientas descargadas también quedan, salvo que elijas borrarlas (una creación posterior las vuelve a "
                          + "descargar)."
                        : "What this build has done so far is deleted (" + mb(size) + "), and the next one starts from the beginning. "
                          + "Your game folder, its files and any game code already made stay as they are. The downloaded tools stay "
                          + "too, unless you choose to delete them (a later build downloads them again).",
                new Look.Choice(es ? "Empezar de cero" : "Start over", true, () -> {
                    BuilderService.startOver(this, false);
                    show();
                }),
                new Look.Choice(es ? "Empezar de cero y borrar las herramientas" : "Start over and delete the tools", false, () -> {
                    BuilderService.startOver(this, true);
                    show();
                }),
                new Look.Choice(es ? "Cancelar" : "Cancel", false, null));
    }

    private void leave() {
        if (BuilderService.job.status.equals("done") && !fromGame) setResult(RESULT_OK);
        finish();
    }

    @Override
    public void onBackPressed() { leave(); }

    /** (v11, E8) The visible folder's screen: where it is and what it keeps; another folder, or the default again. */
    private void visibleFolder() {
        if (!SaveFolder.hasAccess(this)) {
            Look.notice(this, es ? "CARPETA VISIBLE" : "VISIBLE FOLDER", es
                            ? "Para guardar las herramientas, los registros y las copias de tu partida en una carpeta que puedas "
                              + "abrir con cualquier administrador de archivos, el juego necesita el acceso a todos los archivos. "
                              + "Sin él quedan en la carpeta del juego, como antes."
                            : "To keep the tools, the logs and your save's backups in a folder any file manager opens, the game "
                              + "needs access to all files. Without it they stay in the game's own folder, as before.",
                    new Look.Choice(es ? "Dar acceso" : "Give access", true, () -> {
                        try {
                            if (android.os.Build.VERSION.SDK_INT >= 30)
                                startActivity(new android.content.Intent(android.provider.Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                                                                         android.net.Uri.parse("package:" + getPackageName())));
                            else
                                requestPermissions(new String[] {android.Manifest.permission.READ_EXTERNAL_STORAGE,
                                                                 android.Manifest.permission.WRITE_EXTERNAL_STORAGE}, 7);
                        } catch (RuntimeException ignored) {
                        }
                    }),
                    new Look.Choice(es ? "Cerrar" : "Close", false, null));
            return;
        }
        Look.notice(this, es ? "CARPETA VISIBLE" : "VISIBLE FOLDER", (es
                        ? "Las herramientas descargadas (tools), los registros (logs) y las copias de tu partida (backups) se "
                          + "guardan en " + PublicFolder.shown(this) + ", una carpeta que puedes abrir con cualquier "
                          + "administrador de archivos. Si borras las herramientas o reinstalas el juego, se toman de ahí y no "
                          + "se descargan de nuevo. La partida se copia al actualizar el juego, y cada día mientras esté dentro "
                          + "de la carpeta del juego (Android/data), que se borra al desinstalarlo."
                        : "The downloaded tools (tools), the logs (logs) and your save's backups (backups) are kept in "
                          + PublicFolder.shown(this) + ", a folder any file manager opens. If you delete the tools or reinstall "
                          + "the game, they are taken from there and not downloaded again. The save is copied when the game "
                          + "updates, and each day while it is inside the game's folder (Android/data), which uninstalling deletes."),
                new Look.Choice(es ? "Elegir otra carpeta" : "Choose another folder", true, () -> {
                    File at = PublicFolder.dir(this);
                    FolderBrowser.open(this, at != null ? at.getParentFile() : null, es ? "ELIGE LA CARPETA VISIBLE" : "CHOOSE THE VISIBLE FOLDER",
                            dir -> new File(dir, "tools").isDirectory() || new File(dir, "backups").isDirectory(),
                            (dir, holds) -> holds ? (es ? "✓ Aquí ya hay herramientas o copias." : "✓ There are tools or backups here.")
                                                  : (es ? "Se crean aquí las carpetas tools, logs y backups." : "The folders tools, logs and backups are made here."),
                            dir -> {
                                if (!PublicFolder.choose(this, dir))
                                    Look.notice(this, es ? "NO SE PUEDE USAR" : "IT CAN'T BE USED", es ? "No se puede escribir en esa carpeta." : "That folder can't be written.",
                                            new Look.Choice(es ? "Cerrar" : "Close", true, null));
                                show();
                            }, null, true);
                }),
                new Look.Choice(es ? "Usar " + android.os.Environment.DIRECTORY_DOCUMENTS + "/" + PublicFolder.NAME
                                   : "Use " + android.os.Environment.DIRECTORY_DOCUMENTS + "/" + PublicFolder.NAME, false, () -> {
                    PublicFolder.choose(this, null);
                    show();
                }),
                new Look.Choice(es ? "Cerrar" : "Close", false, null));
    }
}
