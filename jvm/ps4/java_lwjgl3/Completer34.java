import java.nio.file.*;
import java.util.function.*;
import jdk.internal.org.objectweb.asm.*;
import static jdk.internal.org.objectweb.asm.Opcodes.*;

/* Ajoute à LWJGL 3.2.2 ce que Minecraft 26.1 demande à la 3.4 (liste : tests/suivi/lwjgl_manquant.pl).
 * Usage : Completer34 DOSSIER   (y trouve GLFW, MemoryUtil, STBImageResize et TinyFileDialogs) */
public class Completer34 {
    static ClassWriter w;
    static void classe(String fichier, Runnable r) throws Exception {
        Path f = Paths.get(fichier);
        ClassReader l = new ClassReader(Files.readAllBytes(f));
        w = new ClassWriter(l, ClassWriter.COMPUTE_MAXS);
        l.accept(w, 0); r.run(); w.visitEnd();
        Files.write(f, w.toByteArray());
    }
    static void methode(String nom, String type, Consumer<MethodVisitor> c) {
        MethodVisitor m = w.visitMethod(ACC_PUBLIC | ACC_STATIC, nom, type, null, null);
        m.visitCode(); c.accept(m); m.visitMaxs(0, 0); m.visitEnd();
    }
    public static void main(String[] a) throws Exception {
        String g = "Lorg/lwjgl/glfw/GLFW", mu = "org/lwjgl/system/MemoryUtil";
        classe(a[0] + "/org/lwjgl/glfw/GLFW.class", () -> {
            methode("glfwPlatformSupported", "(I)Z", m -> { m.visitInsn(ICONST_1); m.visitInsn(IRETURN); });
            for(String n : new String[] { "IMEStatus", "Preedit" })
                methode("glfwSet" + n + "Callback", "(J" + g + n + "CallbackI;)" + g + n + "Callback;", m -> { m.visitInsn(ACONST_NULL); m.visitInsn(ARETURN); });
            methode("glfwSetPreeditCursorRectangle", "(JIIII)V", m -> m.visitInsn(RETURN));
        });
        classe(a[0] + "/" + mu + ".class", () -> {
            for(String t : new String[] { "Byte", "Short", "Char", "Int", "Long", "Float", "Double" })
                methode("memFree", "(Ljava/nio/" + t + "Buffer;)V", m -> { m.visitVarInsn(ALOAD, 0); m.visitMethodInsn(INVOKESTATIC, mu, "memFree", "(Ljava/nio/Buffer;)V", false); m.visitInsn(RETURN); });
            methode("memByteBuffer", "(Ljava/nio/IntBuffer;)Ljava/nio/ByteBuffer;", m -> {
                m.visitVarInsn(ALOAD, 0); m.visitMethodInsn(INVOKESTATIC, mu, "memAddress", "(Ljava/nio/IntBuffer;)J", false);
                m.visitVarInsn(ALOAD, 0); m.visitMethodInsn(INVOKEVIRTUAL, "java/nio/IntBuffer", "remaining", "()I", false); m.visitInsn(ICONST_2); m.visitInsn(ISHL);
                m.visitMethodInsn(INVOKESTATIC, mu, "memByteBuffer", "(JI)Ljava/nio/ByteBuffer;", false); m.visitInsn(ARETURN); });
        });
        classe(a[0] + "/org/lwjgl/stb/STBImageResize.class", () ->     /* renvoie maintenant l'image produite, ou 0 */
            methode("nstbir_resize_uint8_linear", "(JIIIJIIII)J", m -> {
                Label rate = new Label();
                m.visitVarInsn(LLOAD, 0); for(int i = 2; i < 5; i++) m.visitVarInsn(ILOAD, i);
                m.visitVarInsn(LLOAD, 5); for(int i = 7; i < 11; i++) m.visitVarInsn(ILOAD, i);
                m.visitMethodInsn(INVOKESTATIC, "org/lwjgl/stb/STBImageResize", "nstbir_resize_uint8", "(JIIIJIIII)I", false);
                m.visitJumpInsn(IFEQ, rate); m.visitVarInsn(LLOAD, 5); m.visitInsn(LRETURN);
                m.visitLabel(rate); m.visitFrame(F_SAME, 0, null, 0, null); m.visitInsn(LCONST_0); m.visitInsn(LRETURN); }));
        String s = "Ljava/lang/CharSequence;";
        classe(a[0] + "/org/lwjgl/util/tinyfd/TinyFileDialogs.class", () ->     /* pas de fenêtre système : le texte va au journal */
            methode("tinyfd_messageBox", "(" + s + s + s + s + "I)I", m -> {
                m.visitFieldInsn(GETSTATIC, "java/lang/System", "err", "Ljava/io/PrintStream;"); m.visitVarInsn(ALOAD, 1);
                m.visitMethodInsn(INVOKEVIRTUAL, "java/io/PrintStream", "println", "(Ljava/lang/Object;)V", false); m.visitInsn(ICONST_1); m.visitInsn(IRETURN); }));
    }
}
