package org.lwjgl.sdl;

import org.lwjgl.glfw.GLFW;

public final class SDLInit {
    public static boolean SDL_SetAppMetadataProperty(CharSequence nom, CharSequence valeur) { return true; }

    public static boolean SDL_Init(int parties) {
        GLFW.glfwSetErrorCallback((code, texte) -> SDLError.erreur = "GLFW " + Integer.toHexString(code) + " : " + org.lwjgl.system.MemoryUtil.memUTF8(texte));
        if (GLFW.glfwInit()) return true;
        SDLError.erreur = "glfwInit a echoue";
        return false;
    }

    public static void SDL_Quit() { GLFW.glfwTerminate(); }
}
