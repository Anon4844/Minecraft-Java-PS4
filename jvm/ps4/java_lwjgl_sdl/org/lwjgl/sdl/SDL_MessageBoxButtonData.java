package org.lwjgl.sdl;

import java.nio.ByteBuffer;
import org.lwjgl.system.MemoryStack;
import org.lwjgl.system.Struct;

public final class SDL_MessageBoxButtonData extends Struct {
    int numero;
    String texte = "";

    private SDL_MessageBoxButtonData() { super(1, null); }

    @Override
    public int sizeof() { return 16; }

    public static Buffer calloc(int nombre, MemoryStack pile) { return new Buffer(nombre); }

    public SDL_MessageBoxButtonData buttonID(int n) {
        numero = n;
        return this;
    }

    public SDL_MessageBoxButtonData text(ByteBuffer b) {
        texte = SDL_MessageBoxData.chaine(b);
        return this;
    }

    public static final class Buffer {
        final SDL_MessageBoxButtonData[] boutons;

        Buffer(int nombre) {
            boutons = new SDL_MessageBoxButtonData[nombre];
            for (int i = 0; i < nombre; i++) boutons[i] = new SDL_MessageBoxButtonData();
        }

        public Struct get(int i) { return boutons[i]; }
    }
}
