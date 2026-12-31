package org.lwjgl.sdl;

public final class SDLTimer {
    private static final long DEBUT = System.nanoTime();

    public static long SDL_GetTicksNS() { return System.nanoTime() - DEBUT; }
}
