package org.lwjgl.sdl;

import java.nio.ByteBuffer;
import java.nio.IntBuffer;
import org.lwjgl.BufferUtils;
import org.lwjgl.PointerBuffer;
import org.lwjgl.glfw.GLFW;
import org.lwjgl.system.APIUtil;
import org.lwjgl.system.MemoryUtil;
import org.lwjgl.system.SharedLibrary;

public final class SDLVideo {
    private static final int LARGEUR = 1280, HAUTEUR = 720;
    private static final int[] attributs = new int[32];
    private static SharedLibrary gl;
    private static org.lwjgl.system.FunctionProvider fournisseur;
    private static boolean plein;

    /* ----- OpenGL ----- */

    private static synchronized SharedLibrary gl() {
        if (gl == null)
            gl = APIUtil.apiCreateLibrary(System.getProperty("org.lwjgl.opengl.libname", "libGL.so.1"));
        return gl;
    }

    /* 26.4 : sans chemin, puis le jeu fait passer OpenGL par SDL_GL_GetProcAddress */
    public static boolean SDL_GL_LoadLibrary(ByteBuffer chemin) { return charger(); }

    /* 26.3 : le jeu garde l'OpenGL deja ouvert par LWJGL et veut les memes adresses des deux cotes */
    public static boolean SDL_GL_LoadLibrary(CharSequence chemin) {
        fournisseur = org.lwjgl.opengl.GL.getFunctionProvider();
        return charger();
    }

    private static boolean charger() {
        try {
            if (fournisseur == null) gl();
            return true;
        } catch (Throwable e) {
            SDLError.erreur = String.valueOf(e);
            return false;
        }
    }

    /* la bibliotheque reste ouverte : le jeu recharge souvent */
    public static void SDL_GL_UnloadLibrary() {}

    public static long SDL_GL_GetProcAddress(CharSequence nom) {
        return (fournisseur != null ? fournisseur : gl()).getFunctionAddress(nom);
    }

    public static long SDL_GL_GetProcAddress(ByteBuffer nom) {
        return (fournisseur != null ? fournisseur : gl()).getFunctionAddress(nom);
    }

    public static boolean SDL_GL_SetAttribute(int attribut, int valeur) {
        attributs[attribut] = valeur;
        return true;
    }

    public static boolean SDL_GL_GetAttribute(int attribut, IntBuffer valeur) {
        valeur.put(valeur.position(), attributs[attribut]);
        return true;
    }

    public static long SDL_GL_CreateContext(long fenetre) {
        GLFW.glfwMakeContextCurrent(vraie);
        return 1;
    }

    public static boolean SDL_GL_DestroyContext(long contexte) { return true; }

    public static boolean SDL_GL_MakeCurrent(long fenetre, long contexte) {
        GLFW.glfwMakeContextCurrent(contexte == 0 ? 0 : vraie);
        return true;
    }

    public static boolean SDL_GL_SetSwapInterval(int images) {
        GLFW.glfwSwapInterval(images);
        return true;
    }

    public static boolean SDL_GL_SwapWindow(long fenetre) {
        GLFW.glfwSwapBuffers(vraie);
        return true;
    }

    /* ----- fenetre ----- */

    /*
     * La console n'a qu'une fenetre. Le jeu en demande trois (une cachee pour le contexte, une d'essai, la sienne) :
     * elles recoivent chacune leur numero et partagent celle de GLFW ; les evenements vont a la derniere creee.
     */
    private static long vraie, numero;

    static long vraie() { return vraie; }

    public static long SDL_CreateWindow(CharSequence titre, int w, int h, long drapeaux) {
        if (vraie == 0) {
            /* version voulue ; profil, compatibilite ascendante */
            if (attributs[17] != 0) {
                GLFW.glfwWindowHint(0x22002, attributs[17]);
                GLFW.glfwWindowHint(0x22003, attributs[18]);
                if (attributs[20] == 1) GLFW.glfwWindowHint(0x22008, 0x32001);
                if ((attributs[19] & 2) != 0) GLFW.glfwWindowHint(0x22006, 1);
            }
            vraie = GLFW.glfwCreateWindow(LARGEUR, HAUTEUR, titre, 0, 0);
            if (vraie == 0) {
                SDLError.erreur = "glfwCreateWindow a echoue : " + SDLError.erreur;
                return 0;
            }
            GLFW.glfwMakeContextCurrent(vraie);
            Entrees.brancher(vraie);
        }
        Entrees.fenetre = ++numero;
        /* montree, a sa taille, au premier plan, souris dedans */
        Entrees.fenetre(514, 0, 0);
        Entrees.fenetre(519, LARGEUR, HAUTEUR);
        Entrees.fenetre(526, 0, 0);
        Entrees.fenetre(524, 0, 0);
        return numero;
    }

    public static void SDL_DestroyWindow(long fenetre) {}

    public static long SDL_GetWindowFlags(long fenetre) { return 0x602 | (plein ? 1 : 0); }

    public static boolean SDL_GetWindowSizeInPixels(long fenetre, IntBuffer w, IntBuffer h) {
        w.put(w.position(), LARGEUR);
        h.put(h.position(), HAUTEUR);
        return true;
    }

    public static boolean SDL_GetWindowPosition(long fenetre, IntBuffer x, IntBuffer y) {
        x.put(x.position(), 0);
        y.put(y.position(), 0);
        return true;
    }

    public static float SDL_GetWindowPixelDensity(long fenetre) { return 1; }

    public static boolean SDL_SetWindowFullscreen(long fenetre, boolean oui) {
        plein = oui;
        return true;
    }

    public static boolean SDL_SetWindowFullscreenMode(long fenetre, SDL_DisplayMode mode) { return true; }
    public static SDL_DisplayMode SDL_GetWindowFullscreenMode(long fenetre) { return plein ? SDL_DisplayMode.SEUL : null; }
    public static boolean SDL_SetWindowTitle(long fenetre, CharSequence titre) { return true; }
    public static boolean SDL_SetWindowIcon(long fenetre, SDL_Surface icone) { return true; }
    public static boolean SDL_SetWindowBordered(long fenetre, boolean oui) { return true; }
    public static boolean SDL_SetWindowMouseGrab(long fenetre, boolean oui) { return true; }
    public static boolean SDL_SetWindowPosition(long fenetre, int x, int y) { return true; }
    public static boolean SDL_SetWindowSize(long fenetre, int w, int h) { return true; }
    public static boolean SDL_SetWindowMinimumSize(long fenetre, int w, int h) { return true; }
    public static boolean SDL_SetWindowMaximumSize(long fenetre, int w, int h) { return true; }
    public static boolean SDL_ShowWindow(long fenetre) { return true; }
    public static boolean SDL_SyncWindow(long fenetre) { return true; }
    public static boolean SDL_RestoreWindow(long fenetre) { return true; }

    /* ----- ecran ----- */

    public static String SDL_GetCurrentVideoDriver() { return "ps4"; }
    public static int SDL_GetPrimaryDisplay() { return 1; }
    public static int SDL_GetDisplayForWindow(long fenetre) { return 1; }
    public static String SDL_GetDisplayName(int ecran) { return "TV"; }

    public static IntBuffer SDL_GetDisplays() {
        IntBuffer l = BufferUtils.createIntBuffer(1);
        l.put(0, 1);
        return l;
    }

    public static PointerBuffer SDL_GetFullscreenDisplayModes(int ecran) {
        PointerBuffer l = BufferUtils.createPointerBuffer(1);
        l.put(0, 1);
        return l;
    }

    public static SDL_DisplayMode SDL_GetCurrentDisplayMode(int ecran) { return SDL_DisplayMode.SEUL; }
    public static SDL_DisplayMode SDL_GetDesktopDisplayMode(int ecran) { return SDL_DisplayMode.SEUL; }

    public static boolean SDL_GetClosestFullscreenDisplayMode(int ecran, int w, int h, float hz, boolean dense,
            SDL_DisplayMode mode) {
        return true;
    }

    public static boolean SDL_GetDisplayBounds(int ecran, SDL_Rect r) {
        r.x = 0;
        r.y = 0;
        r.w = LARGEUR;
        r.h = HAUTEUR;
        return true;
    }
}
