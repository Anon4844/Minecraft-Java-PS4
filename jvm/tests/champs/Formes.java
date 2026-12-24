package org.lwjgl.opengl;
import java.io.*; import java.lang.reflect.*; import java.net.*; import java.util.*; import java.util.jar.*;
/** Pour un jar de Minecraft : quelles classes Champs prend-il pour des écrans et des champs de saisie ? */
public class Formes {
    public static void main(String[] a) throws Exception {
        List<URL> u = new ArrayList<>(); for (String s : a[1].split(":")) u.add(new File(s).toURI().toURL()); u.add(new File(a[0]).toURI().toURL());
        ClassLoader l = new URLClassLoader(u.toArray(new URL[0]), Formes.class.getClassLoader());
        List<String> un = new ArrayList<>(), deux = new ArrayList<>(), trois = new ArrayList<>(), jeux = new ArrayList<>(); int rates = 0;
        try (JarFile j = new JarFile(a[0])) { for (Enumeration<JarEntry> e = j.entries(); e.hasMoreElements(); ) {
            String n = e.nextElement().getName(); if (!n.endsWith(".class")) continue; n = n.substring(0, n.length() - 6).replace('/', '.');
            try { Class<?> c = Class.forName(n, false, l); if (Champs.duSysteme(c) || c.isInterface()) continue;
                int g = Champs.genre(c); (g == 1 ? un : g == 2 ? deux : g == 3 ? trois : new ArrayList<String>()).add(n);
                for (Field f : c.getDeclaredFields()) if (Modifier.isStatic(f.getModifiers()) && f.getType() == c && !c.isEnum()) { Field s = Champs.champEcran(c); if (s != null) { StringBuilder b = new StringBuilder(); int k = 0; for (Field q : s.getType().getDeclaredFields()) if (q.getType() == int.class && !Modifier.isStatic(q.getModifiers()) && k++ < 2) b.append(q.getName()).append(' '); jeux.add(n + " -> " + s.getName() + " : " + s.getType().getName() + " tailles " + b); } break; }
            } catch (Throwable t) { rates++; if (n.matches("ave|bao|bib|net.minecraft.client.Minecraft")) System.out.println("  " + n + " : " + t + " " + (t.getStackTrace().length > 0 ? t.getStackTrace()[0] : "")); } } }
        System.out.println("  jeu " + jeux + "\n  recents " + un + " anciens " + deux + " feuilles " + trois + " illisibles " + rates);
    }
}
