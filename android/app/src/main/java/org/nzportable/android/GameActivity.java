// SPDX-License-Identifier: GPL-2.0-or-later
package org.nzportable.android;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.util.Log;
import android.view.View;
import android.app.AlertDialog;
import android.widget.EditText;
import android.text.InputType;
import android.view.WindowManager;
import org.libsdl.app.SDLActivity;

public final class GameActivity extends SDLActivity {
    private PowerManager power;
    private RetroTouchBridge touch;
    private LanNetwork lanNetwork;
    private AudioManager audio;
    private AudioFocusRequest focusRequest;
    // A call, an alarm or another media app takes the audio away: pause game audio instead of mixing over it.
    // Ducking (AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK) is left to the system's automatic ducking.
    private final AudioManager.OnAudioFocusChangeListener focusListener = change -> {
        if (change == AudioManager.AUDIOFOCUS_GAIN) nativeAudioFocus(true);
        else if (change == AudioManager.AUDIOFOCUS_LOSS || change == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT) nativeAudioFocus(false);
    };
    private void requestAudioFocus() {
        if (audio == null || focusRequest != null) return;
        AudioAttributes attributes = new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
            .setContentType(AudioAttributes.CONTENT_TYPE_UNKNOWN).build();
        focusRequest = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
            .setAudioAttributes(attributes).setOnAudioFocusChangeListener(focusListener).build();
        if (audio.requestAudioFocus(focusRequest) == AudioManager.AUDIOFOCUS_REQUEST_FAILED) Log.w("NZPortable", "audio focus not granted");
    }
    private void abandonAudioFocus() {
        if (audio != null && focusRequest != null) audio.abandonAudioFocusRequest(focusRequest);
        focusRequest = null;
    }
    // Callbacks only enqueue SDL user-events. Engine data is never mutated on the UI thread.
    static native void nativeSetLogDirectory(String path);
    static native void nativeTouchAction(String action, boolean pressed);
    static native void nativeTouchMove(float x, float y);
    static native void nativeTouchLook(float dx, float dy);
    static native void nativeTouchNeutral();
    static native void nativeAudioFocus(boolean hasFocus);
    static native void nativeLanConnect(String address);
    static native void nativeLanSetName(String name);
    static native void nativeLanSetPlayerName(String name);

    @Override protected String[] getLibraries() { return new String[]{"SDL2", "SDL2_mixer", "main"}; }
    @Override protected String[] getArguments() {
        // No hard-coded framebuffer dimensions or command-line overrides:
        // archived graphics settings win on every subsequent launch.
        return new String[]{"-basedir", new java.io.File(getFilesDir(),"game").getAbsolutePath()};
    }
    @Override protected void onCreate(Bundle state) {
        power=(PowerManager)getSystemService(POWER_SERVICE);
        audio=(AudioManager)getSystemService(AUDIO_SERVICE);
        super.onCreate(state);
        java.io.File logDir = getExternalFilesDir(null);
        if (logDir != null) nativeSetLogDirectory(logDir.getAbsolutePath());
        installJavaCrashHandler();
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if(Build.VERSION.SDK_INT>=28){WindowManager.LayoutParams p=getWindow().getAttributes();
            p.layoutInDisplayCutoutMode=WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_NEVER;getWindow().setAttributes(p);}
        LanLog.init(this);
        lanNetwork = new LanNetwork(this);
        touch = new RetroTouchBridge(this);
        touch.setPlaying(false, 0);
        Log.i("NZPortable","Device="+Build.MODEL+" hardware="+Build.HARDWARE+" ABI="+android.os.Process.is64Bit());
        immersive();
    }

    private void installJavaCrashHandler() {
        final Thread.UncaughtExceptionHandler previous =
            Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((thread, error) -> {
            java.io.File dir = getExternalFilesDir(null);
            if (dir != null) {
                java.io.File report = new java.io.File(dir, "nzp-java-crash.txt");
                try (java.io.PrintWriter out = new java.io.PrintWriter(
                        new java.io.FileWriter(report, false))) {
                    out.println("NZPortable Java crash");
                    out.println("Device=" + Build.MODEL + " hardware=" + Build.HARDWARE
                        + " SDK=" + Build.VERSION.SDK_INT);
                    out.println("Thread=" + thread.getName());
                    error.printStackTrace(out);
                } catch (java.io.IOException ignored) { }
            }
            if (previous != null) previous.uncaughtException(thread, error);
        });
    }

    // Called from the SDL render thread on state changes, not on every frame.
    public void setTouchControlsVisible(final boolean playing, final int policy) {
        runOnUiThread(new Runnable() {
            @Override public void run() {
                if (touch == null) return;
                boolean shown = touch.setPlaying(playing, policy);
                nativeTouchOverlayShown(shown, touch.controllerDetected, policy);
            }
        });
    }
    // Called from the SDL thread by the options menu: opens the stick zone / size editor.
    public void openStickEditor() {
        runOnUiThread(new Runnable() {
            @Override public void run() {
                if (touch != null) touch.openStickEditor();
            }
        });
    }
    // Back closes the stick editor (without saving) instead of reaching the engine's menu.
    @Override public boolean dispatchKeyEvent(android.view.KeyEvent event) {
        if (event.getKeyCode() == android.view.KeyEvent.KEYCODE_BACK && touch != null && touch.stickEditorOpen()) {
            if (event.getAction() == android.view.KeyEvent.ACTION_UP) touch.handleBack();
            return true;
        }
        return super.dispatchKeyEvent(event);
    }
    // Called from the SDL thread when the touch_dynamic_stick setting changes (and once at start).
    public void setDynamicStick(final boolean dynamic) {
        runOnUiThread(new Runnable() {
            @Override public void run() {
                if (touch != null) touch.setDynamic(dynamic);
            }
        });
    }
    /** Tells the engine whether the Java overlay is visible; if not, the engine draws its own buttons. */
    static native void nativeTouchOverlayShown(boolean shown, boolean controllerDetected, int policy);
    // Called by the SDL engine, dialogs run on Android's UI thread.
    public void openLanAddressDialog() {
        runOnUiThread(() -> {
            EditText field = new EditText(this);
            field.setSingleLine(true);
            field.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
            field.setHint("192.168.1.10:26000");
            new AlertDialog.Builder(this)
                .setTitle(Lang.t(this,"lan_connect_title"))
                .setView(field)
                .setPositiveButton(Lang.t(this,"connect"), (dialog, which) ->
                    nativeLanConnect(field.getText().toString().trim()))
                .setNegativeButton("CANCEL", null).show();
        });
    }
    public void openLanServerNameDialog() {
        runOnUiThread(() -> {
            EditText field = new EditText(this);
            field.setSingleLine(true);
            field.setHint("NZPortable LAN");
            new AlertDialog.Builder(this)
                .setTitle(Lang.t(this,"lan_name_title"))
                .setView(field)
                .setPositiveButton(Lang.t(this,"save"), (dialog, which) ->
                    nativeLanSetName(field.getText().toString().trim()))
                .setNegativeButton("CANCEL", null).show();
        });
    }
    public void promptLanPlayerName(final String previous) {
        runOnUiThread(() -> {
            EditText field=new EditText(this);
            field.setSingleLine(true);
            field.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PERSON_NAME);
            field.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(15)});
            field.setText(previous==null?"player":previous);
            field.selectAll();
            new AlertDialog.Builder(this)
                .setTitle(Lang.t(this,"nick_title"))
                .setMessage(Lang.t(this,"nick_msg"))
                .setView(field)
                .setPositiveButton(Lang.t(this,"save"), (dialog,which) ->
                    nativeLanSetPlayerName(field.getText().toString().trim()))
                .setNegativeButton(Lang.t(this,"cancel"),null).show();
        });
    }
    // Compatibility entry points for the extended LAN co-op menu.
    public void promptLanAddress() { openLanAddressDialog(); }
    public void promptLanName() { openLanServerNameDialog(); }
    private void immersive(){getWindow().getDecorView().setSystemUiVisibility(
        View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
        |View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_STABLE);}
    @Override public void onWindowFocusChanged(boolean focused){super.onWindowFocusChanged(focused);if(focused)immersive();}
    public int getThermalStatus(){return Build.VERSION.SDK_INT>=29&&power!=null?power.getCurrentThermalStatus():0;}
    @Override protected void onResume(){super.onResume();requestAudioFocus();if(lanNetwork!=null)lanNetwork.start();}
    @Override protected void onPause(){if(touch!=null)touch.reset();if(lanNetwork!=null)lanNetwork.stop();abandonAudioFocus();super.onPause();}
    @Override protected void onDestroy(){
        boolean finished=isFinishing()&&!isChangingConfigurations();
        if(touch!=null){touch.reset();touch=null;}
        super.onDestroy();
        if(finished){LanLog.markCleanExit(this);android.os.Process.killProcess(android.os.Process.myPid());}
    }
}
