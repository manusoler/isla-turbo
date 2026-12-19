package es.islaturbo.juego;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.SharedPreferences;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.util.Log;
import android.view.Choreographer;
import android.view.DisplayCutout;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import javax.microedition.khronos.egl.EGL10;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.egl.EGLDisplay;
import javax.microedition.khronos.opengles.GL10;

@SuppressWarnings("deprecation")
public final class Isla extends Activity {
    static { System.loadLibrary("isla"); }
    private static native boolean init(long progress, long missions, long e0, long e1, long e2, long e3,
                                       int day);
    private static native long missions();
    private static native long extra(int word);
    private static native void today(int day);
    private static native void size(int w, int h, int left, int right, int top, int bottom);
    private static native long render();
    private static native boolean needsFrame();
    private static native void touch(int action, int id, float x, float y);
    private static native boolean back();
    private static native long paused();
    private static native void pcm(short[] block);
    private static native void quiet();

    private static final String TAG = "IslaTurbo";
    private SharedPreferences prefs;
    private Motor view;
    private volatile Thread audio;
    private volatile boolean active;
    private volatile boolean focused;
    private boolean running;
    private long previousFrame;
    private final Choreographer.FrameCallback frame = new Choreographer.FrameCallback() {
        @Override
        public void doFrame(long now) {
            if (!running)
                return;
            if (view.animating && now - previousFrame >= 15500000L) {
                view.requestRender();
                previousFrame = now;
            }
            Choreographer.getInstance().postFrameCallback(this);
        }
    };
    private void save(long state) {
        if (state == 0)
            return;
        SharedPreferences.Editor editor =
            prefs.edit().putLong("partida", state).putLong("misiones", missions());
        for (int i = 0; i < 4; i++)
            editor.putLong("extra" + i, extra(i));
        editor.apply();
    }
    // Número de día local, para que el reto del día cambie a medianoche.
    private static int day() {
        long now = System.currentTimeMillis();
        return (int)((now + java.util.TimeZone.getDefault().getOffset(now)) / 86400000L);
    }

    @Override
    public void onCreate(Bundle bundle) {
        super.onCreate(bundle);
        prefs = getSharedPreferences("isla", MODE_PRIVATE);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams params = getWindow().getAttributes();
            params.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(params);
        }
        view = new Motor();
        setContentView(view);
        immersive();
    }
    private void immersive() {
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                c.hide(WindowInsets.Type.systemBars());
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN |
                View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        }
    }
    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        focused = hasFocus;
        if (hasFocus)
            immersive();
        else if (running && view != null)
            view.queueEvent(() -> save(paused()));
    }
    @Override
    protected void onResume() {
        super.onResume();
        view.onResume();
        final int day = day();
        view.queueEvent(() -> today(day));
        view.requestRender();
        running = true;
        Choreographer.getInstance().postFrameCallback(frame);
        active = true;
        audio = new Thread(this::stream, "Sonido");
        audio.start();
        immersive();
    }
    @Override
    protected void onPause() {
        running = false;
        active = false;
        Choreographer.getInstance().removeFrameCallback(frame);
        view.queueEvent(() -> save(paused()));
        view.onPause();
        if (audio != null) {
            try {
                audio.join(350);
            } catch (InterruptedException ex) {
                Thread.currentThread().interrupt();
            }
            audio = null;
        }
        super.onPause();
    }
    @Override
    public void onBackPressed() {
        view.queueEvent(() -> {
            if (back())
                runOnUiThread(this::finish);
            view.requestRender();
        });
    }
    private void stream() {
        Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
        final int hz = 24000;
        AudioTrack track = null;
        try {
            int min =
                AudioTrack.getMinBufferSize(hz, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
            if (min < 0)
                return;
            track = new AudioTrack.Builder()
                        .setAudioAttributes(new AudioAttributes.Builder()
                                                .setUsage(AudioAttributes.USAGE_GAME)
                                                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                                                .build())
                        .setAudioFormat(new AudioFormat.Builder()
                                            .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                                            .setSampleRate(hz)
                                            .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                                            .build())
                        .setBufferSizeInBytes(Math.max(3072, min))
                        .setTransferMode(AudioTrack.MODE_STREAM)
                        .build();
            if (track.getState() != AudioTrack.STATE_INITIALIZED)
                return;
            short[] block = new short[384], zeros = new short[384];
            quiet();
            track.play();
            while (active && audio == Thread.currentThread()) {
                boolean audible = focused;
                if (audible)
                    pcm(block);
                if (track.write(audible ? block : zeros, 0, block.length, AudioTrack.WRITE_BLOCKING) < 0)
                    break;
            }
        } catch (RuntimeException ex) {
            Log.w(TAG, "Sonido no disponible", ex);
        } finally {
            if (track != null)
                track.release();
        }
    }

    private final class Motor extends GLSurfaceView implements GLSurfaceView.Renderer {
        private volatile boolean animating = true;
        private volatile int left, right, top, bottom;
        private int surfaceW, surfaceH;
        Motor() {
            super(Isla.this);
            setEGLContextClientVersion(3);
            setEGLConfigChooser(Isla::selectConfig);
            setPreserveEGLContextOnPause(true);
            setRenderer(this);
            setRenderMode(RENDERMODE_WHEN_DIRTY);
            setFocusable(true);
            setFocusableInTouchMode(true);
        }
        @Override
        public WindowInsets onApplyWindowInsets(WindowInsets insets) {
            if (Build.VERSION.SDK_INT >= 28) {
                DisplayCutout cut = insets.getDisplayCutout();
                left = cut == null ? 0 : cut.getSafeInsetLeft();
                right = cut == null ? 0 : cut.getSafeInsetRight();
                top = cut == null ? 0 : cut.getSafeInsetTop();
                bottom = cut == null ? 0 : cut.getSafeInsetBottom();
                queueEvent(this::layoutGame);
            }
            return super.onApplyWindowInsets(insets);
        }
        @Override
        protected void onSizeChanged(int width, int height, int oldW, int oldH) {
            super.onSizeChanged(width, height, oldW, oldH);
            if (width > 0 && height > 0) {
                float scale = Math.min(1f, Math.min(1920f / width, 900f / height));
                getHolder().setFixedSize(Math.round(width * scale), Math.round(height * scale));
            }
        }
        private void layoutGame() {
            float sx = surfaceW / (float)Math.max(1, getWidth());
            float sy = surfaceH / (float)Math.max(1, getHeight());
            if (surfaceW > 0 && surfaceH > 0)
                size(surfaceW, surfaceH, Math.round(left * sx), Math.round(right * sx), Math.round(top * sy),
                     Math.round(bottom * sy));
        }
        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            if (!init(prefs.getLong("partida", 0), prefs.getLong("misiones", 0), prefs.getLong("extra0", 0),
                      prefs.getLong("extra1", 0), prefs.getLong("extra2", 0), prefs.getLong("extra3", 0),
                      day())) {
                runOnUiThread(() -> {
                    if (!isFinishing())
                        new AlertDialog.Builder(Isla.this)
                            .setMessage("No se ha podido iniciar el modo 3D de este dispositivo.")
                            .setPositiveButton("Cerrar", (dialog, which) -> finish())
                            .show();
                });
            }
        }
        @Override
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            surfaceW = width;
            surfaceH = height;
            layoutGame();
        }
        @Override
        public void onDrawFrame(GL10 gl) {
            save(render());
            animating = Isla.needsFrame();
        }
        private void input(MotionEvent event, int action, int index) {
            final int id = event.getPointerId(index);
            final float x = event.getX(index) / Math.max(1, getWidth());
            final float y = event.getY(index) / Math.max(1, getHeight());
            queueEvent(() -> {
                touch(action, id, x, y);
                if (!animating)
                    requestRender();
            });
        }
        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int index = event.getActionIndex();
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                case MotionEvent.ACTION_POINTER_DOWN:
                    input(event, 0, index);
                    break;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_POINTER_UP:
                    input(event, 1, index);
                    break;
                case MotionEvent.ACTION_MOVE:
                    for (int i = 0; i < event.getPointerCount(); i++)
                        input(event, 2, i);
                    break;
                case MotionEvent.ACTION_CANCEL:
                    queueEvent(() -> {
                        touch(3, 0, 0, 0);
                        requestRender();
                    });
                    break;
            }
            return true;
        }
    }
    private static EGLConfig selectConfig(EGL10 egl, EGLDisplay display) {
        for (int depth : new int[] {24, 16}) {
            for (int samples : new int[] {4, 2, 0}) {
                int[] attributes = {EGL10.EGL_RENDERABLE_TYPE,
                                    0x0040,
                                    EGL10.EGL_SURFACE_TYPE,
                                    EGL10.EGL_WINDOW_BIT,
                                    EGL10.EGL_RED_SIZE,
                                    8,
                                    EGL10.EGL_GREEN_SIZE,
                                    8,
                                    EGL10.EGL_BLUE_SIZE,
                                    8,
                                    EGL10.EGL_DEPTH_SIZE,
                                    depth,
                                    EGL10.EGL_SAMPLE_BUFFERS,
                                    samples > 0 ? 1 : 0,
                                    EGL10.EGL_SAMPLES,
                                    samples,
                                    EGL10.EGL_NONE};
                int[] number = new int[1];
                EGLConfig[] cfg = new EGLConfig[1];
                if (egl.eglChooseConfig(display, attributes, cfg, 1, number) && number[0] > 0)
                    return cfg[0];
            }
        }
        EGLConfig[] fallback = new EGLConfig[1];
        int[] attrs = {EGL10.EGL_DEPTH_SIZE, 16, EGL10.EGL_RENDERABLE_TYPE, 4, EGL10.EGL_NONE};
        egl.eglChooseConfig(display, attrs, fallback, 1, new int[1]);
        return fallback[0];
    }
}
