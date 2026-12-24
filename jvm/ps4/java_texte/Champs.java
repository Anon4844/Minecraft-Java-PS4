package org.lwjgl.PAQUET;

import java.lang.reflect.*;
import java.util.*;

/**
 * Où le jeu attend-il du texte ? Aucun nom de classe : Minecraft les change à chaque version, et Forge ou Fabric encore.
 * On reconnaît les objets à la forme de leurs champs. Commun à LWJGL 2 et 3 (le paquet est écrit à la construction).
 */
final class Champs {
    static final int CASE = 1, FEUILLE = 2;       // un champ de saisie ; un panneau ou un livre, où l'on écrit à même l'écran
    private static Object mc;
    private static Field ecran;
    private static Object vu;                      // dernier écran examiné
    private static int essais;
    private static final Map<Class<?>, Integer> genres = new HashMap<Class<?>, Integer>();
    private static final Map<Class<?>, Method> survols = new HashMap<Class<?>, Method>();
    /** Écran changé depuis la dernière fois : vrai si c'en est un où l'on écrit d'emblée. */
    static boolean feuille() {
        try {
            Object e = ecran();
            if (e == vu) return false;
            vu = e;
            return e != null && estFeuille(e);
        } catch (Throwable t) { return false; }
    }
    /** Le champ de saisie sous le pointeur (pixels, depuis le haut) : son texte ; null : aucun. */
    static String sous(double x, double y, int w, int h) {
        try {
            Object e = ecran();
            if (e == null) return null;
            int[] t = taille(e.getClass(), e);
            if (t == null || t[0] <= 0 || t[1] <= 0) return null;
            Object c = chercher(e, x * t[0] / w, y * t[1] / h, 0, new IdentityHashMap<Object, Object>());
            return c == null ? null : texte(c);
        } catch (Throwable t) { return null; }
    }
    static Object ecran() throws Exception {
        if (mc == null) {
            if (essais > 2000 || ++essais % 20 != 1) return null;
            trouver();
            if (mc == null) return null;
        }
        return ecran.get(mc);
    }

    /* ---- le jeu : une classe de la pile d'appels qui garde son unique exemplaire, et un écran ---- */
    private static final class Pile extends SecurityManager { Class<?>[] classes() { return getClassContext(); } }
    private static void trouver() throws Exception {
        for (Class<?> c : new Pile().classes()) {
            if (duSysteme(c)) continue;
            Field soi = null;
            for (Field f : c.getDeclaredFields()) if (Modifier.isStatic(f.getModifiers()) && f.getType() == c) soi = f;
            if (soi == null) continue;
            Field e = champEcran(c);
            if (e == null) continue;
            soi.setAccessible(true); e.setAccessible(true);
            mc = soi.get(null); ecran = e;
            if (mc != null) return;
        }
    }
    static boolean duSysteme(Class<?> c) { String n = c.getName(); return c.isPrimitive() || c.isArray() || n.startsWith("java.") || n.startsWith("javax.") || n.startsWith("sun.") || n.startsWith("jdk.") || n.startsWith("org.lwjgl."); }
    static Field champEcran(Class<?> jeu) {
        Field mieux = null;
        int note = Integer.MIN_VALUE;
        for (Field f : jeu.getDeclaredFields()) {
            Class<?> t = f.getType();
            if (Modifier.isStatic(f.getModifiers()) || duSysteme(t) || t.isInterface() || t.isEnum()) continue;
            int n = noteEcran(t, jeu);
            if (n > note) { note = n; mieux = f; }
        }
        return note > -100 ? mieux : null;
    }
    /** Un écran connaît le jeu, a deux listes d'éléments ou plus, une largeur et une hauteur, et guère d'autres nombres. */
    private static int noteEcran(Class<?> t, Class<?> jeu) {
        int listes = 0, entiers = 0;
        boolean lui = false;
        for (Class<?> c = t; c != null && !duSysteme(c); c = c.getSuperclass()) for (Field f : c.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers())) continue;
            if (f.getType() == List.class) listes++; else if (f.getType() == int.class) entiers++; else if (f.getType() == jeu) lui = true;
        }
        return !lui || listes < 2 || entiers < 2 ? Integer.MIN_VALUE : (Modifier.isAbstract(t.getModifiers()) ? 100 : 0) - entiers;
    }

    /* ---- les champs de saisie ---- */
    /** Forme d'une classe : 1 champ de saisie récent (LWJGL 3), 2 champ de saisie ancien, 3 aide à la saisie d'une feuille, 0 autre. */
    static int genre(Class<?> c) {
        Integer g = genres.get(c);
        if (g != null) return g;
        int r = 0, textes = 0, consos = 0, sources = 0, tests = 0, entiers = 0, bools = 0, listes = 0, gens = 0;
        for (Class<?> k = c; k != null && !duSysteme(k); k = k.getSuperclass()) for (Field f : k.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers())) continue;
            String t = f.getType().getName();
            if (t.equals("java.lang.String")) textes++;
            else if (t.equals("java.util.function.Consumer")) consos++;
            else if (t.equals("java.util.function.Supplier")) sources++;
            else if (t.equals("java.util.function.Predicate") || t.equals("com.google.common.base.Predicate")) tests++;
            else if (t.equals("int")) entiers++; else if (t.equals("boolean")) bools++; else if (t.equals("java.util.List")) listes++;
            else if (t.equals("java.util.function.BiFunction")) gens++;
        }
        if (consos == 1 && textes >= 1 && entiers >= 8 && bools >= 4 && survol(c) != null) r = 1;
        else if (consos >= 2 && sources >= 2 && entiers >= 2) r = 3;
        else if (consos == 0 && textes == 1 && listes == 0 && entiers >= 11 && entiers <= 14 && bools >= 5 && bools <= 6) r = 2;
        genres.put(c, r);
        return r;
    }
    /** « Le pointeur est-il dessus ? » : la seule méthode publique qui prend deux nombres et répond oui ou non. */
    static Method survol(Class<?> c) {
        if (survols.containsKey(c)) return survols.get(c);
        Method r = null;
        for (Method m : c.getMethods()) {
            Class<?>[] p = m.getParameterTypes();
            if (p.length == 2 && p[0] == double.class && p[1] == double.class && m.getReturnType() == boolean.class && !Modifier.isStatic(m.getModifiers())) { r = m; break; }
        }
        if (r != null) try { r.setAccessible(true); } catch (RuntimeException e) { r = null; }
        survols.put(c, r);
        return r;
    }
    private static Object chercher(Object o, double x, double y, int fond, IdentityHashMap<Object, Object> faits) throws Exception {
        if (o == null || fond > 5 || faits.size() > 3000 || faits.put(o, o) != null) return null;
        int g = genre(o.getClass());
        if (g == 1) return (Boolean) survol(o.getClass()).invoke(o, x, y) ? o : null;
        if (g == 2) return dedans(o, x, y) ? o : null;
        for (Class<?> k = o.getClass(); k != null && !duSysteme(k); k = k.getSuperclass()) for (Field f : k.getDeclaredFields()) {
            Class<?> t = f.getType();
            if (Modifier.isStatic(f.getModifiers()) || t.isPrimitive() || t == String.class) continue;
            boolean liste = List.class.isAssignableFrom(t);
            if (!liste && !t.isArray() && (duSysteme(t) || genre(t) == 0 && survol(t) == null)) continue;
            f.setAccessible(true);
            Object v = f.get(o);
            if (v == null) continue;
            if (liste || v instanceof Object[]) {
                List<?> l = liste ? (List<?>) v : Arrays.asList((Object[]) v);
                for (int i = 0; i < l.size() && i < 500; i++) {
                    Object q = l.get(i);
                    if (q == null || duSysteme(q.getClass()) || genre(q.getClass()) == 0 && survol(q.getClass()) == null) continue;
                    Object r = chercher(q, x, y, fond + 1, faits);
                    if (r != null) return r;
                }
            } else { Object r = chercher(v, x, y, fond + 1, faits); if (r != null) return r; }
        }
        return null;
    }
    /** Champ ancien : x, y, largeur et hauteur sont les quatre premiers nombres après la police (un numéro la précède parfois). */
    private static boolean dedans(Object o, double x, double y) throws Exception {
        int[] r = new int[4];
        int n = -1;
        Class<?> c = o.getClass();
        while (genre(c.getSuperclass()) == 2) c = c.getSuperclass();       // un mod a pu en dériver
        for (Field f : c.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers())) continue;
            if (n < 0) { if (!f.getType().isPrimitive() && f.getType() != String.class) n = 0; continue; }
            if (f.getType() == int.class && n < 4) { f.setAccessible(true); r[n++] = f.getInt(o); }
        }
        return n == 4 && x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3];
    }
    private static String texte(Object o) throws Exception {
        for (Class<?> k = o.getClass(); k != null; k = k.getSuperclass()) for (Field f : k.getDeclaredFields())
            if (f.getType() == String.class && !Modifier.isStatic(f.getModifiers()) && genre(k) > 0) { f.setAccessible(true); Object v = f.get(o); return v == null ? "" : (String) v; }
        return "";
    }
    /** Largeur et hauteur d'un écran : ses deux premiers nombres, dans la classe de base des écrans. */
    private static int[] taille(Class<?> c, Object e) throws Exception {
        Class<?> base = ecran.getType();
        int[] r = new int[2];
        int n = 0;
        for (Field f : base.getDeclaredFields()) if (f.getType() == int.class && !Modifier.isStatic(f.getModifiers()) && n < 2) { f.setAccessible(true); r[n++] = f.getInt(e); }
        return n == 2 ? r : null;
    }
    /** Panneau ou livre : l'écran a une aide à la saisie (récent), ou un panneau à quatre lignes (ancien). */
    static boolean estFeuille(Object e) throws Exception {
        for (Class<?> k = e.getClass(); k != null && k != ecran.getType(); k = k.getSuperclass()) for (Field f : k.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers()) || duSysteme(f.getType())) continue;
            if (genre(f.getType()) == 3) { f.setAccessible(true); if (f.get(e) != null) return true; }
            else if (k.getDeclaredFields().length <= 6) { f.setAccessible(true); if (quatreLignes(f.get(e))) return true; }
        }
        return false;
    }
    private static boolean quatreLignes(Object p) throws Exception {
        if (p == null) return false;
        for (Field f : p.getClass().getDeclaredFields()) if (f.getType().isArray() && !Modifier.isStatic(f.getModifiers()) && !f.getType().getComponentType().isPrimitive()) {
            f.setAccessible(true); Object v = f.get(p);
            if (v != null && Array.getLength(v) == 4) return true;
        }
        return false;
    }
    private Champs() { }
}
