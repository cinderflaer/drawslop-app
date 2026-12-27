package app.drawslop;

import java.io.*;

/** Android writes pictures without their dots per inch. This puts them in on the way to the file: a pHYs part in a PNG, the JFIF numbers in a JPG. */
class Dots extends FilterOutputStream {
    final int dpi; final boolean jpg; final byte[] head; int n;
    Dots(OutputStream o, float dpi, boolean jpg) { super(o); this.dpi = Math.round(dpi); this.jpg = jpg; head = new byte[dpi > 0 ? jpg ? 18 : 33 : 0]; }
    @Override public void write(int b) throws IOException { write(new byte[]{(byte) b}, 0, 1); }
    @Override public void write(byte[] b, int at, int len) throws IOException {
        int k = Math.min(len, head.length - n);
        if (k > 0) { System.arraycopy(b, at, head, n, k); n += k; if (n == head.length) begin(); }
        if (len > k) out.write(b, at + k, len - k);
    }
    void begin() throws IOException {
        if (jpg) {
            if (head[3] == (byte) 0xE0 && head[6] == 'J' && head[7] == 'F' && head[8] == 'I' && head[9] == 'F') { head[13] = 1; head[14] = head[16] = (byte) (dpi >> 8); head[15] = head[17] = (byte) dpi; }
            out.write(head); return;
        }
        out.write(head);
        int m = Math.round(dpi / .0254f);
        ByteArrayOutputStream part = new ByteArrayOutputStream(); DataOutputStream d = new DataOutputStream(part); d.writeBytes("pHYs"); d.writeInt(m); d.writeInt(m); d.writeByte(1);
        java.util.zip.CRC32 c = new java.util.zip.CRC32(); c.update(part.toByteArray());
        DataOutputStream o = new DataOutputStream(out); o.writeInt(9); o.write(part.toByteArray()); o.writeInt((int) c.getValue()); o.flush();
    }
    @Override public void close() throws IOException { if (n < head.length) out.write(head, 0, n); super.close(); }
}
