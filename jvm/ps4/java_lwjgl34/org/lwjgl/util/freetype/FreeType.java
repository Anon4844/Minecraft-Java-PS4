package org.lwjgl.util.freetype;

import java.lang.reflect.Proxy;
import org.lwjgl.system.SharedLibrary;

/* Minecraft 26.2 vérifie au démarrage que FreeType se charge ; les polices TrueType, elles, ne sont pas prises en charge.
 * Dès 1.20.5, un modpack qui apporte une telle police bloquait le chargement faute de cette classe : le code d'erreur de
 * FT_Init_FreeType fait écarter cette police seule, et le jeu continue avec la sienne. */
public final class FreeType {
    private static final SharedLibrary BIBLIOTHEQUE = (SharedLibrary)Proxy.newProxyInstance(FreeType.class.getClassLoader(), new Class<?>[] { SharedLibrary.class },
        (p, m, a) -> m.getReturnType() == long.class ? (Object)0L : m.getReturnType() == String.class ? "freetype" : m.getReturnType() == int.class ? (Object)0
            : m.getReturnType() == boolean.class ? (Object)(a != null && p == a[0]) : null);
    public static int FT_Init_FreeType(org.lwjgl.PointerBuffer bibliotheque) { return 1; }
    public static String FT_Error_String(int code) { return "police TrueType non prise en charge"; }
    public static SharedLibrary getLibrary() { return BIBLIOTHEQUE; }
}
