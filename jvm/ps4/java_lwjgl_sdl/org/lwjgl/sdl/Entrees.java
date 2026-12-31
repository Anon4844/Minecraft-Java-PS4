package org.lwjgl.sdl;

import java.nio.ByteBuffer;
import java.nio.DoubleBuffer;
import java.util.ArrayDeque;
import org.lwjgl.BufferUtils;
import org.lwjgl.glfw.GLFW;

/* Les rappels de GLFW deviennent des evenements SDL ; etat du clavier et de la souris. */
final class Entrees {
    static final ArrayDeque<SDL_Event> file = new ArrayDeque<>();
    static final ByteBuffer clavier = BufferUtils.createByteBuffer(512);
    static long fenetre;
    static int mods, boutons;
    static float x, y;
    static boolean saisie, relatif;
    private static boolean connu;

    private static SDL_Event nouveau(int type) {
        SDL_Event e = new SDL_Event();
        e.type = type;
        e.fenetre = fenetre;
        return e;
    }

    static void fenetre(int type, int data1, int data2) {
        SDL_Event e = nouveau(type);
        e.window.data1 = data1;
        e.window.data2 = data2;
        file.add(e);
    }

    /* la souris change de mode : la prochaine position ne donne pas de deplacement */
    static void oublier() { connu = false; }

    static void brancher(long f) {
        GLFW.glfwSetKeyCallback(f, (w, k, code, action, m) -> {
            mods = modsSdl(m);
            int s = position(k);
            if (s == 0) return;
            clavier.put(s, (byte) (action == 0 ? 0 : 1));
            SDL_Event e = nouveau(action == 0 ? 769 : 768);
            e.key.scancode = s;
            e.key.key = touche(s);
            e.key.mod = (short) mods;
            e.key.repeat = action == 2;
            file.add(e);
        });
        GLFW.glfwSetCharCallback(f, (w, c) -> {
            if (!saisie) return;
            SDL_Event e = nouveau(771);
            e.text.texte = new String(Character.toChars(c));
            file.add(e);
        });
        GLFW.glfwSetMouseButtonCallback(f, (w, b, action, m) -> {
            mods = modsSdl(m);
            int n = b == 0 ? 1 : b == 1 ? 3 : b == 2 ? 2 : b + 1;
            if (action == 0) boutons &= ~(1 << (n - 1));
            else boutons |= 1 << (n - 1);
            SDL_Event e = nouveau(action == 0 ? 1026 : 1025);
            e.button.button = (byte) n;
            file.add(e);
        });
        GLFW.glfwSetCursorPosCallback(f, (w, a, b) -> {
            SDL_Event e = nouveau(1024);
            e.motion.x = (float) a;
            e.motion.y = (float) b;
            if (connu) {
                e.motion.xrel = (float) a - x;
                e.motion.yrel = (float) b - y;
            }
            connu = true;
            x = (float) a;
            y = (float) b;
            file.add(e);
        });
        GLFW.glfwSetScrollCallback(f, (w, a, b) -> {
            SDL_Event e = nouveau(1027);
            e.wheel.x = (float) a;
            e.wheel.y = (float) b;
            file.add(e);
        });
    }

    private static int modsSdl(int m) {
        int s = 0;
        if ((m & 1) != 0) s |= 0x0001;
        if ((m & 2) != 0) s |= 0x0040;
        if ((m & 4) != 0) s |= 0x0100;
        if ((m & 8) != 0) s |= 0x0400;
        if ((m & 16) != 0) s |= 0x2000;
        if ((m & 32) != 0) s |= 0x1000;
        return s;
    }

    /* touche GLFW -> position SDL (usage clavier USB) ; 0 si inconnue */
    private static final int[] GLFW_SDL = new int[349];
    private static final String[] NOMS = new String[232];

    private static void associer(int glfw, int sdl, String nom) {
        GLFW_SDL[glfw] = sdl;
        NOMS[sdl] = nom;
    }

    static {
        for (int i = 0; i < 26; i++) associer('A' + i, 4 + i, String.valueOf((char) ('A' + i)));
        for (int i = 1; i <= 9; i++) associer('0' + i, 29 + i, String.valueOf(i));
        associer('0', 39, "0");
        Object[] t = { 257, 40, "Return", 256, 41, "Escape", 259, 42, "Backspace", 258, 43, "Tab", 32, 44, "Space",
                45, 45, "-", 61, 46, "=", 91, 47, "[", 93, 48, "]", 92, 49, "\\", 59, 51, ";", 39, 52, "'", 96, 53, "`",
                44, 54, ",", 46, 55, ".", 47, 56, "/", 280, 57, "CapsLock", 283, 70, "PrintScreen", 281, 71, "ScrollLock",
                284, 72, "Pause", 260, 73, "Insert", 268, 74, "Home", 266, 75, "PageUp", 261, 76, "Delete", 269, 77, "End",
                267, 78, "PageDown", 262, 79, "Right", 263, 80, "Left", 264, 81, "Down", 265, 82, "Up",
                282, 83, "Numlock", 331, 84, "Keypad /", 332, 85, "Keypad *", 333, 86, "Keypad -", 334, 87, "Keypad +",
                335, 88, "Keypad Enter", 320, 98, "Keypad 0", 330, 99, "Keypad .", 336, 103, "Keypad =",
                341, 224, "Left Ctrl", 340, 225, "Left Shift", 342, 226, "Left Alt", 343, 227, "Left GUI",
                345, 228, "Right Ctrl", 344, 229, "Right Shift", 346, 230, "Right Alt", 347, 231, "Right GUI" };
        for (int i = 0; i < t.length; i += 3) associer((Integer) t[i], (Integer) t[i + 1], (String) t[i + 2]);
        for (int i = 1; i <= 9; i++) associer(320 + i, 88 + i, "Keypad " + i);
        for (int i = 0; i < 12; i++) associer(290 + i, 58 + i, "F" + (i + 1));
    }

    static int position(int glfw) { return glfw >= 0 && glfw < GLFW_SDL.length ? GLFW_SDL[glfw] : 0; }

    /* position -> code de touche SDL (disposition americaine) */
    static int touche(int s) {
        if (s >= 4 && s <= 29) return 'a' + s - 4;
        if (s >= 30 && s <= 38) return '1' + s - 30;
        switch (s) {
            case 39: return '0';
            case 40: return 13;
            case 41: return 27;
            case 42: return 8;
            case 43: return 9;
            case 44: return 32;
            case 45: return '-';
            case 46: return '=';
            case 47: return '[';
            case 48: return ']';
            case 49: return '\\';
            case 51: return ';';
            case 52: return '\'';
            case 53: return '`';
            case 54: return ',';
            case 55: return '.';
            case 56: return '/';
            case 76: return 127;
            default: return s == 0 ? 0 : s | 1 << 30;
        }
    }

    static String nom(int code) {
        for (int s = 1; s < NOMS.length; s++)
            if (NOMS[s] != null && touche(s) == code) return NOMS[s];
        return "";
    }
}
