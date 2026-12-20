package com.mhgu.recomp;

import android.app.Dialog;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.hardware.Sensor;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.util.Log;
import android.util.TypedValue;
import android.view.Display;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.Surface;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * MHGU: la actividad de SDL que arranca el runtime (libmain.so, SDL_main en runtime/main.c).
 *
 * Los archivos del jugador van en la carpeta externa de la app (Android/data/com.mhgu.recomp/files):
 *   data/exefs, data/romfs  la copia propia del juego, si no se eligió otra carpeta (GameFolderActivity)
 *   mods/, cheats/          como en PC
 *   mhgurecomp.ini, log.txt, cache/, MHGURecomp/save/
 */
public class GameActivity extends SDLActivity {
    private static final String TAG = "MHGU";

    @Override
    protected String[] getLibraries() {
        return new String[] { "c++_shared", "SDL3", "mhguffmpeg", "main" };
    }

    private boolean viaEntry;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        // A start that skipped the entry screen (GameFolderActivity: its file checks, the app's folder, the save folder's
        // start gate, the notices) goes there first, and it starts the game again: brought back from Recents after the
        // game ended or Android closed it (Recents restores this task with its old intent), a controller plugged in.
        // Without the gate a save folder that couldn't be reached, or another device's game still open on it, went unasked.
        if (!GameFolderActivity.gameStarted) {
            viaEntry = true;
            Log.i(TAG, "a start without the entry screen: it goes first");
            super.onCreate(savedInstanceState);  // (finishes at once: startElsewhere)
            startActivity(new Intent(this, GameFolderActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            overridePendingTransition(0, 0);
            return;
        }
        Diag.install(this);  // (1.0.1: the versions seen, a Java crash's stack for Share log)
        try {  // (1.2: the settings' Check now only in the official app, the one that can update itself: Updater)
            if (Updater.official(this)) android.system.Os.setenv("MH_UPDATER", "1", true);
        } catch (Exception e) {
            Log.w(TAG, "updater: " + e);
        }
        prepareFiles();
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        pickRefreshRate();
        Diag.logToGame(this);  // (the phone and the app into log.txt, off this thread)
        Diag.watch(this);      // (and what changes while the game runs: the network, the heat, power saving)
        watching = true;
        watchRefreshRate();
    }

    private boolean watching;

    @Override
    protected void onDestroy() {
        if (watching) Diag.unwatch(this);
        if (rateListener != null) ((DisplayManager) getSystemService(DISPLAY_SERVICE)).unregisterDisplayListener(rateListener);
        rateListener = null;
        super.onDestroy();
    }

    // (1.0.1, diag) the system's memory warnings and the window's mode, as events in log.txt with the session's time
    @Override
    public void onTrimMemory(int level) {
        if (watching) Diag.event("the system trims memory: " + Diag.trimLevel(level));
        super.onTrimMemory(level);
    }

    @Override
    public void onLowMemory() {
        if (watching) Diag.event("the system is out of memory (onLowMemory)");
        super.onLowMemory();
    }

    @Override
    public void onMultiWindowModeChanged(boolean on, android.content.res.Configuration config) {
        if (watching) Diag.event(on ? "split screen / a window of its own" : "full screen again");
        super.onMultiWindowModeChanged(on, config);
    }

    @Override
    public void onConfigurationChanged(android.content.res.Configuration config) {
        if (watching)
            Diag.event("the configuration changed: " + config.screenWidthDp + "x" + config.screenHeightDp + " dp, "
                       + (config.orientation == android.content.res.Configuration.ORIENTATION_LANDSCAPE ? "landscape" : "portrait")
                       + ", " + config.densityDpi + " dpi");
        super.onConfigurationChanged(config);
    }

    @Override
    protected boolean startElsewhere() {
        return viaEntry;
    }

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new GameSurface(context);
    }

    // MHGU_PERF_NO_ACCEL=1 (runtime/ui.c lo avisa una vez al arrancar: perfNoAccel): SDL no escucha el acelerómetro (unos
    // 50 eventos por segundo en el hilo de la interfaz que nada lee: el juego tiene sus sensores siempre quietos,
    // runtime/hle/input.c); el giro de 180 grados que SDL notaba con él lo dice el DisplayManager al cambiar la rotación de
    // la pantalla (onNativeRotationChanged, como antes). El giro del cuadro y el notch no dependen de esto: los hace el
    // sistema (orientación sensorLandscape) y los insets. Encendido por defecto; 0: el acelerómetro de SDL, como siempre.
    private static boolean noAccel;  // (sólo en el hilo de la interfaz)

    /** MHGU_PERF_NO_ACCEL=1 (runtime/ui.c, desde el hilo de SDL, una vez al arrancar). */
    public static void perfNoAccel() {
        SDLActivity activity = mSingleton;
        if (activity == null) return;
        activity.runOnUiThread(() -> {
            noAccel = true;
            if (mSurface instanceof GameSurface) ((GameSurface) mSurface).accelOff();
            Log.i(TAG, "perf: no accelerometer listener; the display's rotation from the DisplayManager");
        });
    }

    /** La superficie de SDL con el acelerómetro cambiado por un DisplayListener cuando noAccel (MHGU_PERF_NO_ACCEL=1). */
    static class GameSurface extends SDLSurface {
        private boolean accelOn;  // (SDL lo pidió: entre su resume y su pause)
        private DisplayManager.DisplayListener rotationListener;

        GameSurface(Context context) {
            super(context);
        }

        @Override
        protected void enableSensor(int sensortype, boolean enabled) {
            if (sensortype != Sensor.TYPE_ACCELEROMETER) {
                super.enableSensor(sensortype, enabled);
                return;
            }
            accelOn = enabled;
            if (noAccel) watchRotation(enabled);
            else super.enableSensor(sensortype, enabled);
        }

        /** El aviso llegó con el acelerómetro ya registrado (el arranque lo registra antes de que corra el runtime). */
        void accelOff() {
            if (!accelOn) return;
            super.enableSensor(Sensor.TYPE_ACCELEROMETER, false);
            watchRotation(true);
        }

        private void watchRotation(boolean on) {
            DisplayManager dm = (DisplayManager) getContext().getSystemService(Context.DISPLAY_SERVICE);
            if (dm == null) return;
            if (on && rotationListener == null) {
                rotationListener = new DisplayManager.DisplayListener() {
                    @Override public void onDisplayAdded(int displayId) {}
                    @Override public void onDisplayRemoved(int displayId) {}
                    @Override public void onDisplayChanged(int displayId) {
                        if (displayId == mDisplay.getDisplayId()) rotationNow();
                    }
                };
                dm.registerDisplayListener(rotationListener, null);  // (en el hilo de la interfaz, como el sensor)
                rotationNow();  // (un giro mientras nada escuchaba: en pausa)
            } else if (!on && rotationListener != null) {
                dm.unregisterDisplayListener(rotationListener);
                rotationListener = null;
            }
        }

        /** Lo mismo que SDLSurface.onSensorChanged hace con la rotación en cada lectura del acelerómetro. */
        private void rotationNow() {
            int rotation;
            switch (mDisplay.getRotation()) {
                case Surface.ROTATION_90: rotation = 90; break;
                case Surface.ROTATION_180: rotation = 180; break;
                case Surface.ROTATION_270: rotation = 270; break;
                default: rotation = 0; break;
            }
            if (rotation != mCurrentRotation) {
                mCurrentRotation = rotation;
                onNativeRotationChanged(rotation);
                Log.i(TAG, "display rotation " + rotation);
            }
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        pickRefreshRate();
        barsHandler.removeCallbacks(barsCheck);
        barsHandler.postDelayed(barsCheck, BARS_CHECK_MS);
    }

    @Override
    protected void onPause() {
        barsHandler.removeCallbacks(barsCheck);
        SaveFolder.IO.execute(() -> SaveFolder.remember(this));  // (1.2: the save as this device leaves it)
        super.onPause();
    }

    // (1.2) In the background, this device's mark out of the save folder (a phone closed from there leaves none), in
    // again when it comes back, with a word when another device saved or opened the save meanwhile
    @Override
    protected void onStart() {
        super.onStart();
        SaveFolder.IO.execute(() -> {
            int what = SaveFolder.back(this);
            if (what != SaveFolder.BACK_FINE) runOnUiThread(() -> { backPending = what; if (hasWindowFocus()) backShow(); });
        });
    }

    // (1.2) what SaveFolder.back found, shown once this window has the focus
    private int backPending;
    private void backShow() {
        int what = backPending;
        backPending = 0;
        if (what != 0) SaveFolderActivity.backNotice(this, what);
    }

    @Override
    protected void onStop() {
        SaveFolder.IO.execute(() -> SaveFolder.away(this));
        super.onStop();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        // (the notification shade, a dialog of the system's, a call's screen: back from it, the bars hidden again)
        if (hasFocus) barsHandler.postDelayed(() -> hideBarsIfShown("the focus back"), 300);
        if (hasFocus) backShow();  // (1.2: a word kept for the window's focus: the game's window may be made again on its way back)
    }

    // ---- (fix1208) the system bars hidden again after a notification
    /**
     * After a notification the status bar stayed over the game on some phones (an Infinix Note 30, XOS 13: a black band at
     * the top, MH3U; the player saw it in the other ports too): SDL hides the bars once, and again 2 s after the old
     * visibility listener says they came back, which those phones never call. Here they are hidden again when the window
     * gets its focus back, and every BARS_CHECK_MS while it has it if the window's insets say a bar shows: from Android 11
     * through the insets controller, a swipe from the edge showing them for a moment (BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE),
     * before with SDL's own immersive flags. Not in split screen or a window of its own (DeX, freeform): the bars belong to
     * the system there.
     */
    static final long BARS_CHECK_MS = 3000;
    private final android.os.Handler barsHandler = new android.os.Handler(android.os.Looper.getMainLooper());
    private int barsTold;
    private final Runnable barsCheck = new Runnable() {
        @Override
        public void run() {
            if (hasWindowFocus()) hideBarsIfShown("a check");
            barsHandler.postDelayed(this, BARS_CHECK_MS);
        }
    };

    private void hideBarsIfShown(String when) {
        try {
            if (!mFullscreenModeActive || isInMultiWindowMode() || !hasWindowFocus()) return;
            View decor = getWindow().getDecorView();
            boolean shown;
            if (Build.VERSION.SDK_INT >= 30) {
                android.view.WindowInsets in = decor.getRootWindowInsets();
                shown = in != null && (in.isVisible(android.view.WindowInsets.Type.statusBars())
                                       || in.isVisible(android.view.WindowInsets.Type.navigationBars()));
            } else {
                int want = View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION;
                shown = (decor.getSystemUiVisibility() & want) != want;
            }
            if (!shown) return;
            if (Build.VERSION.SDK_INT >= 30) {
                android.view.WindowInsetsController c = getWindow().getInsetsController();
                if (c != null) {
                    c.setSystemBarsBehavior(android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                    c.hide(android.view.WindowInsets.Type.systemBars());
                }
            }
            decor.setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.INVISIBLE);
            if (barsTold < 5 && watching) {
                barsTold++;
                Diag.event("the system bars showed over the game (" + when + "): hidden again" + (barsTold == 5 ? " (no more of these lines)" : ""));
            }
        } catch (RuntimeException e) {
            Log.w(TAG, "system bars: " + e);
        }
    }

    /**
     * "Guardar y reiniciar" del menú de opciones (runtime/ui.c restart_application, por JNI desde el hilo de SDL):
     * PhoenixActivity, en su propio proceso, espera a que este termine (el código nativo hace exit(0) al volver de acá,
     * y su atexit guarda la caché de pipelines) y lanza la app de nuevo. Si no se puede, una excepción: el menú dice
     * entonces que el reinicio falló y el juego sigue.
     */
    public static void restartApp() {
        SDLActivity activity = mSingleton;
        if (activity == null) throw new IllegalStateException("restartApp: no activity");
        Intent intent = new Intent(activity, PhoenixActivity.class);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        intent.putExtra(PhoenixActivity.EXTRA_PID, Process.myPid());
        activity.startActivity(intent);
        Log.i(TAG, "restart: PhoenixActivity, pid " + Process.myPid());
    }

    /** Los carteles del programa (SDL_ShowMessageBox) con los colores de las ventanas del juego. */
    @Override
    protected void messageboxCreateAndShow(Bundle args) {
        final int wine = Color.rgb(10, 15, 22), cream = Color.rgb(248, 251, 255), gold = Color.rgb(104, 218, 255);
        final int bronze = Color.rgb(16, 32, 48), edge = Color.rgb(72, 192, 242);
        final Dialog dialog = new Dialog(this);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        dialog.setCancelable(false);
        dialog.setOnDismissListener(d -> {
            synchronized (messageboxSelection) {
                messageboxSelection.notify();
            }
        });

        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(24), dp(16), dp(24), dp(18));
        GradientDrawable plate = new GradientDrawable();
        plate.setColor(wine);
        plate.setStroke(dp(2), edge);
        plate.setCornerRadius(dp(6));
        box.setBackground(plate);

        TextView title = new TextView(this);
        title.setText(args.getString("title"));
        title.setTextColor(gold);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 19);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setGravity(Gravity.CENTER);
        box.addView(title);
        View rule = new View(this);
        rule.setBackgroundColor(edge);
        LinearLayout.LayoutParams ruleSize = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(1));
        ruleSize.setMargins(0, dp(10), 0, dp(14));
        box.addView(rule, ruleSize);
        TextView message = new TextView(this);
        message.setText(args.getString("message"));
        message.setTextColor(cream);
        message.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        message.setGravity(Gravity.CENTER);
        box.addView(message);

        LinearLayout row = new LinearLayout(this);
        row.setGravity(Gravity.CENTER);
        row.setPadding(0, dp(16), 0, 0);
        int[] ids = args.getIntArray("buttonIds");
        String[] texts = args.getStringArray("buttonTexts");
        Button first = null;
        for (int i = 0; i < texts.length; i++) {
            final int id = ids[i];
            Button button = new Button(this);
            button.setText(texts[i]);
            button.setAllCaps(false);
            button.setTextColor(cream);
            GradientDrawable face = new GradientDrawable();
            face.setColor(bronze);
            face.setStroke(dp(2), edge);
            face.setCornerRadius(dp(6));
            button.setBackground(face);
            button.setOnClickListener(v -> {
                messageboxSelection[0] = id;
                dialog.dismiss();
            });
            LinearLayout.LayoutParams size = new LinearLayout.LayoutParams(dp(120), dp(44));
            size.setMargins(dp(6), 0, dp(6), 0);
            row.addView(button, size);
            if (first == null) first = button;
        }
        box.addView(row);
        final Button main = first;
        dialog.setOnKeyListener((d, key, event) -> {  // (un joystick: A o B)
            if (main == null || (key != KeyEvent.KEYCODE_BUTTON_A && key != KeyEvent.KEYCODE_BUTTON_B
                    && key != KeyEvent.KEYCODE_ENTER && key != KeyEvent.KEYCODE_ESCAPE)) return false;
            if (event.getAction() == KeyEvent.ACTION_UP) main.performClick();
            return true;
        });
        dialog.setContentView(box);
        Window window = dialog.getWindow();
        if (window != null) {
            window.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
            window.setLayout((int) (getResources().getDisplayMetrics().widthPixels * .52f), WindowManager.LayoutParams.WRAP_CONTENT);
        }
        dialog.show();
    }

    private int dp(int v) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v, getResources().getDisplayMetrics());
    }

    /** El informe de entrada del log (runtime/host_input.c, por JNI desde el hilo de SDL): los dispositivos de entrada
     *  como los lista Android y las teclas de mando de los que no se leen como mando (#87). "" si nada cambió. */
    public static String inputReport(boolean changed) {
        return org.libsdl.app.SDLControllerManager.inputReport(changed);
    }

    /** Teclado y mouse conectados (runtime/host_input.c, por JNI desde el hilo de SDL): 1 un teclado físico con letras,
     *  2 un mouse, los dos sumados. Con los dos, las opciones muestran las teclas y el mouse. */
    public static int keyboardMouse() {
        return org.libsdl.app.SDLControllerManager.keyboardMouse();
    }

    /** (1.0.2) The phone's keyboard over the window, for the chat window while Say something is typed (runtime/settings_panel.cpp keyboard_top, by JNI from
     *  the game's thread): {its height over the window's bottom, the window's width, its height}, in the window's pixels; null when it
     *  isn't known. */
    public static int[] imeInsets() {
        SDLActivity activity = mSingleton;
        if (activity == null) return null;
        try {
            View decor = activity.getWindow().getDecorView();
            int ime = 0;
            if (Build.VERSION.SDK_INT >= 30) {
                android.view.WindowInsets insets = decor.getRootWindowInsets();
                if (insets != null) ime = insets.getInsets(android.view.WindowInsets.Type.ime()).bottom;
            } else {
                android.graphics.Rect r = new android.graphics.Rect();
                decor.getWindowVisibleDisplayFrame(r);
                ime = Math.max(0, decor.getHeight() - r.bottom);
            }
            return new int[] {ime, decor.getWidth(), decor.getHeight()};
        } catch (Exception e) {
            return null;
        }
    }

    /** Ajustes -> Licencias (runtime/ui.c show_licenses, por JNI desde el hilo de SDL). */
    public static void showLicenses() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, LicensesActivity.class));
    }

    /** Ajustes -> Importar partida. */
    public static void showSaveImport() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, SaveImportActivity.class));
    }

    /** Settings -> Import DLC and event quests (S37): runtime/ui.c ui_request_activity. */
    public static void showExtraImport() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, ExtraImportActivity.class));
    }

    /** Settings -> Shortcut with your image (S56): runtime/ui.c ui_request_activity. */
    public static void showShortcut() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, ShortcutActivity.class));
    }

    /**
     * (1.2) Settings -> System -> Check now (only shown in the official app: MH_UPDATER, onCreate): UpdateActivity asks
     * GitHub now, over the game.
     */
    public static void showUpdater() {
        SDLActivity activity = mSingleton;
        if (activity != null)
            activity.startActivity(new Intent(activity, UpdateActivity.class).putExtra(UpdateActivity.EXTRA_MODE, "manual")
                                                                             .putExtra(UpdateActivity.EXTRA_IN_GAME, true));
    }

    /** Ajustes -> Carpeta de partidas. */
    public static void showSaveFolder() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, SaveFolderActivity.class));
    }

    /** Ajustes -> Gráficos -> Driver de GPU. */
    public static void showDrivers() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, DriverActivity.class));
    }

    /** Ajustes -> Trucos / Mods: el importador (ImportActivity). */
    public static void importCheats() { startImport(ImportActivity.CHEATS); }
    public static void importMod() { startImport(ImportActivity.MOD); }
    public static void importDlc() { startImport(ImportActivity.DLC); }
    private static void startImport(int kind) {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, ImportActivity.class).putExtra(ImportActivity.KIND, kind));
    }

    /** The layout editor's Picture -> Add pictures (runtime/touch.cpp request_pictures): the buttons' own pictures. */
    public static void importPictures() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, PicturesActivity.class));
    }

    /** Ajustes -> Perfiles de controles -> un perfil -> Exportar / Importar (runtime/touch.cpp, S3): su .zip, afuera o adentro. */
    public static void exportProfile() { startProfileZip(false); }
    public static void importProfile() { startProfileZip(true); }
    private static void startProfileZip(boolean in) {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, ProfileZipActivity.class).putExtra("import", in));
    }

    public static void showSaveExport() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, SaveExportActivity.class));
    }

    /** Ajustes -> Compartir registro. */
    public static void showShareLog() {
        SDLActivity activity = mSingleton;
        if (activity != null) activity.startActivity(new Intent(activity, LogShareActivity.class));
    }

    /** El juego se cierra por un error (runtime/platform/android.c): la pantalla para compartir el registro, en su proceso. */
    public static void crashReport() {
        SDLActivity activity = mSingleton;
        if (activity == null) throw new IllegalStateException("crashReport: no activity");
        Intent intent = new Intent(activity, LogShareActivity.class);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        intent.putExtra(LogShareActivity.EXTRA_CRASH, true);
        activity.startActivity(intent);
    }

    /** Lo mismo, cuando el runtime sabe qué pasó (runtime/hle/abort.c): "file_cut", un archivo del juego cortado o dañado. */
    public static void crashReportWhy(String why) {
        SDLActivity activity = mSingleton;
        if (activity == null) throw new IllegalStateException("crashReport: no activity");
        Intent intent = new Intent(activity, LogShareActivity.class);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        intent.putExtra(LogShareActivity.EXTRA_CRASH, true);
        intent.putExtra(LogShareActivity.EXTRA_WHY, why);
        activity.startActivity(intent);
    }

    /** LAN (runtime/net/ldn.c): sin este permiso, muchos teléfonos descartan por Wi-Fi los paquetes de búsqueda de sala. */
    public static void lanSearch(boolean on) {
        SDLActivity activity = mSingleton;
        if (activity == null) return;
        try {
            synchronized (GameActivity.class) {
                if (lanLock == null) {
                    android.net.wifi.WifiManager wifi = (android.net.wifi.WifiManager) activity.getApplicationContext().getSystemService(WIFI_SERVICE);
                    if (wifi == null) return;
                    lanLock = wifi.createMulticastLock("mhgu-lan");
                    lanLock.setReferenceCounted(false);
                }
                if (on) lanLock.acquire();
                else if (lanLock.isHeld()) lanLock.release();
                Diag.event("LAN: Wi-Fi broadcasts " + (on ? "on" : "off"));
            }
        } catch (RuntimeException e) {
            Log.w(TAG, "LAN: " + e);
        }
    }
    private static android.net.wifi.WifiManager.MulticastLock lanLock;

    /** Ajustes -> Carpeta del juego. */
    /** Settings -> Build the game code (runtime/ui.c): the on-phone builder, over the game (which starts again to load it). */
    public static void showBuilder() {
        SDLActivity activity = mSingleton;
        if (activity != null)
            activity.startActivity(new Intent(activity, BuilderActivity.class).putExtra(BuilderActivity.EXTRA_FROM_GAME, true));
    }

    public static void showGameFolder() {
        SDLActivity activity = mSingleton;
        if (activity != null) {
            Intent intent = new Intent(activity, GameFolderActivity.class);
            intent.putExtra(GameFolderActivity.EXTRA_CHANGE, true);
            activity.startActivity(intent);
        }
    }

    private static volatile float frameCap;  // (el límite de FPS de los ajustes; 0: aún no se sabe, o sin límite)

    /** El límite de FPS cambió (runtime/ui.c): la pantalla lo sigue. */
    public static void setFrameCap(float fps) {
        frameCap = fps;
        SDLActivity activity = mSingleton;
        if (activity instanceof GameActivity) activity.runOnUiThread(((GameActivity) activity)::pickRefreshRate);
    }

    private static volatile boolean frameGen;  // ([Graphics] FrameGen: the refresh rate at twice the limit, pickRefreshRate)

    /** [Graphics] FrameGen se prendió o se apagó (runtime/ui.c): la pantalla elige de nuevo su tasa de refresco. */
    public static void setFrameGen(boolean on) {
        if (frameGen == on) return;
        frameGen = on;
        SDLActivity activity = mSingleton;
        if (activity instanceof GameActivity) activity.runOnUiThread(((GameActivity) activity)::pickRefreshRate);
    }

    // (1.0.1) The screen's refresh rate as it changes, the system's own switches too (a Galaxy S25 Ultra's panel went
    // 60 -> 120 -> 60 Hz by itself 3 minutes into a 30 FPS run with frame generation): an event in log.txt, with the rate
    // pickRefreshRate asked for. At most 40 a session (a panel that changes its rate by itself all the time)
    private DisplayManager.DisplayListener rateListener;
    private volatile float rateAsked;
    private float rateSeen;
    private int rateEvents;

    private void watchRefreshRate() {
        try {
            final DisplayManager dm = (DisplayManager) getSystemService(DISPLAY_SERVICE);
            Display display = Build.VERSION.SDK_INT >= 30 ? getDisplay() : getWindowManager().getDefaultDisplay();
            if (dm == null || display == null) return;
            final int id = display.getDisplayId();
            rateSeen = display.getRefreshRate();
            rateListener = new DisplayManager.DisplayListener() {
                @Override public void onDisplayAdded(int displayId) {}
                @Override public void onDisplayRemoved(int displayId) {}
                @Override public void onDisplayChanged(int displayId) {
                    if (displayId != id || rateEvents >= 40) return;
                    Display d = dm.getDisplay(id);
                    if (d == null) return;
                    float rate = d.getRefreshRate();
                    if (Math.abs(rate - rateSeen) < .5f) return;
                    rateEvents++;
                    Diag.event("the screen's refresh rate is now " + rate + " Hz, " + rateSeen + " Hz before (asked for "
                               + rateAsked + " Hz)" + (rateEvents == 40 ? " (no more of these this session)" : ""));
                    rateSeen = rate;
                }
            };
            dm.registerDisplayListener(rateListener, null);  // (on this thread, the interface's)
        } catch (Exception e) {
            Log.w(TAG, "refresh rate listener: " + e);
        }
    }

    /**
     * Cuánto antes de un vsync hay que entregar un búfer para que se vea en él (Display.getPresentationDeadlineNanos):
     * el margen de los presents con hora (runtime/nvn/vulkan/present_pacing.c). 0 si no se sabe. Como el del MH4U.
     */
    public static long presentationDeadlineNs() {
        SDLActivity activity = mSingleton;
        if (activity == null) return 0;
        try {
            Display display = Build.VERSION.SDK_INT >= 30 ? activity.getDisplay() : activity.getWindowManager().getDefaultDisplay();
            return display != null ? display.getPresentationDeadlineNanos() : 0;
        } catch (Exception e) {
            return 0;
        }
    }

    /**
     * El HDR10 de la pantalla (runtime/nvn/vulkan/device.c vk_screen_hdr_nits, la salida HDR de Opciones > Gráficos y audio >
     * Color): el brillo pico que la pantalla pide para HDR, en nits; 0 si tiene HDR10 sin decir el pico; -1 si no tiene.
     * Solo se pregunta: nada de la ventana ni del sistema cambia.
     */
    public static float hdrScreenNits() {
        SDLActivity activity = mSingleton;
        if (activity == null) return -1;
        try {
            Display display = Build.VERSION.SDK_INT >= 30 ? activity.getDisplay() : activity.getWindowManager().getDefaultDisplay();
            if (display == null) return -1;
            boolean hdr10 = false;
            Display.HdrCapabilities caps = display.getHdrCapabilities();
            int[] types = caps != null ? caps.getSupportedHdrTypes() : null;
            if (Build.VERSION.SDK_INT >= 34 && display.getMode() != null) types = display.getMode().getSupportedHdrTypes();
            if (types != null)
                for (int t : types)
                    if (t == Display.HdrCapabilities.HDR_TYPE_HDR10 || t == Display.HdrCapabilities.HDR_TYPE_HDR10_PLUS) hdr10 = true;
            if (!hdr10) return -1;
            float peak = caps != null ? caps.getDesiredMaxLuminance() : 0;
            return peak > 0 && peak < 10000 ? peak : 0;
        } catch (Exception e) {
            return -1;
        }
    }

    /**
     * La tasa de refresco más baja que alcanza para el límite de FPS, nunca menos de 60: una pantalla a 120 Hz con el juego
     * a 60 gasta batería y calienta el teléfono sin mostrar nada más. Sin límite conocido, la más alta.
     * Con la generación de cuadros ([Graphics] FrameGen, 1.0.1): la más baja que sea el doble del límite o más, si la
     * pantalla tiene una (límite 60: 120 Hz; 30: 60 Hz), porque la imagen hecha entre dos del juego necesita el límite a la
     * mitad de la tasa o menos; si no tiene, la de siempre. Sin FrameGen, exactamente la de antes.
     */
    private void pickRefreshRate() {
        try {
            Display display = Build.VERSION.SDK_INT >= 30 ? getDisplay() : getWindowManager().getDefaultDisplay();
            if (display == null) return;
            Display.Mode current = display.getMode(), best = null, fastest = current, doubled = null;
            float want = frameCap > 0 ? Math.max(frameCap, 60) - .5f : Float.MAX_VALUE;
            float twice = frameGen && frameCap > 0 ? 2 * frameCap - .5f : Float.MAX_VALUE;  // (FrameGen off: never)
            for (Display.Mode m : display.getSupportedModes()) {
                if (m.getPhysicalWidth() != current.getPhysicalWidth() || m.getPhysicalHeight() != current.getPhysicalHeight()) continue;
                if (m.getRefreshRate() > fastest.getRefreshRate()) fastest = m;
                if (m.getRefreshRate() >= want && (best == null || m.getRefreshRate() < best.getRefreshRate())) best = m;
                if (m.getRefreshRate() >= twice && (doubled == null || m.getRefreshRate() < doubled.getRefreshRate())) doubled = m;
            }
            if (best == null) best = fastest;
            if (doubled != null) best = doubled;
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.preferredDisplayModeId = best.getModeId();
            lp.preferredRefreshRate = best.getRefreshRate();
            getWindow().setAttributes(lp);
            rateAsked = best.getRefreshRate();
            String fg = !frameGen || frameCap <= 0 ? "" : doubled != null ? ", frame generation: twice the limit or more"
                                                                          : ", frame generation: no rate twice the limit";
            Diag.event("display mode " + best.getPhysicalWidth() + "x" + best.getPhysicalHeight() + " @ " + best.getRefreshRate()
                       + " Hz (the FPS limit " + frameCap + fg + ")");
        } catch (Exception e) {
            Log.w(TAG, "refresh rate: " + e);
        }
    }

    /** Crea las carpetas del jugador y copia lo que el APK trae para ellas (la lista de pipelines). */
    private void prepareFiles() {
        AppHome.ensure(this);  // (a start without GameFolderActivity: a controller plugged in)
        SaveFolder.applyPending(this);  // (before the game: Ajustes -> Carpeta de partidas)
        SaveImportActivity.applyPending(this);  // (before the game: Ajustes -> Importar partida)
        File home = AppHome.home(this);
        new File(home, "data").mkdirs();
        new File(home, "mods").mkdirs();
        new File(home, "cheats").mkdirs();
        copyAsset("pipelines.list", new File(home, "pipelines.list"));
        // los trucos opcionales del port (comer / beber más rápido): la primera vez, apagados (cheats/_off.txt: el
        // runtime enciende todo truco que encuentra salvo los listados ahí; la pestaña Trucos lo reescribe)
        // (una sola vez: si el jugador lo borra o lo renombra con '_', no vuelve)
        android.content.SharedPreferences prefs = getSharedPreferences("mhgu", MODE_PRIVATE);
        if (!prefs.getBoolean("cheats_eat_installed", false)) {
            File eat = new File(home, "cheats/comer_rapido.txt");
            if (copyAsset("cheats/comer_rapido.txt", eat)) {
                try (OutputStream o = new FileOutputStream(new File(home, "cheats/_off.txt"), true)) {
                    o.write(("\ncomer_rapido.txt\tComer rapido siempre (beber x1.7, carne x1.8)\n"
                            + "comer_rapido.txt\tBeber muy rapido (x2.5)\n").getBytes("UTF-8"));
                    prefs.edit().putBoolean("cheats_eat_installed", true).apply();
                } catch (Exception e) {
                    Log.w(TAG, "cheats/_off.txt: " + e);
                }
            }
        }
    }

    private boolean copyAsset(String name, File to) {  // (false: it could not be copied)
        try (InputStream in = getAssets().open(name)) {
            long size = in.available();
            if (to.exists() && to.length() == size) return true;
            try (OutputStream out = new FileOutputStream(to)) {
                byte[] buf = new byte[1 << 16];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            }
            return true;
        } catch (Exception e) {
            Log.w(TAG, "asset " + name + ": " + e);
            return false;
        }
    }
}
