package org.lwjgl.sdl;

public final class SDL_KeyboardEvent {
    int type, scancode, key;
    short mod;
    boolean repeat;

    public int type() { return type; }
    public int scancode() { return scancode; }
    public int key() { return key; }
    public short mod() { return mod; }
    public boolean repeat() { return repeat; }
}
