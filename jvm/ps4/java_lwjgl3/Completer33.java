import jdk.internal.org.objectweb.asm.*;
import static jdk.internal.org.objectweb.asm.Opcodes.*;

/* Ajoute à LWJGL 3.2.2 ce que les mods écrits pour la 3.3 lui demandent (liste : tests/modpacks/Manques.java).
 * Usage : Completer33 DOSSIER   (y trouve MemoryUtil, APIUtil, Library et GLCapabilities) */
public class Completer33 extends Completer34 {
    public static void main(String[] a) throws Exception {
        String s = a[0] + "/org/lwjgl/system/", mu = "org/lwjgl/system/MemoryUtil", bb = "Ljava/nio/ByteBuffer;", lib = "org/lwjgl/system/Library", so = "Lorg/lwjgl/system/SharedLibrary;";
        classe(s + "MemoryUtil.class", () -> { memoire();
            methode("memByteBuffer", "(Lorg/lwjgl/system/Struct;)" + bb, m -> {
                m.visitVarInsn(ALOAD, 0); m.visitMethodInsn(INVOKEVIRTUAL, "org/lwjgl/system/Struct", "address", "()J", false);
                m.visitVarInsn(ALOAD, 0); m.visitMethodInsn(INVOKEVIRTUAL, "org/lwjgl/system/Struct", "sizeof", "()I", false);
                m.visitMethodInsn(INVOKESTATIC, mu, "memByteBuffer", "(JI)" + bb, false); m.visitInsn(ARETURN); });
            methode("memCopyAligned64", "(JJI)V", m -> { m.visitVarInsn(LLOAD, 0); m.visitVarInsn(LLOAD, 2); m.visitVarInsn(ILOAD, 4); m.visitInsn(I2L); m.visitMethodInsn(INVOKESTATIC, mu, "memCopy", "(JJJ)V", false); m.visitInsn(RETURN); });
        });
        classe(s + "APIUtil.class", () -> methode("apiGetFunctionAddressOptional", "(" + so + "Ljava/lang/String;)J", m -> {     /* 0 si la fonction manque */
            m.visitVarInsn(ALOAD, 0); m.visitVarInsn(ALOAD, 1); m.visitMethodInsn(INVOKEINTERFACE, "org/lwjgl/system/SharedLibrary", "getFunctionAddress", "(Ljava/lang/CharSequence;)J", true); m.visitInsn(LRETURN); }));
        classe(s + "Library.class", () -> {                       /* la 3.3 nomme aussi le module : il ne sert ici à rien */
            methode("loadNative", "(Ljava/lang/String;Ljava/lang/String;)" + so, m -> { m.visitVarInsn(ALOAD, 1); m.visitMethodInsn(INVOKESTATIC, lib, "loadNative", "(Ljava/lang/String;)" + so, false); m.visitInsn(ARETURN); });
            methode("loadNative", "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/String;)" + so, m -> { m.visitVarInsn(ALOAD, 0); m.visitVarInsn(ALOAD, 2); m.visitMethodInsn(INVOKESTATIC, lib, "loadNative", "(Ljava/lang/Class;Ljava/lang/String;)" + so, false); m.visitInsn(ARETURN); });
            methode("loadNative", "(Ljava/lang/Class;Ljava/lang/String;Lorg/lwjgl/system/Configuration;[Ljava/lang/String;)" + so, m -> { m.visitVarInsn(ALOAD, 0); m.visitVarInsn(ALOAD, 2); m.visitVarInsn(ALOAD, 3); m.visitMethodInsn(INVOKESTATIC, lib, "loadNative", "(Ljava/lang/Class;Lorg/lwjgl/system/Configuration;[Ljava/lang/String;)" + so, false); m.visitInsn(ARETURN); });
        });
        classe(a[0] + "/org/lwjgl/opengl/GLCapabilities.class", () -> w.visitField(ACC_PUBLIC | ACC_FINAL, "GL_KHR_shader_subgroup", "Z", null, null).visitEnd());      /* absent : faux (Flywheel, donc Create) */
    }
}
