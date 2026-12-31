import java.nio.file.*;
import java.util.*;
import jdk.internal.org.objectweb.asm.*;

/** LWJGL 3.3 a renommé mallocStack et callocStack des structures en malloc et calloc : les mods récents demandent les nouveaux noms.
 *  Pour chaque classe du dossier, l'ancien garde son nom et gagne le nouveau. */
public class Structures implements Opcodes {
    public static void main(String[] a) throws Exception {
        int[] n = { 0 };
        List<Path> l = new ArrayList<>();
        for(String d : a) try(var s = Files.walk(Path.of(d))) { s.filter(p -> p.toString().endsWith(".class")).forEach(l::add); }
        for(Path p : l) {
            ClassReader r = new ClassReader(Files.readAllBytes(p));
            ClassWriter w = new ClassWriter(r, 0);
            Set<String> la = new HashSet<>();
            List<String[]> neufs = new ArrayList<>();
            r.accept(new ClassVisitor(ASM8, w) {
                @Override public MethodVisitor visitMethod(int acc, String nom, String desc, String sig, String[] ex) {
                    la.add(nom + desc);
                    if((acc & ACC_STATIC) != 0 && (acc & ACC_PUBLIC) != 0 && (nom.equals("mallocStack") || nom.equals("callocStack")) && desc.contains("Lorg/lwjgl/system/MemoryStack;"))
                        neufs.add(new String[] { nom, desc });
                    return super.visitMethod(acc, nom, desc, sig, ex);
                }
                @Override public void visitEnd() {
                    for(String[] m : neufs) {
                        String nom = m[0].substring(0, 6);
                        if(!la.add(nom + m[1])) continue;
                        MethodVisitor v = super.visitMethod(ACC_PUBLIC | ACC_STATIC, nom, m[1], null, null);
                        int k = 0;
                        v.visitCode();
                        for(Type t : Type.getArgumentTypes(m[1])) { v.visitVarInsn(t.getOpcode(ILOAD), k); k += t.getSize(); }
                        v.visitMethodInsn(INVOKESTATIC, r.getClassName(), m[0], m[1], (r.getAccess() & ACC_INTERFACE) != 0);
                        v.visitInsn(ARETURN); v.visitMaxs(Math.max(k, 1), k); v.visitEnd(); n[0]++;
                    }
                    super.visitEnd();
                }
            }, 0);
            if(!neufs.isEmpty()) Files.write(p, w.toByteArray());
        }
        System.out.println("structures : " + n[0] + " noms de LWJGL 3.3 ajoutés");
        if(n[0] == 0) System.exit(1);
    }
}
