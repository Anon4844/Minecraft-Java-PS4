package org.lwjgl.sdl;

import java.nio.ByteBuffer;

/* Les surfaces ne servent qu'a l'icone de fenetre, que la console n'a pas. */
public final class SDLSurface {
    public static SDL_Surface SDL_CreateSurfaceFrom(int w, int h, int format, ByteBuffer points, int pas) {
        return new SDL_Surface(w, h);
    }

    public static boolean SDL_AddSurfaceAlternateImage(SDL_Surface surface, SDL_Surface image) { return true; }

    public static void SDL_DestroySurface(SDL_Surface surface) {}
}
