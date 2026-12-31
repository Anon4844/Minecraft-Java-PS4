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
    private static boolean dedans(Object o, double x, double y) throws Exception { int[] r = cadre(o); return r != null && dans(r, x, y); }
    private static int[] cadre(Object o) throws Exception {
        int[] r = new int[4];
        int n = -1;
        Class<?> c = o.getClass();
        while (genre(c.getSuperclass()) == 2) c = c.getSuperclass();       // un mod a pu en dériver
        for (Field f : c.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers())) continue;
            if (n < 0) { if (!f.getType().isPrimitive() && f.getType() != String.class) n = 0; continue; }
            if (f.getType() == int.class && n < 4) { f.setAccessible(true); r[n++] = f.getInt(o); }
        }
        return n == 4 ? r : null;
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
    /* ---- ce qu'on peut viser : cases d'inventaire, boutons, lignes de liste. Le pointeur saute de l'un à l'autre, comme avec Controlify ---- */
    /** 2 : un inventaire ; 1 : un écran avec des boutons ; 0 : rien de connu, le pointeur reste libre. */
    private static int dits;
    private static void dire(Throwable t) { if (dits++ < 3) { System.out.println("champs: cible introuvable"); t.printStackTrace(System.out); } }
    static int genreEcran() {
        try {
            Object e = ecran();
            if (e == null) return 0;
            List<int[]> l = new ArrayList<int[]>();
            if (cases(e, l)) return 2;
            boutons(e, 0, new IdentityHashMap<Object, Object>(), l, taille(e.getClass(), e));
            return l.isEmpty() ? 0 : 1;
        } catch (Throwable t) { dire(t); return 0; }
    }
    /** La cible voisine du pointeur (pixels, depuis le haut) ; sens : 0 haut, 1 bas, 2 gauche, 3 droite. Son centre, ou null. */
    static int[] voisin(double x, double y, int w, int h, int sens) {
        try {
            Object e = ecran();
            int[] t = e == null ? null : taille(e.getClass(), e);
            if (t == null || t[0] <= 0 || t[1] <= 0) return null;
            double k = (double) w / t[0], q = (double) h / t[1], px = x / k, py = y / q, mieux = Double.MAX_VALUE;
            List<int[]> l = cibles(e, t);
            int[] m = null;
            int[] ici = null;
            for (int[] r : l) if (dans(r, px, py) && (ici == null || r[2] * r[3] < ici[2] * ici[3])) ici = r;       // la plus petite sous le pointeur
            if (ici != null) { px = ici[0] + ici[2] / 2.; py = ici[1] + ici[3] / 2.; }
            for (int[] r : l) {
                double cx = r[0] + r[2] / 2., cy = r[1] + r[3] / 2., ex = cx - px, ey = cy - py;
                boolean debout = sens < 2;
                double avance = sens == 0 ? -ey : sens == 1 ? ey : sens == 2 ? -ex : ex, ecart = Math.abs(debout ? ex : ey);
                if (debout ? px >= r[0] && px < r[0] + r[2] : py >= r[1] && py < r[1] + r[3]) ecart *= .1;       // en face, même décentré
                if (avance < 4 || ecart > avance * (debout ? 3 : 1.2) + 8) continue;
                if (avance + ecart * 2 < mieux) { mieux = avance + ecart * 2; m = r; }
            }
            if (m == null && System.getProperty("ps4.manette") != null) { StringBuilder d = new StringBuilder("champs: rien au sens " + sens + " depuis " + px + " " + py + " sur " + t[0] + "x" + t[1] + " :"); for (int[] r : l) d.append(' ').append(java.util.Arrays.toString(r)); System.out.println(d); }
            return m == null ? null : centre(m, k, q);
        } catch (Throwable t) { dire(t); return null; }
    }
    /** Le pointeur vient de s'arrêter : le centre de la case ou du petit bouton tout proche, ou null. */
    static int[] aimant(double x, double y, int w, int h) {
        try {
            Object e = ecran();
            int[] t = e == null ? null : taille(e.getClass(), e);
            if (t == null || t[0] <= 0 || t[1] <= 0) return null;
            double k = (double) w / t[0], q = (double) h / t[1], px = x / k, py = y / q, mieux = 14;
            int[] m = null;
            for (int[] r : cibles(e, t)) {
                if (r[2] > 40) { if (dans(r, px, py)) return null; continue; }        // sur un large bouton, le pointeur est déjà bien
                double d = Math.hypot(r[0] + r[2] / 2. - px, r[1] + r[3] / 2. - py);
                if (d < mieux) { mieux = d; m = r; }
            }
            return m == null ? null : centre(m, k, q);
        } catch (Throwable t) { return null; }
    }
    private static int[] centre(int[] r, double k, double q) { return new int[] { (int) ((r[0] + r[2] / 2.) * k), (int) ((r[1] + r[3] / 2.) * q) }; }
    private static boolean dans(int[] r, double x, double y) { return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3]; }
    static List<int[]> cibles(Object e, int[] t) throws Exception {
        List<int[]> tout = new ArrayList<int[]>(), l = new ArrayList<int[]>();
        cases(e, tout);
        boutons(e, 0, new IdentityHashMap<Object, Object>(), tout, t);
        for (int[] r : tout) {                 // hors de l'écran (cases cachées du mode créatif), ou déjà vu
            double cx = r[0] + r[2] / 2., cy = r[1] + r[3] / 2.;
            if (cx < 0 || cy < 0 || cx >= t[0] || cy >= t[1]) continue;
            boolean vu = false;
            for (int[] a : l) if (a[0] == r[0] && a[1] == r[1] && a[2] == r[2] && a[3] == r[3]) { vu = true; break; }
            if (!vu) l.add(r);
        }
        return l;
    }
    private static final Map<Class<?>, Field[]> nombres = new HashMap<Class<?>, Field[]>(), caseXY = new HashMap<Class<?>, Field[]>();
    private static final Map<Class<?>, Integer> ordres = new HashMap<Class<?>, Integer>();
    private static final Map<Class<?>, Field[]> anciens = new HashMap<Class<?>, Field[]>();
    /** Une case : sa classe de base a quatre nombres, numéro, rang, x et y dans cet ordre, et un inventaire. Rend x et y, ou null. */
    static Field[] caseDe(Class<?> c) {
        if (caseXY.containsKey(c)) return caseXY.get(c);
        Class<?> b = c;
        while (b.getSuperclass() != null && !duSysteme(b.getSuperclass())) b = b.getSuperclass();
        Field[] r = null;
        List<Field> n = new ArrayList<Field>();
        int autres = 0, listes = 0;
        for (Field f : b.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers())) continue;
            if (f.getType() == int.class) n.add(f); else if (List.class.isAssignableFrom(f.getType())) listes++; else if (!duSysteme(f.getType())) autres++;
        }
        if (n.size() == 4 && autres >= 1 && listes == 0 && survol(b) == null) { r = new Field[] { n.get(2), n.get(3) }; r[0].setAccessible(true); r[1].setAccessible(true); }
        caseXY.put(c, r);
        return r;
    }
    /** Les cases d'un inventaire ; son coin est donné par les deux premiers nombres écrits après le champ de l'inventaire. */
    private static boolean cases(Object e, List<int[]> l) throws Exception {
        for (Class<?> k = e.getClass(); k != null && k != ecran.getType() && !duSysteme(k); k = k.getSuperclass()) {
            Field[] fs = k.getDeclaredFields();
            for (int i = 0; i < fs.length; i++) {
                if (Modifier.isStatic(fs[i].getModifiers()) || duSysteme(fs[i].getType())) continue;
                fs[i].setAccessible(true);
                List<?> c = casesDe(fs[i].get(e));
                if (c == null) continue;
                int[] coin = new int[2];
                int n = 0;
                for (int j = i + 1; j < fs.length && n < 2; j++) if (fs[j].getType() == int.class && !Modifier.isStatic(fs[j].getModifiers())) { fs[j].setAccessible(true); coin[n++] = fs[j].getInt(e); }
                if (n < 2) continue;
                for (Object o : c) {
                    Field[] xy = o == null ? null : caseDe(o.getClass());
                    if (xy != null) l.add(new int[] { coin[0] + xy[0].getInt(o), coin[1] + xy[1].getInt(o), 16, 16 });
                }
                return true;
            }
        }
        return false;
    }
    private static List<?> casesDe(Object menu) throws Exception {
        if (menu == null) return null;
        for (Class<?> k = menu.getClass(); k != null && !duSysteme(k); k = k.getSuperclass()) for (Field f : k.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers()) || f.getType().isPrimitive() || !List.class.isAssignableFrom(f.getType())) continue;
            f.setAccessible(true);
            List<?> v = (List<?>) f.get(menu);
            if (v != null && !v.isEmpty() && v.get(0) != null && !duSysteme(v.get(0).getClass()) && caseDe(v.get(0).getClass()) != null) return v;
        }
        return null;
    }
    /** Boutons et lignes de liste sous o ; vrai s'il y en avait. */
    private static boolean boutons(Object o, int fond, IdentityHashMap<Object, Object> faits, List<int[]> l, int[] t) throws Exception {
        if (o == null || fond > 0 && ecran.getType().isInstance(o) || fond > 6 || faits.size() > 3000 || faits.put(o, o) != null) return false;
        int avant = l.size();
        for (Class<?> k = o.getClass(); k != null && !duSysteme(k); k = k.getSuperclass()) for (Field f : k.getDeclaredFields()) {
            Class<?> c = f.getType();
            if (Modifier.isStatic(f.getModifiers()) || c.isPrimitive() || c == String.class) continue;
            boolean liste = List.class.isAssignableFrom(c);
            if (!liste && !c.isArray() && (duSysteme(c) || !visable(c))) continue;
            f.setAccessible(true);
            Object v = f.get(o);
            if (v == null) continue;
            if (liste || v instanceof Object[]) {
                List<?> q = liste ? (List<?>) v : Arrays.asList((Object[]) v);
                for (int i = 0; i < q.size() && i < 500; i++) { Object x = q.get(i); if (x != null && !duSysteme(x.getClass()) && visable(x.getClass())) boutons(x, fond + 1, faits, l, t); }
            } else boutons(v, fond + 1, faits, l, t);
        }
        if (l.size() > avant) return true;
        if (fond == 0) return false;
        int[] r = genre(o.getClass()) == 2 ? cadre(o) : survol(o.getClass()) != null ? place(o, t) : ancien(o);
        if (r == null || r[2] <= 0 || r[3] <= 0 || r[2] > t[0] * .6 && r[3] > t[1] * .5) return false;
        l.add(r);
        return true;
    }
    private static boolean visable(Class<?> c) { return survol(c) != null || genre(c) == 2 || ancienDe(c) != null; }
    /** Bouton d'avant la 1.13 : largeur, hauteur, x, y, un texte, un numéro, puis actif et visible. */
    static Field[] ancienDe(Class<?> c) {
        if (anciens.containsKey(c)) return anciens.get(c);
        Field[] r = null;
        for (Class<?> k = c; k != null && !duSysteme(k) && r == null; k = k.getSuperclass()) {
            List<Field> n = new ArrayList<Field>(), b = new ArrayList<Field>();
            int textes = 0, autres = 0;
            for (Field f : k.getDeclaredFields()) {
                if (Modifier.isStatic(f.getModifiers())) continue;
                if (f.getType() == int.class) n.add(f); else if (f.getType() == boolean.class) b.add(f); else if (f.getType() == String.class) textes++; else if (!f.getType().isPrimitive()) autres++;
            }
            if (n.size() >= 5 && n.size() <= 7 && b.size() == 3 && textes == 1 && autres == 0) r = new Field[] { n.get(0), n.get(1), n.get(2), n.get(3), b.get(0), b.get(1) };
        }
        if (r != null) for (Field f : r) f.setAccessible(true);
        anciens.put(c, r);
        return r;
    }
    private static int[] ancien(Object o) throws Exception {
        Field[] f = ancienDe(o.getClass());
        return f == null || !f[4].getBoolean(o) || !f[5].getBoolean(o) ? null : new int[] { f[2].getInt(o), f[3].getInt(o), f[0].getInt(o), f[1].getInt(o) };
    }
    /** Élément récent : ses quatre premiers nombres sont sa place, dans un ordre qu'on vérifie en le questionnant ; sinon on le cherche en descendant l'écran. */
    private static int[] place(Object o, int[] t) throws Exception {
        Class<?> c = o.getClass();
        Method s = survol(c);
        Field[] n = nombres.get(c);
        if (n == null) {
            n = new Field[0];
            for (Class<?> k = c; k != null && !duSysteme(k); k = k.getSuperclass()) {
                List<Field> v = new ArrayList<Field>();
                for (Field f : k.getDeclaredFields()) if (f.getType() == int.class && !Modifier.isStatic(f.getModifiers()) && v.size() < 4) { f.setAccessible(true); v.add(f); }
                if (v.size() == 4) n = v.toArray(new Field[4]);          // la classe la plus haute l'emporte
            }
            nombres.put(c, n);
        }
        if (n.length == 4) {
            int a = n[0].getInt(o), b = n[1].getInt(o), d = n[2].getInt(o), e = n[3].getInt(o);
            Integer sens = ordres.get(c);
            for (int i = 0; i < 2; i++) {
                if (sens != null && sens != i) continue;
                int[] r = i == 0 ? new int[] { d, e, a, b } : new int[] { a, b, d, e };
                if (r[2] > 0 && r[3] > 0 && sur(s, o, r[0] + r[2] / 2., r[1] + r[3] / 2.) && !sur(s, o, r[0] - 3, r[1] + r[3] / 2.) && !sur(s, o, r[0] + r[2] / 2., r[1] + r[3] + 3)) { ordres.put(c, i); return r; }
            }
            if (sens != null) return null;                  // éteint ou caché en ce moment
        }
        int haut = -1, bas = -1;
        for (int y = 1; y < t[1]; y += 3) if (sur(s, o, t[0] / 2., y)) { if (haut < 0) haut = y; bas = y; } else if (haut >= 0) break;
        return haut < 0 || bas - haut < 6 ? null : new int[] { t[0] / 2 - 50, haut, 100, bas - haut + 1 };
    }
    private static boolean sur(Method s, Object o, double x, double y) throws Exception { return (Boolean) s.invoke(o, x, y); }

    private Champs() { }
}
