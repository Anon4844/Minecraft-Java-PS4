package org.lwjgl.sdl;

import java.nio.IntBuffer;

/* Pas de boite de dialogue : le message va au journal, et c'est le premier bouton. */
public final class SDLMessageBox {
    public static boolean SDL_ShowMessageBox(SDL_MessageBoxData d, IntBuffer choix) {
        System.out.println("[boite] " + d.titre + " : " + d.message);
        if (choix != null)
            choix.put(choix.position(), d.boutons == null ? 0 : d.boutons.boutons[0].numero);
        return true;
    }

    public static boolean SDL_ShowSimpleMessageBox(int drapeaux, CharSequence titre, CharSequence message, long fenetre) {
        System.out.println("[boite] " + titre + " : " + message);
        return true;
    }
}
