package app.drawslop;

import android.content.*;
import android.net.Uri;
import android.provider.OpenableColumns;
import android.util.Log;
import java.io.*;
import java.nio.ByteBuffer;
import java.nio.channels.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.*;
import java.util.function.IntConsumer;

/** Files that come from elsewhere: brushes packed into the app, and drawings picked in another place. */
class Files {
    final Context c; final File docs, given; final SharedPreferences from;
    Files(Context c, File docs) { this.c = c; this.docs = docs; given = new File(c.getFilesDir(), "brushes-given.txt"); from = c.getSharedPreferences("picked", 0); empty(new File(c.getCacheDir(), "opened")); }
    static void empty(File d) { File[] v = d.listFiles(); if (v != null) for (File f : v) { empty(f); f.delete(); } }

    // ---- brushes in the app
    /** What this version brings that was never put in the folder before. One that was thrown away since does not come back. */
    List<String> packed() {
        List<String> v = new ArrayList<>(); Set<String> had = had();
        for (String d : new String[]{"Brushes", "Brushes/pics"}) try { for (String f : c.getAssets().list(d)) if (f.contains(".") && !had.contains(d + "/" + f)) v.add(d + "/" + f); } catch (IOException e) { Log.w("drawslop", e); }
        return v;
    }
    Set<String> had() {
        Set<String> v = new HashSet<>();
        if (given.exists()) try (BufferedReader r = new BufferedReader(new FileReader(given))) { for (String s; (s = r.readLine()) != null; ) v.add(s); } catch (IOException e) { Log.w("drawslop", e); }
        return v;
    }
    /** All are written aside first and reach the disk before they get their names, and the list comes last. So a file with its name is whole and a file
        on the list is there, also when the app is closed or the battery ends at any moment. */
    boolean unpack(List<String> todo, IntConsumer tell) {
        long t = System.nanoTime(); File aside = new File(c.getFilesDir(), "unpacking"); empty(aside); aside.mkdirs(); new File(docs, "Brushes/pics").mkdirs();
        Set<String> had = had(); List<String> out = new ArrayList<>(); boolean ok = true; int n = 0, last = -1;
        try {
            for (String f : todo) {
                if (!new File(docs, f).exists()) { try (InputStream i = c.getAssets().open(f)) { Main.copy(i, new File(aside, f.replace('/', '|'))); } out.add(f); }
                had.add(f); int p = ++n * 100 / todo.size(); if (p != last) tell.accept(last = p);
            }
        } catch (IOException e) { Log.w("drawslop", e); had.remove(todo.get(n)); ok = false; }
        Main.settle();
        for (String f : out) if (!new File(aside, f.replace('/', '|')).renameTo(new File(docs, f))) { Log.w("drawslop", "no place for " + f); had.remove(f); ok = false; }
        Main.settle(); empty(aside);
        try { whole(given, ByteBuffer.wrap((String.join("\n", had) + "\n").getBytes(StandardCharsets.UTF_8))); } catch (IOException e) { Log.w("drawslop", e); }
        Log.i("drawslop", "brushes: " + n + " of " + todo.size() + " files unpacked in " + (System.nanoTime() - t) / 1000000 + " ms");
        return ok;
    }

    // ---- drawings and other files from elsewhere
    String name(Uri u) {
        String n = null;
        try (android.database.Cursor q = c.getContentResolver().query(u, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) { if (q != null && q.moveToFirst()) n = q.getString(0); } catch (Exception e) { Log.w("drawslop", e); }
        if (n == null) n = u.getLastPathSegment();
        n = n == null ? "picked" : n.replace('/', '-'); while (n.startsWith(".")) n = n.substring(1);
        return n.isEmpty() ? "picked" : n;
    }
    /** A copy to read once. It lies outside the app's own folder: from that the app knows it has no place to be saved back to. */
    String fetch(Uri u) {
        File d = new File(c.getCacheDir(), "opened/" + System.nanoTime()), f = new File(d, name(u)); d.mkdirs();
        try (InputStream i = c.getContentResolver().openInputStream(u)) { Main.copy(i, f); return f.getPath(); } catch (Exception e) { Log.w("drawslop", e); return null; }
    }
    /** A drawing picked to work on. The app reads and dates the copy here, which always has the same path for the same file; put() writes both. */
    String reach(Uri u) {
        try { c.getContentResolver().takePersistableUriPermission(u, Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION); } catch (Exception e) { Log.w("drawslop", "may not write there later: " + e.getMessage()); }
        try {
            // A folder name this long is not shown to anybody, see place_of in past.blood.
            StringBuilder h = new StringBuilder(); for (byte b : MessageDigest.getInstance("SHA-256").digest(u.toString().getBytes(StandardCharsets.UTF_8))) h.append(String.format("%02x", b));
            File f = new File(c.getFilesDir(), "Elsewhere/" + h + "/" + name(u)); f.getParentFile().mkdirs();
            if (!fresh(u, f)) return null;
            from.edit().putString(f.getPath(), u.toString()).commit(); return f.getPath();
        } catch (Exception e) { Log.w("drawslop", e); return null; }
    }
    /** Makes the copy what the file is now. One that is the same already keeps its date: the app sees from that whether somebody else wrote there. */
    boolean fresh(Uri u, File f) {
        try (InputStream i = c.getContentResolver().openInputStream(u)) { byte[] b = i.readAllBytes(); if (!f.exists() || !Arrays.equals(b, java.nio.file.Files.readAllBytes(f.toPath()))) whole(f, ByteBuffer.wrap(b)); return true; } catch (Exception e) { Log.w("drawslop", e); return false; }
    }
    /** 1 written, 0 failed, -1 not one of these. Without data the copy is only brought up to date. */
    int put(String path, ByteBuffer data) {
        String s = from.getString(path, null); if (s == null) return -1;
        Uri u = Uri.parse(s); File f = new File(path);
        if (data == null) return fresh(u, f) ? 1 : 0;
        if (write(u, data)) try { whole(f, data.duplicate()); return 1; } catch (IOException e) { Log.w("drawslop", e); return 0; }
        // Half a file may be there now: what it was before goes back.
        try { if (write(u, ByteBuffer.wrap(java.nio.file.Files.readAllBytes(f.toPath())))) Log.w("drawslop", "the old version was put back"); } catch (IOException e) { Log.w("drawslop", e); }
        return 0;
    }
    /** Writes it there and reads it again: not every place says so when it did not take all of it. */
    boolean write(Uri u, ByteBuffer data) {
        for (String how : new String[]{"wt", "rwt"}) try {
            try (OutputStream o = c.getContentResolver().openOutputStream(u, how)) { WritableByteChannel w = Channels.newChannel(o); ByteBuffer d = data.duplicate(); while (d.hasRemaining()) w.write(d); }
            try (InputStream i = c.getContentResolver().openInputStream(u)) { if (ByteBuffer.wrap(i.readAllBytes()).equals(data.duplicate())) return true; }
        } catch (Exception e) { Log.w("drawslop", e); }
        return false;
    }
    static void whole(File f, ByteBuffer data) throws IOException {
        File p = new File(f.getPath() + ".part");
        try (FileOutputStream o = new FileOutputStream(p)) { FileChannel w = o.getChannel(); while (data.hasRemaining()) w.write(data); o.getFD().sync(); } catch (IOException e) { p.delete(); throw e; }
        if (!p.renameTo(f)) { p.delete(); throw new IOException("could not name " + f); }
    }
}
