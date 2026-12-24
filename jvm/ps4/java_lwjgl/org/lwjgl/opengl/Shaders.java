package org.lwjgl.opengl;

import java.io.*;
import java.util.*;
import java.util.zip.*;

/** OpenGL annoncé avec LWJGL 2. D'ordinaire 2.0. Si un mod consulte « OpenGL20 » pour décider d'employer des shaders, absents
 * ici, c'est 1.5 : il prend alors son chemin sans eux (dessin des blocs de Nothirium, par exemple). Sans un tel mod, rien ne
 * change : en dessous de 2.0, le menu principal affiche un avertissement de vieille carte graphique.
 * La recherche lit les classes des mods ; son résultat est gardé tant que les fichiers restent les mêmes. */
final class Shaders {
    private static native void nSansShaders();
    private static final byte[] MOT = "OpenGL20".getBytes();

    static void verifier() {
        try {
            File jeu = new File(System.getProperty("user.dir"));
            List<File> mods = new ArrayList<File>();
            lister(new File(jeu, "mods"), mods);
            if (mods.isEmpty()) return;
            Collections.sort(mods);
            StringBuilder s = new StringBuilder();
            for (File f : mods) s.append(f.getName()).append(' ').append(f.length()).append(';');
            String cle = Integer.toHexString(s.toString().hashCode());
            File memoire = new File(jeu, ".shaders_ps4");
            String vu = "";
            try (BufferedReader r = new BufferedReader(new FileReader(memoire))) { vu = String.valueOf(r.readLine()); } catch (IOException e) { }
            boolean oui;
            if (vu.startsWith(cle + " ")) oui = vu.endsWith(" 1");
            else {
                oui = false;
                for (File f : mods) if (consulte(f)) { oui = true; break; }
                try (Writer w = new FileWriter(memoire)) { w.write(cle + (oui ? " 1\n" : " 0\n")); } catch (IOException e) { }
            }
            if (oui) { System.out.println("gl: un mod consulte OpenGL20 : OpenGL 1.5 annonce, sans shaders"); nSansShaders(); }
        } catch (Throwable e) { System.out.println("gl: recherche des shaders dans les mods : " + e); }
    }
    private static void lister(File dossier, List<File> mods) {
        File[] l = dossier.listFiles();
        if (l == null) return;
        for (File f : l) {
            String n = f.getName();
            if (f.isDirectory()) { if (n.startsWith("1.")) lister(f, mods); }       // dossier au numéro de version
            else if (n.endsWith(".jar") && !n.startsWith("ps4-")) mods.add(f);
        }
    }
    private static boolean consulte(File jar) {
        byte[] t = new byte[1 << 16];
        try (ZipFile z = new ZipFile(jar)) {
            for (Enumeration<? extends ZipEntry> l = z.entries(); l.hasMoreElements();) {
                ZipEntry e = l.nextElement();
                if (!e.getName().endsWith(".class")) continue;
                int n = 0, lu;
                try (InputStream in = z.getInputStream(e)) {
                    while ((lu = in.read(t, n, t.length - n)) > 0) if ((n += lu) == t.length) t = Arrays.copyOf(t, 2 * n);
                }
                for (int i = 0; i + MOT.length <= n; i++) {
                    int k = 0;
                    while (k < MOT.length && t[i + k] == MOT[k]) k++;
                    if (k == MOT.length) return true;
                }
            }
        } catch (IOException e) { }
        return false;
    }
}
