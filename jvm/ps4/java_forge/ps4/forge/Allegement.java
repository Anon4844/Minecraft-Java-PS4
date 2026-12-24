package ps4.forge;

import java.util.Map;
import net.minecraft.launchwrapper.IClassTransformer;
import net.minecraftforge.fml.relauncher.IFMLLoadingPlugin;
import org.objectweb.asm.*;

/** Minecraft 1.8.9 refait les morceaux de monde proches du joueur sur le fil principal : l'image attend, et tombe
 *  à moins de 10 par seconde quand beaucoup de blocs changent (eau, lumière, minage). Ici tout passe par les fils
 *  dédiés, comme le réglage alwaysSetupTerrainOffThread des Forge suivants. -Dps4.blocs=principal : comme avant. */
@IFMLLoadingPlugin.Name("PS4")
@IFMLLoadingPlugin.TransformerExclusions("ps4.forge.")
public class Allegement implements IFMLLoadingPlugin, IClassTransformer {
    public String[] getASMTransformerClass() { return new String[] { "ps4.forge.Allegement" }; }
    public String getModContainerClass() { return null; }
    public String getSetupClass() { return null; }
    public void injectData(Map<String, Object> d) { }
    public String getAccessTransformerClass() { return null; }

    public byte[] transform(String nom, String nomClair, byte[] b) {
        if (b == null || !"net.minecraft.client.renderer.RenderGlobal".equals(nomClair) || "principal".equals(System.getProperty("ps4.blocs"))) return b;
        final int[] n = { 0 };
        ClassWriter w = new ClassWriter(0);
        new ClassReader(b).accept(new ClassVisitor(Opcodes.ASM5, w) {
            @Override public MethodVisitor visitMethod(int acces, String m, String desc, String s, String[] ex) {
                MethodVisitor v = super.visitMethod(acces, m, desc, s, ex);
                // isPositionInRenderChunk, nom d'origine ou nom Forge
                if (!(m.equals("func_174983_a") || m.equals("a") && desc.equals("(Lcj;Lbht;)Z"))) return v;
                n[0]++;
                v.visitCode(); v.visitInsn(Opcodes.ICONST_0); v.visitInsn(Opcodes.IRETURN); v.visitMaxs(1, 3); v.visitEnd();
                return null;
            }
        }, 0);
        System.out.println("ps4: morceaux proches confies aux fils dedies (" + n[0] + " fonction)");
        return n[0] == 1 ? w.toByteArray() : b;
    }
}
