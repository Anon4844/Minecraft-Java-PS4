package org.lwjgl.sdl;

import java.nio.ByteBuffer;

/* La console n'a pas de presse-papiers : celui-ci reste dans le jeu. */
public final class SDLClipboard {
    private static volatile String texte = "";

    public static String SDL_GetClipboardText() { return texte; }

    public static boolean SDL_SetClipboardText(ByteBuffer b) {
        ByteBuffer c = b.duplicate();
        byte[] o = new byte[c.remaining()];
        c.get(o);
        int n = 0;
        while (n < o.length && o[n] != 0) n++;
        texte = new String(o, 0, n, java.nio.charset.StandardCharsets.UTF_8);
        return true;
    }

    public static boolean SDL_SetClipboardText(CharSequence t) {
        texte = t.toString();
        return true;
    }
}
