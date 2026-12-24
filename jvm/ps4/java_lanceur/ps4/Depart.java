package ps4;

import java.io.*;
import java.lang.reflect.*;
import java.security.ProtectionDomain;
import java.util.Arrays;
import jdk.internal.org.objectweb.asm.*;

/** Départ de Minecraft 1.8.9 sans Forge : Depart CLASSE ARGUMENTS... Même correction que ps4.forge.Allegement (morceaux
 *  proches refaits par les fils dédiés), posée en mémoire avant que le jeu ne charge la classe. -Dps4.blocs=principal : sans. */
public class Depart {
    static final String RENDU = "bfr";      // RenderGlobal dans la 1.8.9 d'origine

    static void corriger() throws Exception {
        ClassLoader l = Depart.class.getClassLoader();
        byte[] b;
        try (InputStream i = l.getResourceAsStream(RENDU + ".class")) {
            if (i == null) return;
            ByteArrayOutputStream o = new ByteArrayOutputStream(); byte[] t = new byte[8192];
            for (int k; (k = i.read(t)) > 0; ) o.write(t, 0, k);
            b = o.toByteArray();
        }
        final int[] n = { 0 };
        ClassWriter w = new ClassWriter(0);
        new ClassReader(b).accept(new ClassVisitor(Opcodes.ASM5, w) {
            @Override public MethodVisitor visitMethod(int acces, String m, String desc, String s, String[] ex) {
                MethodVisitor v = super.visitMethod(acces, m, desc, s, ex);
                if (!m.equals("a") || !desc.equals("(Lcj;Lbht;)Z")) return v;      // isPositionInRenderChunk
                n[0]++;
                v.visitCode(); v.visitInsn(Opcodes.ICONST_0); v.visitInsn(Opcodes.IRETURN); v.visitMaxs(1, 3); v.visitEnd();
                return null;
            }
        }, 0);
        if (n[0] == 1) {
            // le jar de Mojang est signé : même origine que ses voisines, sinon Java refuse la suivante
            ProtectionDomain d = Class.forName("cj", false, l).getProtectionDomain();
            Method m = ClassLoader.class.getDeclaredMethod("defineClass", String.class, byte[].class, int.class, int.class, ProtectionDomain.class);
            m.setAccessible(true); b = w.toByteArray(); m.invoke(l, RENDU, b, 0, b.length, d);
        }
        System.out.println("ps4: morceaux proches confies aux fils dedies (" + n[0] + " fonction)");
    }
    public static void main(String[] a) throws Throwable {
        if (a[0].startsWith("net.minecraft.client") && !"principal".equals(System.getProperty("ps4.blocs"))) try { corriger(); } catch (Throwable t) { System.out.println("ps4: correction non posee : " + t); }
        try { Class.forName(a[0]).getMethod("main", String[].class).invoke(null, (Object) Arrays.copyOfRange(a, 1, a.length)); }
        catch (InvocationTargetException t) { throw t.getCause(); }
    }
}
