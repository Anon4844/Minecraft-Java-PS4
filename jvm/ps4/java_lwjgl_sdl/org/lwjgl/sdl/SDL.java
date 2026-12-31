package org.lwjgl.sdl;

import org.lwjgl.system.SharedLibrary;

/*
 * SDL3 tel que Minecraft 26.3 et suivants l'appellent, tenu par notre GLFW
 * (ps4/lwjgl3) : une fenetre, un ecran, clavier, souris et manette traduite.
 * Les valeurs numeriques sont celles de SDL3.
 */
public final class SDL {
    private static final SharedLibrary BIBLIOTHEQUE = org.lwjgl.util.shaderc.Glsl.bibliotheque("sdl-ps4");

    public static SharedLibrary getLibrary() { return BIBLIOTHEQUE; }
}
