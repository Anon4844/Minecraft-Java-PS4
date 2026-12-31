package org.lwjgl.sdl;

import org.lwjgl.system.MemoryStack;

/* Le seul mode : 1280x720 a 60 Hz, en XRGB8888. */
public final class SDL_DisplayMode {
    static final SDL_DisplayMode SEUL = new SDL_DisplayMode();

    public static SDL_DisplayMode malloc(MemoryStack pile) { return new SDL_DisplayMode(); }
    public static SDL_DisplayMode create(long adresse) { return SEUL; }

    public int format() { return 370546692; }
    public int w() { return 1280; }
    public int h() { return 720; }
    public float refresh_rate() { return 60; }
}
