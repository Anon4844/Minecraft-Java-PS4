import java.nio.*;
import ps4.Gfx;

/* Scène de contrôle : fond bleu nuit, triangle dégradé à gauche, cube texturé qui
 * tourne à droite (profondeur, perspective), carré à moitié transparent en bas. */
public class Image {
    static ByteBuffer v = ByteBuffer.allocateDirect(24 * 64).order(ByteOrder.nativeOrder());
    static int n;
    static void s(float x, float y, float z, int rgba, float u, float w) {
        v.putFloat(x).putFloat(y).putFloat(z).put((byte) (rgba >> 24)).put((byte) (rgba >> 16)).put((byte) (rgba >> 8)).put((byte) rgba).putFloat(u).putFloat(w); n++;
    }
    static void d(int prim, float[] m, int tex, int flags) {
        int rc = Gfx.draw(prim, v, n, m, tex, flags, -1); if (rc != 0) throw new RuntimeException("draw " + rc);
        v.clear(); n = 0;
    }
    static float[] mul(float[] a, float[] b) {
        float[] r = new float[16];
        for (int c = 0; c < 4; c++) for (int l = 0; l < 4; l++) for (int k = 0; k < 4; k++) r[c * 4 + l] += a[k * 4 + l] * b[c * 4 + k];
        return r;
    }
    public static void main(String[] a) throws Exception {
        int rc = Gfx.init(1280, 720);
        System.out.println("init " + rc); if (rc != 0) return;
        ByteBuffer t = ByteBuffer.allocateDirect(16 * 16 * 4);
        for (int i = 0; i < 256; i++) { boolean b = ((i ^ (i >> 4)) & 1) == 0; t.put((byte) (b ? 90 : 60)).put((byte) (b ? 180 : 130)).put((byte) 50).put((byte) 255); }
        t.clear(); int tex = Gfx.texture(16, 16, t);
        float[] id = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        int frames = Integer.parseInt(a[0]); long t0 = System.nanoTime();
        for (int f = 0; f < frames; f++) {
            Gfx.begin(0x102040);
            s(-.9f, -.5f, 0, 0xff0000ff, 0, 0); s(-.1f, -.5f, 0, 0x00ff00ff, 0, 0); s(-.5f, .7f, 0, 0x0000ffff, 0, 0);
            d(Gfx.TRIANGLES, id, 0, 0);
            double g = .6 + f * .02; float c = (float) Math.cos(g), q = (float) Math.sin(g), ct = .9f, st = .4359f;
            float zn = .1f, zf = 100, p = 1.5f;
            float[] proj = {p * 720 / 1280,0,0,0, 0,p,0,0, 0,0,(zf + zn) / (zn - zf),-1, 0,0,2 * zf * zn / (zn - zf),0};
            float[] m = mul(proj, mul(new float[] {1,0,0,0, 0,ct,st,0, 0,-st,ct,0, 1.5f,0,-5,1}, new float[] {c,0,-q,0, 0,1,0,0, q,0,c,0, 0,0,0,1}));
            for (int k = 0; k < 6; k++) {
                int l = k < 4 ? new int[] {255, 200, 170, 220}[k] : k == 4 ? 240 : 120, col = l << 24 | l << 16 | l << 8 | 255;
                float[][] h = {{-1,-1},{1,-1},{1,1},{-1,1}};
                for (float[] e : h) { float x = e[0], y = e[1], z = 1;
                    if (k == 1) { z = -x; x = 1; } else if (k == 2) { x = -x; z = -1; } else if (k == 3) { z = x; x = -1; }
                    else if (k == 4) { z = -y; y = 1; } else if (k == 5) { z = y; y = -1; }
                    s(x, y, z, col, (e[0] + 1) / 2, (1 - e[1]) / 2); }
            }
            d(Gfx.QUADS, m, tex, Gfx.DEPTH_TEST | Gfx.DEPTH_WRITE);
            s(-.7f, -.9f, 0, 0xffffff80, 0, 0); s(.7f, -.9f, 0, 0xffffff80, 0, 0); s(.7f, -.3f, 0, 0xffffff80, 0, 0); s(-.7f, -.3f, 0, 0xffffff80, 0, 0);
            d(Gfx.QUADS, id, 0, Gfx.BLEND);
            if ((rc = Gfx.end()) != 0) { System.out.println("end " + rc); return; }
        }
        System.out.println("images " + frames);
        System.err.println("par seconde " + frames * 1000000000L / (System.nanoTime() - t0));
    }
}
