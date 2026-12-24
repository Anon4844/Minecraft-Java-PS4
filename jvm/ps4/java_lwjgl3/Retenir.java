import java.nio.file.*;
import jdk.internal.org.objectweb.asm.*;
import static jdk.internal.org.objectweb.asm.Opcodes.*;

/* Usage : Retenir MemoryUtil.class — slice et duplicate gardent la zone d'origine en vie (voir Ps4Parent). */
public class Retenir {
    static int faits;
    public static void main(String[] a) throws Exception {
        Path f = Paths.get(a[0]);
        ClassReader l = new ClassReader(Files.readAllBytes(f));
        ClassWriter w = new ClassWriter(l, ClassWriter.COMPUTE_MAXS);
        l.accept(new ClassVisitor(ASM8, w) {
            @Override public MethodVisitor visitMethod(int acc, String nom, String type, String s, String[] e) {
                MethodVisitor m = super.visitMethod(acc, nom, type, s, e);
                if(!(nom.equals("slice") || nom.equals("duplicate")) || !type.startsWith("(Ljava/lang/Class;Ljava/nio/Buffer;")) return m;
                return new MethodVisitor(ASM8, m) {
                    @Override public void visitMethodInsn(int op, String c, String n, String t, boolean i) {
                        super.visitMethodInsn(op, c, n, t, i);
                        if(!n.equals("getObject")) return;
                        super.visitVarInsn(ALOAD, 1);
                        super.visitMethodInsn(INVOKESTATIC, "org/lwjgl/system/Ps4Parent", "de", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;", false);
                        faits++;
                    }
                };
            }
        }, 0);
        if(faits != 2) throw new IllegalStateException("2 endroits attendus, " + faits);
        Files.write(f, w.toByteArray());
    }
}
