import java.nio.file.*;
import jdk.internal.org.objectweb.asm.*;

/* Ajoute à GLFW 3.2.2 ce que Minecraft 1.19 et 1.20 demandent à la 3.3 (liste : tests/suivi/lwjgl_manquant.pl).
 * Usage : Completer DOSSIER/org/lwjgl/glfw */
public class Completer {
    interface Corps { void ecrire(MethodVisitor m); }
    static void ajouter(String fichier, String nom, String type, int pile, int variables, Corps c) throws Exception {
        Path f = Paths.get(fichier);
        ClassReader r = new ClassReader(Files.readAllBytes(f));
        ClassWriter w = new ClassWriter(r, 0);
        r.accept(w, 0);
        MethodVisitor m = w.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC, nom, type, null, null);
        m.visitCode(); c.ecrire(m); m.visitMaxs(pile, variables); m.visitEnd();
        w.visitEnd();
        Files.write(f, w.toByteArray());
    }
    public static void main(String[] a) throws Exception {
        String i = "org/lwjgl/glfw/GLFWImage", t = "(ILorg/lwjgl/system/MemoryStack;)L" + i + "$Buffer;";
        ajouter(a[0] + "/GLFW.class", "glfwGetPlatform", "()I", 1, 0, m -> { m.visitLdcInsn(0x60004); m.visitInsn(Opcodes.IRETURN); });     /* X11 */
        for(String n : new String[] { "malloc", "calloc" })          /* mallocStack a changé de nom */
            ajouter(a[0] + "/GLFWImage.class", n, t, 2, 2, m -> { m.visitVarInsn(Opcodes.ILOAD, 0); m.visitVarInsn(Opcodes.ALOAD, 1);
                m.visitMethodInsn(Opcodes.INVOKESTATIC, i, n + "Stack", t, false); m.visitInsn(Opcodes.ARETURN); });
        ajouter(a[0] + "/GLFWNativeGLX.class", "setPath", "(Lorg/lwjgl/system/FunctionProvider;)V", 0, 1, m -> m.visitInsn(Opcodes.RETURN));
    }
}
