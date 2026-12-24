/* Lance l'initialisation sans affichage de Minecraft 1.8.9 (classe kb, soit
 * net.minecraft.init.Bootstrap) : elle crée tous les blocs, objets et recettes.
 * Affiche ensuite la taille des registres pour comparer deux JVM. */
package outils; // hors du paquet par défaut, réservé aux classes signées du jeu

import java.lang.reflect.*;

public class BootTest {
    static int size(Object registry) {
        int n = 0;
        for (Object o : (Iterable<?>) registry) n++;
        return n;
    }

    /* Premier champ statique de la classe qui est un registre (Iterable). */
    static Object registry(Class<?> c) throws Exception {
        for (Field f : c.getDeclaredFields()) {
            if (!Modifier.isStatic(f.getModifiers())) continue;
            f.setAccessible(true);
            Object v = f.get(null);
            if (v instanceof Iterable) return v;
        }
        throw new IllegalStateException("pas de registre dans " + c);
    }

    public static void main(String[] a) throws Exception {
        java.io.PrintStream out = System.out;
        long t = System.nanoTime();
        Method m = Class.forName("kb").getDeclaredMethod("c");
        m.setAccessible(true);
        m.invoke(null);
        long ms = (System.nanoTime() - t) / 1000000;
        out.println("blocs " + size(registry(Class.forName("afh"))));
        out.println("objets " + size(registry(Class.forName("zw"))));
        System.err.println("temps " + ms + " ms");
    }
}
