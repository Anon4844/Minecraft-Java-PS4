package org.lwjgl.sdl;

@FunctionalInterface
public interface SDL_LogOutputFunctionI {
    void invoke(long donnees, int categorie, int priorite, long message);
}
