package org.lwjgl.sdl;

import java.nio.ByteBuffer;
import org.lwjgl.system.MemoryStack;

public final class SDL_MessageBoxData {
    String titre = "", message = "";
    SDL_MessageBoxButtonData.Buffer boutons;

    static String chaine(ByteBuffer b) {
        ByteBuffer c = b.duplicate();
        byte[] o = new byte[c.remaining()];
        c.get(o);
        int n = 0;
        while (n < o.length && o[n] != 0) n++;
        return new String(o, 0, n, java.nio.charset.StandardCharsets.UTF_8);
    }

    public static SDL_MessageBoxData calloc(MemoryStack pile) { return new SDL_MessageBoxData(); }

    public SDL_MessageBoxData flags(int f) { return this; }

    public SDL_MessageBoxData title(ByteBuffer b) {
        titre = chaine(b);
        return this;
    }

    public SDL_MessageBoxData message(ByteBuffer b) {
        message = chaine(b);
        return this;
    }

    public SDL_MessageBoxData buttons(SDL_MessageBoxButtonData.Buffer b) {
        boutons = b;
        return this;
    }
}
