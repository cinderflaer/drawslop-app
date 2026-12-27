package app.drawslop;

import android.app.*;
import android.content.*;
import android.graphics.*;
import android.net.Uri;
import android.os.*;
import android.provider.*;
import android.text.InputType;
import android.util.*;
import android.view.*;
import android.view.inputmethod.*;
import android.widget.*;
import java.io.*;
import java.nio.ByteBuffer;
import java.util.*;

/** The one screen of Drawslop. Everything seen is drawn by native code; this passes on pen, fingers and keys, and asks Android for files, pictures and letters. */
public class Main extends Activity implements SurfaceHolder.Callback {
    static { System.loadLibrary("drawslop"); }
    native void start(String dir, float scale, String script, boolean keep);
    native void window(Surface s, int w, int h);
    native void away(boolean y);
    native void points(int kind, int dev, int id, int flags, float[] v, long[] t, int n);
    native void key(int kind, int k, int flags);
    native void answer(String path);
    native void hand(String path);
    /** Everything written so far reaches the disk. */
    static native void settle();

    static boolean started;
    static final String[] EXT = {"slop", "slop", "svg", "png", "svg", "png", "slopbrush", "slopbrush", "pdf", "jpg", "ai"};
    Canvas_ view;
    File docs;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        // Native code runs once per process: a second screen in the same process starts it afresh.
        if (started) { finish(); startActivity(new Intent(this, Main.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); android.os.Process.killProcess(android.os.Process.myPid()); return; }
        started = true;
        getWindow().setDecorFitsSystemWindows(false);
        getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        view = new Canvas_(this);
        view.getHolder().addCallback(this);
        FrameLayout all = new FrameLayout(this); all.addView(view); setContentView(all);
        // As on the iPad: it stays on while one looks at the drawing.
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        view.requestFocus();
        docs = new File(getFilesDir(), "Drawslop");
        docs.mkdirs();
        DisplayMetrics m = new DisplayMetrics();
        getWindowManager().getDefaultDisplay().getRealMetrics(m);
        // As large to the eye as on the iPad, where a point is 1/132 of an inch.
        float ppi = m.xdpi > 60 && m.xdpi < 700 ? m.xdpi : m.densityDpi;
        float scale = Math.max(1f, Math.round(ppi / 132f * 20) / 20f);
        files = new Files(this, docs);
        watchAgain();
        // Not again when Android brings the app back: that file was taken in the first time.
        if (b == null && (getIntent().getFlags() & Intent.FLAG_ACTIVITY_LAUNCHED_FROM_HISTORY) == 0) opened(getIntent());
        Runnable go = () -> start(docs.getPath(), scale, getIntent().getStringExtra("script"), getIntent().getBooleanExtra("keep", false));
        List<String> todo = files.packed();
        if (todo.isEmpty()) { go.run(); return; }
        // The app reads its brushes when it starts, so it starts once they are there.
        TextView t = new TextView(this); t.setText("Unpacking brushes…"); t.setTextColor(0xffdddddd); t.setBackgroundColor(0xff1c1c1c); t.setGravity(Gravity.CENTER); t.setTextSize(17); t.setClickable(true); all.addView(t);
        new Thread(() -> {
            boolean ok = files.unpack(todo, n -> runOnUiThread(() -> t.setText("Unpacking brushes… " + n + "%")));
            runOnUiThread(() -> { all.removeView(t); view.requestFocus(); go.run(); if (!ok) Toast.makeText(this, "Not all brushes could be unpacked. Is the tablet full? The rest follows at the next start.", Toast.LENGTH_LONG).show(); });
        }).start();
    }
    Files files;
    @Override public void onWindowFocusChanged(boolean on) {
        super.onWindowFocusChanged(on);
        WindowInsetsController c = getWindow().getInsetsController();
        if (on && c != null) { c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); c.hide(WindowInsets.Type.systemBars()); }
    }
    @Override protected void onPause() { super.onPause(); away(true); }
    @Override protected void onResume() { super.onResume(); away(false); }
    @Override public void onBackPressed() { if (view.typing) typing(0); else key(5, 27, 0); }
    @Override public void surfaceCreated(SurfaceHolder h) {}
    @Override public void surfaceChanged(SurfaceHolder h, int f, int w, int t) { window(h.getSurface(), w, t); }
    @Override public void surfaceDestroyed(SurfaceHolder h) { window(null, 0, 0); }

    class Canvas_ extends SurfaceView {
        boolean typing, done;
        final int[] ids = new int[64];
        int next;
        final float[] v = new float[5 * 256];
        final long[] t = new long[256];
        Canvas_(Context c) { super(c); setFocusable(true); setFocusableInTouchMode(true); setKeepScreenOn(false); setPointerIcon(PointerIcon.getSystemIcon(c, PointerIcon.TYPE_CROSSHAIR)); }
        int mods(int meta) { return ((meta & (KeyEvent.META_CTRL_ON | KeyEvent.META_META_ON)) != 0 ? 8 : 0) | ((meta & KeyEvent.META_SHIFT_ON) != 0 ? 16 : 0) | ((meta & KeyEvent.META_ALT_ON) != 0 ? 32 : 0); }
        void put(MotionEvent e, int p, int at, int n) { // at: which earlier point, -1 for the newest
            boolean pen = e.getToolType(p) == MotionEvent.TOOL_TYPE_STYLUS || e.getToolType(p) == MotionEvent.TOOL_TYPE_ERASER;
            v[n * 5] = at < 0 ? e.getX(p) : e.getHistoricalX(p, at);
            v[n * 5 + 1] = at < 0 ? e.getY(p) : e.getHistoricalY(p, at);
            v[n * 5 + 2] = !pen ? .5f : Math.min(1, at < 0 ? e.getPressure(p) : e.getHistoricalPressure(p, at));
            float lean = pen ? at < 0 ? e.getAxisValue(MotionEvent.AXIS_TILT, p) : e.getHistoricalAxisValue(MotionEvent.AXIS_TILT, p, at) : 0, dir = at < 0 ? e.getOrientation(p) : e.getHistoricalOrientation(p, at);
            double r = Math.sin(lean), z = Math.cos(lean);
            v[n * 5 + 3] = (float) Math.toDegrees(Math.atan2(-Math.sin(dir) * r, z));
            v[n * 5 + 4] = (float) Math.toDegrees(Math.atan2(Math.cos(dir) * r, z));
            t[n] = at < 0 ? e.getEventTime() : e.getHistoricalEventTime(at);
        }
        void send(MotionEvent e, int kind, int p) {
            int tool = e.getToolType(p), dev = tool == MotionEvent.TOOL_TYPE_STYLUS || tool == MotionEvent.TOOL_TYPE_ERASER ? 1 : tool == MotionEvent.TOOL_TYPE_MOUSE ? 0 : 2, i = e.getPointerId(p) & 63;
            if (kind == 1 || ids[i] == 0) ids[i] = ++next;
            int f = mods(e.getMetaState()) | (tool == MotionEvent.TOOL_TYPE_ERASER ? 1 : 0) | ((e.getButtonState() & (MotionEvent.BUTTON_STYLUS_PRIMARY | MotionEvent.BUTTON_SECONDARY)) != 0 ? 2 : 0) | ((e.getButtonState() & MotionEvent.BUTTON_TERTIARY) != 0 ? 4 : 0);
            int n = 0, h = kind == 2 || kind == 10 ? Math.min(255, e.getHistorySize()) : 0;
            for (int k = 0; k < h; k++) put(e, p, k, n++);
            put(e, p, -1, n++);
            points(kind, dev, ids[i], f, v, t, n);
            if (kind == 3 || kind == 11) ids[i] = 0;
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            int a = e.getActionMasked(), p = e.getActionIndex();
            if (a == MotionEvent.ACTION_DOWN) requestUnbufferedDispatch(e);
            if (a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_POINTER_DOWN) send(e, 1, p);
            else if (a == MotionEvent.ACTION_MOVE) for (int i = 0; i < e.getPointerCount(); i++) send(e, 2, i);
            // A palm that Android took for a finger is taken back.
            else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_POINTER_UP) send(e, (e.getFlags() & MotionEvent.FLAG_CANCELED) != 0 ? 11 : 3, p);
            else if (a == MotionEvent.ACTION_CANCEL) for (int i = 0; i < e.getPointerCount(); i++) send(e, 11, i);
            return true;
        }
        @Override public boolean onHoverEvent(MotionEvent e) { if (e.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT) points(14, 0, 1, 0, v, t, 1); else send(e, 10, 0); return true; }
        @Override public boolean onGenericMotionEvent(MotionEvent e) {
            if (e.getActionMasked() != MotionEvent.ACTION_SCROLL) return super.onGenericMotionEvent(e);
            v[0] = e.getX(); v[1] = e.getY(); v[2] = e.getAxisValue(MotionEvent.AXIS_VSCROLL); v[3] = v[4] = 0; t[0] = e.getEventTime(); points(4, 0, 1, mods(e.getMetaState()), v, t, 1); return true;
        }
        int vk(int c) {
            if (c >= KeyEvent.KEYCODE_A && c <= KeyEvent.KEYCODE_Z) return 65 + c - KeyEvent.KEYCODE_A;
            if (c >= KeyEvent.KEYCODE_0 && c <= KeyEvent.KEYCODE_9) return 48 + c - KeyEvent.KEYCODE_0;
            if (c >= KeyEvent.KEYCODE_F1 && c <= KeyEvent.KEYCODE_F12) return 112 + c - KeyEvent.KEYCODE_F1;
            switch (c) {
                case KeyEvent.KEYCODE_ENTER: case KeyEvent.KEYCODE_NUMPAD_ENTER: return 13; case KeyEvent.KEYCODE_ESCAPE: return 27; case KeyEvent.KEYCODE_DEL: return 8; case KeyEvent.KEYCODE_FORWARD_DEL: return 46;
                case KeyEvent.KEYCODE_TAB: return 9; case KeyEvent.KEYCODE_SPACE: return 32; case KeyEvent.KEYCODE_DPAD_LEFT: return 37; case KeyEvent.KEYCODE_DPAD_UP: return 38; case KeyEvent.KEYCODE_DPAD_RIGHT: return 39; case KeyEvent.KEYCODE_DPAD_DOWN: return 40;
                case KeyEvent.KEYCODE_LEFT_BRACKET: return 219; case KeyEvent.KEYCODE_RIGHT_BRACKET: return 221; case KeyEvent.KEYCODE_EQUALS: return 187; case KeyEvent.KEYCODE_MINUS: return 189; case KeyEvent.KEYCODE_COMMA: return 188; case KeyEvent.KEYCODE_PERIOD: return 190;
                case KeyEvent.KEYCODE_SHIFT_LEFT: case KeyEvent.KEYCODE_SHIFT_RIGHT: return 16; case KeyEvent.KEYCODE_CTRL_LEFT: case KeyEvent.KEYCODE_CTRL_RIGHT: case KeyEvent.KEYCODE_META_LEFT: case KeyEvent.KEYCODE_META_RIGHT: return 17; case KeyEvent.KEYCODE_ALT_LEFT: case KeyEvent.KEYCODE_ALT_RIGHT: return 18;
            }
            return 0;
        }
        @Override public boolean onKeyDown(int c, KeyEvent e) {
            int k = vk(c); if (k == 0) return super.onKeyDown(c, e);
            Main.this.key(5, k, mods(e.getMetaState()) | (e.getRepeatCount() > 0 ? 64 : 0));
            if (typing) { int u = e.getUnicodeChar(); if (k == 8 || k == 13) Main.this.key(13, k, 0); else if (u >= 32 && (mods(e.getMetaState()) & 8) == 0) Main.this.key(13, u, 0); }
            return true;
        }
        @Override public boolean onKeyUp(int c, KeyEvent e) { int k = vk(c); if (k == 0) return super.onKeyUp(c, e); Main.this.key(6, k, mods(e.getMetaState())); return true; }
        @Override public boolean onKeyPreIme(int c, KeyEvent e) { if (c == KeyEvent.KEYCODE_BACK && typing) { if (e.getAction() == KeyEvent.ACTION_UP) { typing(0); Main.this.key(13, 27, 0); } return true; } return super.onKeyPreIme(c, e); }
        @Override public boolean onCheckIsTextEditor() { return typing; }
        @Override public InputConnection onCreateInputConnection(EditorInfo o) {
            if (!typing) return null;
            o.inputType = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
            o.imeOptions = (done ? EditorInfo.IME_ACTION_DONE : EditorInfo.IME_ACTION_SEARCH) | EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_FLAG_NO_FULLSCREEN;
            return new BaseInputConnection(this, false) {
                @Override public boolean commitText(CharSequence s, int p) { for (int i = 0; i < s.length(); i++) Main.this.key(13, s.charAt(i) == '\n' ? 13 : s.charAt(i), 0); return true; }
                @Override public boolean setComposingText(CharSequence s, int p) { return commitText(s, p); }
                @Override public boolean deleteSurroundingText(int a, int b) { for (int i = 0; i < a; i++) Main.this.key(13, 8, 0); return true; }
                @Override public boolean performEditorAction(int a) { Main.this.key(13, 13, 0); return true; }
            };
        }
    }

    // ---- called by native code, on its own thread
    void typing(int on) {
        runOnUiThread(() -> { InputMethodManager m = getSystemService(InputMethodManager.class); view.typing = on != 0; view.done = on == 2;
            if (on != 0) { view.requestFocus(); m.restartInput(view); m.showSoftInput(view, 0); } else m.hideSoftInputFromWindow(view.getWindowToken(), 0); });
    }
    /** Whether native code waits for the name of a file. Not after Android ended the app behind a picker: then nobody does. */
    volatile boolean asking;
    void reply(String path) { asking = false; answer(path); }
    void ask(int kind, String name) { asking = true; runOnUiThread(() -> { if (kind == 0 || kind == 2 || kind == 3 || kind == 6 || kind >= 8) save(EXT[kind], name.isEmpty() ? "Untitled" : name); else open(kind); }); }
    void save(String ext, String was) {
        EditText f = new EditText(this); f.setText(was); f.setSingleLine(); f.setSelectAllOnFocus(true);
        FrameLayout box = new FrameLayout(this); int q = (int) (20 * getResources().getDisplayMetrics().density); box.setPadding(q, q / 2, q, 0); box.addView(f);
        new AlertDialog.Builder(this).setTitle("Save as").setView(box).setOnCancelListener(d -> reply(null)).setNegativeButton("Cancel", (d, i) -> reply(null)).setPositiveButton("Save", (d, i) -> {
            String s = f.getText().toString().replace('/', '-').trim(); while (s.startsWith(".")) s = s.substring(1); if (s.isEmpty()) s = "Untitled";
            String n = s; File p = new File(docs, s.endsWith("." + ext) ? s : s + "." + ext);
            if (!p.exists()) { chose(p); return; }
            new AlertDialog.Builder(this).setTitle("Replace “" + p.getName() + "”?").setCancelable(false).setNegativeButton("Rename", (e, j) -> save(ext, n)).setPositiveButton("Replace", (e, j) -> chose(p)).show();
        }).show();
    }
    /** Drawings and brushes: those in the app's own folder first, and a way to all other files. */
    void open(int kind) {
        File[] mine = kind == 1 || kind == 7 ? docs.listFiles(f -> f.getName().endsWith("." + EXT[kind]) && !f.getName().equals("autosave.slop")) : null; // that one is the app's own, and saving to it would damage it
        if (mine == null || mine.length == 0) { pick(kind); return; }
        Arrays.sort(mine, (a, b) -> Long.compare(b.lastModified(), a.lastModified()));
        String[] names = new String[mine.length]; for (int i = 0; i < names.length; i++) names[i] = mine[i].getName();
        new AlertDialog.Builder(this).setTitle("Open").setItems(names, (d, i) -> reply(mine[i].getPath())).setOnCancelListener(d -> reply(null)).setNegativeButton("Cancel", (d, i) -> reply(null)).setNeutralButton("Other files…", (d, i) -> pick(kind)).show();
    }
    void pick(int kind) {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType(kind == 5 ? "image/*" : "*/*");
        if (kind == 4) i.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{"image/svg+xml", "image/svg", "text/xml", "application/xml"});
        try { startActivityForResult(i, 1 + kind); } catch (ActivityNotFoundException e) { reply(null); }
    }
    @Override protected void onActivityResult(int req, int res, Intent d) {
        Uri u = res == RESULT_OK && d != null ? d.getData() : null; boolean waits = asking;
        if (!waits && (u == null || req != 2)) return;
        new Thread(() -> { String p = u == null ? null : req == 2 && waits ? files.reach(u) : files.fetch(u); if (waits) reply(p); else if (p != null) hand(p); }).start();
    }
    /** Called by native code: writes a drawing back to where it was picked, see Files. */
    int put(String path, ByteBuffer data) { return files.put(path, data); }
    static void copy(InputStream i, File f) throws IOException { try (OutputStream o = new FileOutputStream(f)) { byte[] b = new byte[1 << 16]; for (int n; (n = i.read(b)) > 0; ) o.write(b, 0, n); } }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); opened(i); }
    void opened(Intent i) {
        Uri u = Intent.ACTION_VIEW.equals(i.getAction()) ? i.getData() : Intent.ACTION_SEND.equals(i.getAction()) ? (Uri) i.getParcelableExtra(Intent.EXTRA_STREAM) : null;
        if (u != null) new Thread(() -> { String p = files.fetch(u); if (p != null) hand(p); else runOnUiThread(() -> Toast.makeText(this, "Could not read that file", Toast.LENGTH_LONG).show()); }).start();
    }
    /** A finished export goes to Download/Drawslop, and the share menu opens for it. */
    void share(String path) {
        File f = new File(path); String type = type(path);
        try {
            Uri u = publish(f, type);
            runOnUiThread(() -> startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType(type).putExtra(Intent.EXTRA_STREAM, u).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), null)));
        } catch (Exception e) { Log.w("drawslop", e); }
    }
    /** Puts a copy where other apps and the Files app find it: Download, Drawslop. The same name replaces the copy made before. */
    synchronized Uri publish(File f, String type) throws IOException {
        SharedPreferences had = getSharedPreferences("copies", 0); String was = had.getString(f.getName(), null); Uri u = was == null ? null : Uri.parse(was); OutputStream o = null;
        if (u != null) try { o = getContentResolver().openOutputStream(u, "wt"); } catch (Exception e) { u = null; } // thrown away since
        if (o == null) {
            ContentValues v = new ContentValues(); v.put(MediaStore.MediaColumns.DISPLAY_NAME, f.getName()); v.put(MediaStore.MediaColumns.MIME_TYPE, type); v.put(MediaStore.MediaColumns.RELATIVE_PATH, Environment.DIRECTORY_DOWNLOADS + "/Drawslop");
            u = getContentResolver().insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, v); o = getContentResolver().openOutputStream(u); had.edit().putString(f.getName(), u.toString()).apply();
        }
        try (OutputStream q = o; InputStream i = new FileInputStream(f)) { byte[] b = new byte[1 << 16]; for (int n; (n = i.read(b)) > 0; ) q.write(b, 0, n); }
        return u;
    }
    static String type(String path) { return path.endsWith(".png") ? "image/png" : path.endsWith(".jpg") ? "image/jpeg" : path.endsWith(".pdf") ? "application/pdf" : path.endsWith(".svg") ? "image/svg+xml" : "application/octet-stream"; }
    /** Files saved under a name of the user's choice are copied out as soon as they are complete. */
    final Set<String> chosen = Collections.synchronizedSet(new HashSet<>());
    FileObserver watch;
    void chose(File p) { chosen.add(p.getName()); watch(); reply(p.getPath()); }
    void watch() {
        if (watch != null) return;
        watch = new FileObserver(docs, FileObserver.CLOSE_WRITE | FileObserver.MOVED_TO) { @Override public void onEvent(int e, String n) { if (n != null && chosen.contains(n)) try { publish(new File(docs, n), type(n)); runOnUiThread(() -> Toast.makeText(Main.this, "Also in Download, Drawslop: " + n, Toast.LENGTH_LONG).show()); } catch (Exception x) { Log.w("drawslop", x); } } };
        watch.startWatching();
    }
    /** Drawings that have a copy in Download keep it up to date after a restart too. */
    void watchAgain() { for (String n : getSharedPreferences("copies", 0).getAll().keySet()) if (n.endsWith(".slop") && new File(docs, n).exists()) { chosen.add(n); watch(); } }
    static byte[] decode(String path, int most, int how, int[] size) throws IOException {
        Bitmap b = ImageDecoder.decodeBitmap(ImageDecoder.createSource(new File(path)), (d, info, s) -> {
            int w = info.getSize().getWidth(), h = info.getSize().getHeight(); float k = how == 3 ? (float) most / Math.min(w, h) : (float) most / Math.max(w, h); if (how == 0) k = Math.min(1, k);
            d.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE); d.setTargetColorSpace(ColorSpace.get(ColorSpace.Named.SRGB));
            if (how == 1) d.setTargetSize(most, most); else d.setTargetSize(Math.max(1, Math.round(w * k)), Math.max(1, Math.round(h * k)));
        });
        if (b.getConfig() != Bitmap.Config.ARGB_8888) b = b.copy(Bitmap.Config.ARGB_8888, false);
        size[0] = b.getWidth(); size[1] = b.getHeight(); byte[] o = new byte[size[0] * size[1] * 4]; b.copyPixelsToBuffer(ByteBuffer.wrap(o)); return o;
    }
    static boolean encode(String path, ByteBuffer px, int w, int h, float dpi, float quality) throws IOException {
        Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888); b.copyPixelsFromBuffer(px);
        try (OutputStream o = new Dots(new BufferedOutputStream(new FileOutputStream(path)), dpi, quality > 0)) { return b.compress(quality > 0 ? Bitmap.CompressFormat.JPEG : Bitmap.CompressFormat.PNG, quality > 0 ? Math.round(quality * 100) : 100, o); }
    }
    /** Four sets of letters in one picture; cells and baseline follow the Windows font, so the interface lays out the same. */
    static byte[] letters(int at, float dpi, float[] g) {
        Bitmap b = Bitmap.createBitmap(at, at, Bitmap.Config.ALPHA_8); Canvas c = new Canvas(b); Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG);
        float[] px = {13, 13, 21, 11}; int[] wt = {400, 600, 650, 500}; int x = 2, y = 2;
        for (int f = 0; f < 4; f++) {
            float z = px[f] * dpi; int h = (int) Math.ceil(z * 1.33f), base = Math.round(z * 1.079f); p.setTextSize(z); p.setTypeface(Typeface.create(Typeface.SANS_SERIF, wt[f], false));
            for (int i = 0; i < 95; i++) {
                String s = String.valueOf((char) (32 + i)); float adv = p.measureText(s); int w = (int) Math.ceil(adv) + 4; if (x + w + 2 > at) { x = 2; y += h + 3; }
                c.drawText(s, x + 2, y + base, p); float[] q = {(float) x / at, (float) y / at, (float) (x + w) / at, (float) (y + h) / at, w, h, adv}; System.arraycopy(q, 0, g, (f * 95 + i) * 7, 7); x += w + 2;
            }
            x = 2; y += h + 3;
        }
        byte[] o = new byte[b.getRowBytes() * at]; b.copyPixelsToBuffer(ByteBuffer.wrap(o)); return o;
    }
}
