package org.lwjgl.opengl;

import java.nio.*;
import org.lwjgl.LWJGLException;

/** Remplace la fenêtre X11 de LWJGL : plein écran fixe. Clavier et souris : voir Manette. */
final class LinuxDisplay implements DisplayImplementation {
    static final int PLEIN = Integer.getInteger("ps4.width", 1280), W = PLEIN / (Partage.joueur == 1 ? 2 : 1), H = Integer.getInteger("ps4.height", 720);
    private static final DisplayMode MODE = new DisplayMode(W, H, 32, 60);
    private Manette manette;
    /** Largeur du moment : le joueur 1 cède la moitié de l'écran quand le second arrive. */
    private static int largeur = W;
    private static boolean change;
    static void largeur(int w) { if (w != largeur) { largeur = w; change = true; } }
    private static native int nStart(int joueur, int width, int height);

    public DisplayMode init() { return MODE; }
    public DisplayMode[] getAvailableDisplayModes() { return new DisplayMode[] {MODE}; }
    public void createWindow(DrawableLWJGL d, DisplayMode m, java.awt.Canvas p, int x, int y) throws LWJGLException {
        Shaders.verifier();
        int rc = nStart(Partage.joueur, W, H);
        if (rc != 0) throw new LWJGLException("affichage indisponible : " + Integer.toHexString(rc));
    }
    public PeerInfo createPeerInfo(PixelFormat f, ContextAttribs a) {
        return new PeerInfo(ByteBuffer.allocateDirect(8)) {
            protected void doLockAndInitHandle() {}
            protected void doUnlock() {}
        };
    }
    public void destroyWindow() {}
    public void switchDisplayMode(DisplayMode m) {}
    public void resetDisplayMode() {}
    public int getGammaRampLength() { return 0; }
    public void setGammaRamp(FloatBuffer r) {}
    public String getAdapter() { return "PS4"; }
    public String getVersion() { return "1"; }
    public void setTitle(String t) {}
    public boolean isCloseRequested() { return false; }
    public boolean isVisible() { return true; }
    public boolean isActive() { return true; }
    public boolean isDirty() { return false; }
    public void update() { if (manette != null) { manette.largeur(largeur); manette.lire(); } }
    public void reshape(int x, int y, int w, int h) {}
    public int getPbufferCapabilities() { return 0; }
    public boolean isBufferLost(PeerInfo h) { return false; }
    public PeerInfo createPbuffer(int w, int h, PixelFormat f, ContextAttribs a, IntBuffer x, IntBuffer y) throws LWJGLException { throw new LWJGLException("pbuffer absent"); }
    public void setPbufferAttrib(PeerInfo h, int a, int v) {}
    public void bindTexImageToPbuffer(PeerInfo h, int b) {}
    public void releaseTexImageFromPbuffer(PeerInfo h, int b) {}
    public int setIcon(ByteBuffer[] i) { return 0; }
    public void setResizable(boolean r) {}
    public boolean wasResized() { boolean c = change; change = false; return c; }
    public int getWidth() { return largeur; }
    public int getHeight() { return H; }
    public int getX() { return 0; }
    public int getY() { return 0; }
    public float getPixelScaleFactor() { return 1; }

    public boolean hasWheel() { return true; }
    public int getButtonCount() { return 3; }
    public void createMouse() { if (manette == null) manette = new Manette(W, H); }
    public void destroyMouse() {}
    public void pollMouse(IntBuffer c, ByteBuffer b) { manette.etatSouris(c, b); }
    public void readMouse(ByteBuffer b) { manette.lireSouris(b); }
    public void grabMouse(boolean g) { manette.capture(g); }
    public int getNativeCursorCapabilities() { return 0; }
    public void setCursorPosition(int x, int y) { manette.place(x, y); }
    public void setNativeCursor(Object h) {}
    public int getMinCursorSize() { return 0; }
    public int getMaxCursorSize() { return 0; }
    public void createKeyboard() { createMouse(); }
    public void destroyKeyboard() {}
    public void pollKeyboard(ByteBuffer b) { manette.etatClavier(b); }
    public void readKeyboard(ByteBuffer b) { manette.lireClavier(b); }
    public Object createCursor(int w, int h, int x, int y, int n, IntBuffer i, IntBuffer d) { return null; }
    public void destroyCursor(Object h) {}
    public boolean isInsideWindow() { return true; }
}
