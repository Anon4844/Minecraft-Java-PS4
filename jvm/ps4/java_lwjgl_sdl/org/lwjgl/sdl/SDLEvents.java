package org.lwjgl.sdl;

import org.lwjgl.glfw.GLFW;

public final class SDLEvents {
    private static boolean pompe;

    public static void SDL_PumpEvents() { GLFW.glfwPollEvents(); }

    /* un seul passage de GLFW par vidage de la file, sinon la boucle du jeu ne finit pas */
    public static boolean SDL_PollEvent(SDL_Event e) {
        if (Entrees.file.isEmpty() && !pompe) {
            SDL_PumpEvents();
            pompe = true;
        }
        SDL_Event suivant = Entrees.file.poll();
        if (suivant == null) {
            pompe = false;
            return false;
        }
        e.copier(suivant);
        return true;
    }

    public static void SDL_FlushEvents(int premier, int dernier) {
        Entrees.file.removeIf(e -> e.type >= premier && e.type <= dernier);
    }

    public static long SDL_GetWindowFromEvent(SDL_Event e) { return e.fenetre; }
}
