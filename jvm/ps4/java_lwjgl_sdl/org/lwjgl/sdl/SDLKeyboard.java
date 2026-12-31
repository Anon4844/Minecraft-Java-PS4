package org.lwjgl.sdl;

import java.nio.ByteBuffer;

public final class SDLKeyboard {
    public static ByteBuffer SDL_GetKeyboardState() { return Entrees.clavier; }

    public static short SDL_GetModState() { return (short) Entrees.mods; }

    public static int SDL_GetKeyFromScancode(int position, short mods, boolean evenement) { return Entrees.touche(position); }

    public static String SDL_GetKeyName(int touche) { return Entrees.nom(touche); }

    public static boolean SDL_StartTextInput(long fenetre) {
        Entrees.saisie = true;
        return true;
    }

    public static boolean SDL_StopTextInput(long fenetre) {
        Entrees.saisie = false;
        return true;
    }

    public static boolean SDL_ClearComposition(long fenetre) { return true; }

    public static boolean SDL_SetTextInputArea(long fenetre, SDL_Rect.Buffer zone, int curseur) { return true; }
}
