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
    /** What this version brings that was never put in the folder before, and then the sets that it has in another size than what was put there. One that was
        thrown away since does not come back. New versions of sets come last: when the tablet is full, the old one with all its pictures stays. */
    List<String> packed() {
        List<String> v = new ArrayList<>(), newer = new ArrayList<>(); Map<String, String> had = had();
        for (String d : new String[]{"Brushes", "Brushes/pics"}) try {
            for (String n : c.getAssets().list(d)) { String f = d + "/" + n, was = had.get(f); if (!n.contains(".")) continue; if (was == null) v.add(f); else if (n.endsWith(".slopbrush") && !was.startsWith(size(f) + " ")) newer.add(f); }
        } catch (IOException e) { Log.w("drawslop", e); }
        v.addAll(newer); return v;
    }
    long size(String f) throws IOException { try (InputStream i = c.getAssets().open(f)) { return i.available(); } } // for a packed file this is all of it
    /** What was put in the folder, each with its size as packed and the date it got here. Lists of the first versions have the names alone. */
    Map<String, String> had() {
        Map<String, String> v = new TreeMap<>();
        if (given.exists()) try (BufferedReader r = new BufferedReader(new FileReader(given))) { for (String s; (s = r.readLine()) != null; ) { int t = s.indexOf('\t'); if (!s.isEmpty()) v.put(t < 0 ? s : s.substring(0, t), t < 0 ? "" : s.substring(t + 1)); } } catch (IOException e) { Log.w("drawslop", e); }
        return v;
    }
    /** Whether a file is only the beginning of the packed one: the first versions wrote to the final name, and could be stopped halfway. */
    boolean half(String f, File to, long size) throws IOException {
        return to.length() < size && begins(f, to);
    }
    /** Whether the packed file begins with all that is in this one. */
    boolean begins(String f, File to) throws IOException {
        byte[] b = java.nio.file.Files.readAllBytes(to.toPath()), q = new byte[b.length];
        try (InputStream i = c.getAssets().open(f)) { new DataInputStream(i).readFully(q); } return Arrays.equals(b, q);
    }
    /** So much stays free for the drawings: a tablet filled up with brushes could not save one. */
    static final long ROOM = 64L << 20;
    /** All are written aside first and reach the disk before they get their names, and the list comes last. So a file with its name is whole and a file
        on the list is there, also when the app is closed or the battery ends at any moment. A set that was changed here is never replaced. */
    boolean unpack(List<String> todo, IntConsumer tell) {
        long t = System.nanoTime(); File aside = new File(c.getFilesDir(), "unpacking"); empty(aside); aside.mkdirs(); new File(docs, "Brushes/pics").mkdirs();
        Map<String, String> had = had(); Map<String, Long> done = new LinkedHashMap<>(); Set<String> own = new HashSet<>(); List<String> out = new ArrayList<>(); boolean ok = true; int n = 0, last = -1;
        try {
            for (String f : todo) {
                File to = new File(docs, f); String was = had.get(f); long size = size(f); boolean there = to.exists();
                if (was == null ? !there || half(f, to, size) : there && was.equals(to.length() + " " + to.lastModified())) {
                    if (docs.getUsableSpace() < size + ROOM) throw new IOException("the tablet is full");
                    try (InputStream i = c.getAssets().open(f)) { Main.copy(i, new File(aside, f.replace('/', '|'))); } out.add(f);
                }
                // Of the same size is not enough: one number changed in a brush keeps it.
                else if (there && f.endsWith(".slopbrush") && !(to.length() == size && begins(f, to))) own.add(f);
                done.put(f, size); int p = ++n * 100 / todo.size(); if (p != last) tell.accept(last = p);
            }
        } catch (IOException e) { Log.w("drawslop", e); ok = false; }
        Main.settle();
        for (String f : out) if (!new File(aside, f.replace('/', '|')).renameTo(new File(docs, f))) { Log.w("drawslop", "no place for " + f); done.remove(f); ok = false; }
        Main.settle(); empty(aside);
        // Date 0: not as it was packed, so somebody's own.
        done.forEach((f, size) -> { File to = new File(docs, f); had.put(f, size + " " + (to.length() == size && !own.contains(f) ? to.lastModified() : 0)); });
        StringBuilder all = new StringBuilder(); had.forEach((f, w) -> all.append(f).append(w.isEmpty() ? "" : "\t" + w).append('\n'));
        try { whole(given, ByteBuffer.wrap(all.toString().getBytes(StandardCharsets.UTF_8))); } catch (IOException e) { Log.w("drawslop", e); }
        Log.i("drawslop", "brushes: " + n + " of " + todo.size() + " files done, " + out.size() + " unpacked, in " + (System.nanoTime() - t) / 1000000 + " ms");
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
    /** Makes the copy what the file is now. One that is the same already keeps its date: the app sees from that whether somebody else wrote there.
        Any file can be picked, a film too: one that does not fit in memory is not a drawing and must not end the app. */
    boolean fresh(Uri u, File f) {
        try (InputStream i = c.getContentResolver().openInputStream(u)) { ByteBuffer b = all(i); boolean is = false; if (f.exists()) try (InputStream o = new FileInputStream(f)) { is = same(o, b.duplicate()); } if (!is) whole(f, b); return true; } catch (Exception | OutOfMemoryError e) { Log.w("drawslop", e); return false; }
    }
    String unread; // the file that could not be read before it is written
    /** 1 written, 0 failed, -1 not one of these. Without data the copy is only brought up to date. */
    int put(String path, ByteBuffer data) {
        String s = from.getString(path, null); if (s == null) return -1;
        Uri u = Uri.parse(s); File f = new File(path);
        if (data == null) { boolean ok = fresh(u, f); unread = ok ? null : path; return ok ? 1 : 0; }
        // Nobody knows then whether somebody else wrote there since. Once more: only what is still the same is written over; otherwise the next Save keeps both.
        if (path.equals(unread)) {
            try (InputStream i = c.getContentResolver().openInputStream(u); FileInputStream o = new FileInputStream(f); FileChannel q = o.getChannel()) { if (!same(i, q.map(FileChannel.MapMode.READ_ONLY, 0, q.size()))) return 0; } catch (Exception e) { Log.w("drawslop", e); return 0; } // piece by piece: a drawing too large for Java's memory can still be saved
            unread = null;
        }
        if (write(u, data)) try { whole(f, data.duplicate()); return 1; } catch (IOException e) { Log.w("drawslop", e); return 0; }
        // Half a file may be there now: what it was before goes back, from the disk and not through Java's memory.
        try (FileInputStream o = new FileInputStream(f); FileChannel q = o.getChannel()) { if (write(u, q.map(FileChannel.MapMode.READ_ONLY, 0, q.size()))) Log.w("drawslop", "the old version was put back"); } catch (IOException e) { Log.w("drawslop", e); }
        return 0;
    }
    /** Writes it there and reads it again: not every place says so when it did not take all of it. */
    boolean write(Uri u, ByteBuffer data) {
        for (String how : new String[]{"wt", "rwt"}) try {
            try (OutputStream o = c.getContentResolver().openOutputStream(u, how)) { WritableByteChannel w = Channels.newChannel(o); ByteBuffer d = data.duplicate(); while (d.hasRemaining()) w.write(d); }
            try (InputStream i = c.getContentResolver().openInputStream(u)) { if (same(i, data.duplicate())) return true; }
        } catch (Exception e) { Log.w("drawslop", e); }
        return false;
    }
    /** All that is in it. Android has readAllBytes for this only from 13 on. */
    static ByteBuffer all(InputStream i) throws IOException {
        byte[] b = new byte[Math.max(1 << 16, i.available() + 1)]; int n = 0; // mostly the whole size at once
        for (int k; (k = i.read(b, n, b.length - n)) >= 0; ) { n += k; if (n == b.length) b = Arrays.copyOf(b, n * 2); }
        return ByteBuffer.wrap(b, 0, n);
    }
    /** Piece by piece: a large drawing does not fit in Java's memory a second time. */
    static boolean same(InputStream i, ByteBuffer d) throws IOException {
        byte[] b = new byte[1 << 16];
        for (int n; (n = i.read(b)) > 0; ) { if (n > d.remaining()) return false; ByteBuffer q = d.duplicate(); q.limit(q.position() + n); if (!q.equals(ByteBuffer.wrap(b, 0, n))) return false; d.position(d.position() + n); }
        return !d.hasRemaining();
    }
    static void whole(File f, ByteBuffer data) throws IOException {
        File p = new File(f.getPath() + ".part");
        try (FileOutputStream o = new FileOutputStream(p)) { FileChannel w = o.getChannel(); while (data.hasRemaining()) w.write(data); o.getFD().sync(); } catch (IOException e) { p.delete(); throw e; }
        if (!p.renameTo(f)) { p.delete(); throw new IOException("could not name " + f); }
    }
}
