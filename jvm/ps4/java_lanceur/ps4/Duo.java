package ps4;

import java.io.*;
import java.lang.reflect.*;
import java.net.*;
import java.nio.file.*;
import java.util.*;
import jdk.internal.org.objectweb.asm.*;

/** Écran partagé de Minecraft 1.7.10 à 1.12.2 : Duo CLASSE ARGUMENTS... lance le jeu deux fois, chacun avec ses classes et son dossier. */
public class Duo {
    /** Le jeu ne doit pas dormir pendant son tour, et un seul des deux a le son : les deux règlent la même sortie. */
    private static void corriger(ClassLoader l, final boolean muet) throws Exception {
        poser(l, "org.lwjgl.opengl.Sync", "sync", false);
        if (muet) poser(l, "org.lwjgl.openal.AL", "create", true);
    }
    private static void poser(ClassLoader l, String nom, final String methode, final boolean refuser) throws Exception {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        try (InputStream i = l.getResourceAsStream(nom.replace('.', '/') + ".class")) { byte[] t = new byte[8192]; for (int k; (k = i.read(t)) > 0; ) o.write(t, 0, k); }
        ClassWriter w = new ClassWriter(0);
        new ClassReader(o.toByteArray()).accept(new ClassVisitor(Opcodes.ASM5, w) {
            @Override public MethodVisitor visitMethod(int acces, String m, String desc, String s, String[] ex) {
                MethodVisitor v = super.visitMethod(acces, m, desc, s, ex);
                if (!m.equals(methode) || !desc.endsWith(")V")) return v;
                v.visitCode();
                if (refuser) {
                    v.visitTypeInsn(Opcodes.NEW, "org/lwjgl/LWJGLException"); v.visitInsn(Opcodes.DUP); v.visitLdcInsn("le son vient du joueur 1");
                    v.visitMethodInsn(Opcodes.INVOKESPECIAL, "org/lwjgl/LWJGLException", "<init>", "(Ljava/lang/String;)V", false); v.visitInsn(Opcodes.ATHROW);
                } else v.visitInsn(Opcodes.RETURN);
                v.visitMaxs(3, 8); v.visitEnd();
                return null;
            }
        }, 0);
        byte[] b = w.toByteArray();
        Method d = ClassLoader.class.getDeclaredMethod("defineClass", String.class, byte[].class, int.class, int.class);
        d.setAccessible(true); d.invoke(l, nom, b, 0, b.length);
    }
    /** Forge pose un gardien (contre System.exit) et refuse qu'il y en ait un second dans la machine Java : aucun des deux. */
    private static void sansGardien(ClassLoader l) throws Exception {
        sansGardien(l, "net.minecraftforge.fml.common.launcher."); sansGardien(l, "cpw.mods.fml.common.launcher.");      // jusqu'à la 1.7.10
    }
    private static void sansGardien(ClassLoader l, String paquet) throws Exception {
        String nom = paquet + "FMLTweaker";
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        try (InputStream i = l.getResourceAsStream(nom.replace('.', '/') + ".class")) { if (i == null) return; byte[] t = new byte[8192]; for (int k; (k = i.read(t)) > 0; ) o.write(t, 0, k); }
        ClassWriter w = new ClassWriter(0);
        new ClassReader(o.toByteArray()).accept(new ClassVisitor(Opcodes.ASM5, w) {
             public MethodVisitor visitMethod(int acces, String m, String desc, String s, String[] ex) {
                return new MethodVisitor(Opcodes.ASM5, super.visitMethod(acces, m, desc, s, ex)) {
                     public void visitMethodInsn(int op, String c, String n, String d, boolean itf) {
                        if (c.equals("java/lang/System") && n.equals("setSecurityManager")) visitInsn(Opcodes.POP); else super.visitMethodInsn(op, c, n, d, itf);
                    }
                };
            }
        }, 0);
        byte[] b = w.toByteArray();
        java.security.ProtectionDomain p = Class.forName(paquet + "FMLInjectionAndSortingTweaker", false, l).getProtectionDomain();
        Method d = ClassLoader.class.getDeclaredMethod("defineClass", String.class, byte[].class, int.class, int.class, java.security.ProtectionDomain.class);
        d.setAccessible(true); d.invoke(l, nom, b, 0, b.length, p);
    }
    private static void choisir(ClassLoader l, int j) throws Exception { Class.forName("org.lwjgl.opengl.Partage", true, l).getMethod("choisir", int.class).invoke(null, j); }
    private static void lancer(ClassLoader l, String[] a) throws Throwable {
        try { Class.forName("ps4.Depart", true, l).getMethod("main", String[].class).invoke(null, (Object) a); }
        catch (InvocationTargetException t) { throw t.getCause(); }
    }
    /** Réglages du second : ceux du premier, avec une vue plus courte. Les siens sont gardés ensuite. */
    /** Les mods du premier, à l'identique : Forge refuse d'entrer dans un monde qui en a d'autres. */
    private static void mods(File de, File vers) throws IOException {
        File[] l = de.listFiles(), v = vers.listFiles();
        if (v != null) for (File f : v) if (f.isFile() && !new File(de, f.getName()).isFile()) f.delete();
        if (l == null) return;
        vers.mkdirs();
        for (File f : l) {
            File g = new File(vers, f.getName());
            if (f.isDirectory()) mods(f, g);
            else if (g.length() != f.length()) Files.copy(f.toPath(), g.toPath(), StandardCopyOption.REPLACE_EXISTING);
        }
    }
    private static void preparer(File de, File vers) throws IOException {
        vers.mkdirs();
        mods(new File(de, "mods"), new File(vers, "mods"));
        if (!new File(vers, "config").exists()) mods(new File(de, "config"), new File(vers, "config"));
        File o = new File(vers, "options.txt"), p = new File(de, "options.txt");
        if (o.exists() || !p.exists()) return;
        List<String> n = new ArrayList<>();
        for (String s : Files.readAllLines(p.toPath())) if (!s.startsWith("renderDistance:")) n.add(s);
        n.add("renderDistance:6");
        Files.write(o.toPath(), n);
    }
    /** L'adresse d'un fichier pour le joueur 2, écrite autrement (/./dossier/nom) : Java garde ouvert un seul exemplaire par adresse, et l'un des
     * deux jeux le fermait pendant que l'autre le lisait (« Stream closed », Forge 1.12.2). */
    private static URL aPart(File f) throws IOException {
        String s = f.toURI().toURL().toString();
        return new URL(s.endsWith("/") || !s.startsWith("file:/") ? s : "file:/." + s.substring(5));
    }
    public static void main(String[] a) throws Throwable {
        List<URL> u = new ArrayList<>();
        for (String s : System.getProperty("java.class.path").split(":")) if (!s.isEmpty()) u.add(aPart(new File(s)));
        final ClassLoader un = Duo.class.getClassLoader(), deux = new URLClassLoader(u.toArray(new URL[0]), un.getParent());
        corriger(un, false); corriger(deux, true); sansGardien(un); sansGardien(deux);
        ZipADeux.installer();
        choisir(un, 0); choisir(deux, 1);
        final String[] b = a.clone();
        for (int i = 1; i + 1 < b.length; i++) {
            if (b[i].equals("--gameDir")) { File d = new File(b[i + 1]), j = new File(d, "joueur2"); preparer(d, j); b[++i] = j.getPath(); }
            else if (b[i].equals("--width")) b[++i] = String.valueOf(Integer.parseInt(b[i]) / 2);
            else if (b[i].equals("--username")) b[++i] = System.getProperty("ps4.joueur2", "Joueur2");
            else if (b[i].equals("--accessToken")) b[++i] = "0";       // le compte est celui du joueur 1
            else if (b[i].equals("--uuid")) b[++i] = UUID.nameUUIDFromBytes(("OfflinePlayer:" + System.getProperty("ps4.joueur2", "Joueur2")).getBytes("UTF-8")).toString().replace("-", "");
        }
        Thread t = new Thread(new ThreadGroup(ZipADeux.GROUPE), new Runnable() { public void run() {
            try { lancer(deux, b); } catch (Throwable e) {
                System.out.println("duo: le jeu du joueur 2 s'est arrete"); e.printStackTrace();
                try { Class.forName("org.lwjgl.opengl.Partage", true, deux).getMethod("parti").invoke(null); } catch (Exception f) { f.printStackTrace(); }
            }
        } }, "Joueur 2", 4 << 20);
        t.setContextClassLoader(deux); t.start();
        lancer(un, a);
    }
}
