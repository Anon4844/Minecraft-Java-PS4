package org.lwjgl.sdl;

public final class SDLError {
    static volatile String erreur = "";

    public static String SDL_GetError() { return erreur; }
}
