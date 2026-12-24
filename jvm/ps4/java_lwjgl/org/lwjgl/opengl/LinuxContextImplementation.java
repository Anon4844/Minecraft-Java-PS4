package org.lwjgl.opengl;

import java.nio.ByteBuffer;
import java.nio.IntBuffer;

/** Contexte unique, porté par la couche graphique de la PS4. */
final class LinuxContextImplementation implements ContextImplementation {
    private static native int nSwap(int joueur);
    public ByteBuffer create(PeerInfo peer, IntBuffer attribs, ByteBuffer shared) { return ByteBuffer.allocateDirect(8); }
    public void swapBuffers() throws org.lwjgl.LWJGLException {
        Partage.image();
        int rc = nSwap(Partage.joueur);
        if (rc != 0) throw new org.lwjgl.LWJGLException("affichage : erreur " + Integer.toHexString(rc));
    }
    public void releaseDrawable(ByteBuffer context) {}
    public void releaseCurrentContext() {}
    public void update(ByteBuffer context) {}
    public void makeCurrent(PeerInfo peer, ByteBuffer context) {}
    public boolean isCurrent(ByteBuffer context) { return true; }
    public void setSwapInterval(int value) {}
    public void destroy(PeerInfo peer, ByteBuffer context) {}
}
