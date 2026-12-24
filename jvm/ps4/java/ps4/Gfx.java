package ps4;

import java.nio.ByteBuffer;

/** Dessin sur le GPU de la PS4. Sommet de 24 octets : x y z (float), rgba (octets), u v (float). */
public final class Gfx {
    public static final int LINES = 2, TRIANGLES = 4, TRIANGLE_FAN = 5, TRIANGLE_STRIP = 6, QUADS = 0x13;
    public static final int BLEND = 1, DEPTH_TEST = 2, DEPTH_WRITE = 4, LINEAR = 8;
    public static native int init(int width, int height);
    public static native void begin(int rgb);
    public static native int draw(int prim, ByteBuffer vertices, int count, float[] mvp, int tex, int flags, float alphaRef);
    public static native int texture(int width, int height, ByteBuffer rgba);
    public static native int end();
    /** Images montrées depuis le début. */
    public static native int images();
    static { System.loadLibrary("gfx"); }
    private Gfx() {}
}
