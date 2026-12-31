package org.lwjgl.sdl;

public final class SDLMisc {
    public static boolean SDL_OpenURL(CharSequence adresse) {
        SDLError.erreur = "pas de navigateur sur la console";
        return false;
    }
}
