package org.lwjgl.sdl;

import org.lwjgl.system.MemoryStack;

public final class SDL_Rect {
    int x, y, w, h;

    public static SDL_Rect malloc(MemoryStack pile) { return new SDL_Rect(); }
    public static Buffer malloc(int nombre, MemoryStack pile) { return new Buffer(); }

    public int x() { return x; }
    public int y() { return y; }
    public int w() { return w; }
    public int h() { return h; }

    /* seule la zone de saisie passe par la : rien ne la relit */
    public static final class Buffer {
        public Buffer x(int v) { return this; }
        public Buffer y(int v) { return this; }
        public Buffer w(int v) { return this; }
        public Buffer h(int v) { return this; }
    }
}
