package org.lwjgl.sdl;

import java.nio.FloatBuffer;
import org.lwjgl.glfw.GLFW;

public final class SDLMouse {
    public static boolean SDL_SetWindowRelativeMouseMode(long fenetre, boolean oui) {
        if (oui != Entrees.relatif) {
            Entrees.relatif = oui;
            /* GLFW_CURSOR : DISABLED ou NORMAL */
            GLFW.glfwSetInputMode(SDLVideo.vraie(), 0x33001, oui ? 0x34003 : 0x34001);
            Entrees.oublier();
        }
        return true;
    }

    public static void SDL_WarpMouseInWindow(long fenetre, float x, float y) {
        GLFW.glfwSetCursorPos(SDLVideo.vraie(), x, y);
        Entrees.x = x;
        Entrees.y = y;
    }

    public static int SDL_GetMouseState(FloatBuffer x, FloatBuffer y) {
        if (x != null) x.put(x.position(), Entrees.x);
        if (y != null) y.put(y.position(), Entrees.y);
        return Entrees.boutons;
    }

    public static int SDL_GetGlobalMouseState(FloatBuffer x, FloatBuffer y) { return SDL_GetMouseState(x, y); }

    public static long SDL_CreateSystemCursor(int genre) { return 1; }
    public static long SDL_GetDefaultCursor() { return 1; }
    public static boolean SDL_SetCursor(long curseur) { return true; }
    public static boolean SDL_ShowCursor() { return true; }
    public static boolean SDL_HideCursor() { return true; }
}
