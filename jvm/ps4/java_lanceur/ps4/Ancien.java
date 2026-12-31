package ps4;

import java.io.*;
import java.lang.reflect.*;
import java.util.Enumeration;
import java.util.jar.JarEntry;
import java.util.jar.JarFile;
import jdk.internal.org.objectweb.asm.ClassReader;

/** Départ de Minecraft 1.0 à 1.5.2 : Ancien JOUEUR SESSION --gameDir D [--width L --height H]...
 *  Leur main() ouvre une fenêtre AWT, qui n'existe pas ici. On fait le même travail sans elle : le jeu est construit sans
 *  cadre ni toile (il ouvre alors lui-même son affichage LWJGL), puis lancé sur ce fil. Les noms du jeu sont brouillés :
 *  tout est retrouvé par sa forme. */
public class Ancien {
    static final String JEU = "net.minecraft.client.Minecraft";

    /** La classe concrète du jeu : de préférence celle de main(), dont le constructeur reçoit le cadre. */
    static Class<?> concrete(Class<?> jeu) throws Exception {
        File jar = new File(jeu.getProtectionDomain().getCodeSource().getLocation().toURI());
        String mere = JEU.replace('.', '/');
        Class<?> repli = null;
        try (JarFile j = new JarFile(jar)) {
            for (Enumeration<JarEntry> e = j.entries(); e.hasMoreElements(); ) {
                JarEntry x = e.nextElement();
                if (!x.getName().endsWith(".class")) continue;
                String nom;
                try (InputStream i = j.getInputStream(x)) {
                    ClassReader r = new ClassReader(i);
                    if (!mere.equals(r.getSuperName())) continue;
                    nom = r.getClassName().replace('/', '.');
                }
                Class<?> c = Class.forName(nom, false, jeu.getClassLoader());
                if (Modifier.isAbstract(c.getModifiers())) continue;
                for (Constructor<?> k : c.getDeclaredConstructors())
                    for (Class<?> p : k.getParameterTypes()) if (p.getName().equals("java.awt.Frame")) return c;
                repli = c;
            }
        }
        if (repli == null) throw new ClassNotFoundException("aucune classe de jeu dans " + jar);
        return repli;
    }

    static Object construire(Class<?> c, int largeur, int hauteur) throws Exception {
        Constructor<?> k = c.getDeclaredConstructors()[0];
        Class<?>[] p = k.getParameterTypes();
        Object[] v = new Object[p.length];
        for (int i = 0, n = 0; i < p.length; i++) {
            if (p[i] == int.class) v[i] = n++ == 0 ? largeur : hauteur;
            else if (p[i] == boolean.class) v[i] = false;
        }
        k.setAccessible(true);
        return k.newInstance(v);
    }

    /** Le dossier du jeu : son seul champ statique de type File (sinon il choisit ~/.minecraft). */
    static void dossier(Class<?> jeu, File d) throws Exception {
        for (Field f : jeu.getDeclaredFields())
            if (f.getType() == File.class && Modifier.isStatic(f.getModifiers())) {
                f.setAccessible(true);
                f.set(null, d);
                return;
            }
        throw new NoSuchFieldException("dossier du jeu");
    }

    /** La session : le champ du jeu dont la classe ne garde que des textes et se construit avec deux (nom, jeton). */
    static void session(Class<?> jeu, Object o, String nom, String jeton) throws Exception {
        for (Field f : jeu.getDeclaredFields()) {
            Class<?> t = f.getType();
            if (Modifier.isStatic(f.getModifiers()) || t.isPrimitive() || t.isArray() || t.getName().startsWith("java")) continue;
            Constructor<?> k;
            try { k = t.getDeclaredConstructor(String.class, String.class); } catch (NoSuchMethodException e) { continue; }
            int textes = 0, autres = 0;
            for (Field g : t.getDeclaredFields())
                if (!Modifier.isStatic(g.getModifiers())) { if (g.getType() == String.class) textes++; else autres++; }
            if (textes < 2 || autres > 0) continue;
            f.setAccessible(true);
            k.setAccessible(true);
            f.set(o, k.newInstance(nom, jeton));
            return;
        }
        System.out.println("ps4: session introuvable, nom du joueur par defaut");
    }

    /** Une toile de la taille de l'écran, qui n'est jamais affichée : seule sa taille sert. */
    static class Toile extends java.awt.Canvas {
        private int cote(String q, int repli) {
            try {
                Object m = Class.forName("org.lwjgl.opengl.Display").getMethod("getDisplayMode").invoke(null);
                return (Integer) m.getClass().getMethod(q).invoke(m);
            } catch (Exception e) { return repli; }
        }
        @Override public int getWidth() { return cote("getWidth", 1280); }
        @Override public int getHeight() { return cote("getHeight", 720); }
    }

    /** En rendant la souris (pause, inventaire), le jeu demande la taille de sa toile, vide ici. L'objet qui s'en sert naît
     *  pendant l'ouverture du jeu : on l'attend, puis on lui donne une toile. */
    static void souris(final Class<?> jeu, final Object o) {
        Thread t = new Thread("ps4 souris") { @Override public void run() {
            try {
                java.awt.Component toile = new Toile();
                for (int i = 0; i < 1200; i++, Thread.sleep(100))
                    for (Field f : jeu.getDeclaredFields()) {
                        if (Modifier.isStatic(f.getModifiers()) || f.getType().isPrimitive() || f.getType().getName().startsWith("java")) continue;
                        for (Field g : f.getType().getDeclaredFields()) {
                            if (g.getType() != java.awt.Component.class || Modifier.isStatic(g.getModifiers())) continue;
                            f.setAccessible(true); g.setAccessible(true);
                            Object s = f.get(o);
                            if (s == null) continue;
                            if (g.get(s) == null) g.set(s, toile);
                            System.out.println("ps4: souris prete");
                            return;
                        }
                    }
                System.out.println("ps4: souris introuvable");
            } catch (Throwable e) { System.out.println("ps4: souris: " + e); }
        } };
        t.setDaemon(true);
        t.start();
    }

    public static void main(String[] a) throws Throwable {
        String nom = a.length > 0 ? a[0] : "Joueur", jeton = a.length > 1 ? a[1] : "-", jeu = ".";
        int largeur = 1280, hauteur = 720;
        for (int i = 2; i + 1 < a.length; i++) {
            if (a[i].equals("--gameDir")) jeu = a[++i];
            else if (a[i].equals("--width")) largeur = Integer.parseInt(a[++i]);
            else if (a[i].equals("--height")) hauteur = Integer.parseInt(a[++i]);
        }
        System.setProperty("java.awt.headless", "true");
        Class<?> m = Class.forName(JEU);
        dossier(m, new File(jeu));
        Object o = construire(concrete(m), largeur, hauteur);
        session(m, o, nom, jeton);
        System.out.println("ps4: Minecraft ancien, " + o.getClass().getName() + ", sans fenetre AWT");
        Thread.currentThread().setName("Minecraft main thread");
        souris(m, o);
        ((Runnable) o).run();
    }
}
