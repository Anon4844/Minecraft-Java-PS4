package org.lwjgl.sdl;

public final class SDL_LogOutputFunction implements SDL_LogOutputFunctionI, AutoCloseable {
    private final SDL_LogOutputFunctionI appel;

    private SDL_LogOutputFunction(SDL_LogOutputFunctionI appel) { this.appel = appel; }

    public static SDL_LogOutputFunction create(SDL_LogOutputFunctionI appel) { return new SDL_LogOutputFunction(appel); }

    @Override
    public void invoke(long donnees, int categorie, int priorite, long message) {
        appel.invoke(donnees, categorie, priorite, message);
    }

    public void free() {}

    @Override
    public void close() {}
}
