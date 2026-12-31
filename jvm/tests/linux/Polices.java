import java.awt.*; import java.awt.font.*; import java.awt.image.*; import java.io.*; import java.util.jar.*; import java.lang.instrument.*;
/** Le vrai dessin de texte de Java, et un agent chargé en route (Modern UI, Mod Loading Screen). */
public class Polices {
    static Instrumentation ins;
    public static void agentmain(String a, Instrumentation i) { ins = i; }
    public static void main(String[] a) throws Throwable {
        int rates = 0;
        try { long t = System.nanoTime(); Font f = new Font("SansSerif", Font.PLAIN, 32); BufferedImage im = new BufferedImage(300, 60, BufferedImage.TYPE_INT_ARGB); Graphics2D g = im.createGraphics();
            g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING, RenderingHints.VALUE_TEXT_ANTIALIAS_ON); g.setFont(f); FontRenderContext c = g.getFontRenderContext(); char[] s = "Bonjour PS4 été".toCharArray();
            GlyphVector v = f.layoutGlyphVector(c, s, 0, s.length, Font.LAYOUT_LEFT_TO_RIGHT); g.drawGlyphVector(v, 4, 40); int n = 0; for(int y = 0; y < 60; y++) for(int x = 0; x < 300; x++) if(im.getRGB(x, y) >>> 24 > 100) n++;
            if(n < 500 || v.getLogicalBounds().getWidth() < 100) throw new Exception("points " + n); System.out.println("NATIF polices : bon, " + n + " points, largeur " + (int)v.getLogicalBounds().getWidth() + ", " + (System.nanoTime() - t) / 1000000 + " ms, familles " + GraphicsEnvironment.getLocalGraphicsEnvironment().getAvailableFontFamilyNames().length);
        } catch(Throwable e) { rates++; System.out.println("NATIF polices : RATE " + e); e.printStackTrace(System.out); }
        try { File j = new File(System.getProperty("java.io.tmpdir"), "agent.jar"); Manifest m = new Manifest(); m.getMainAttributes().putValue("Manifest-Version", "1.0"); m.getMainAttributes().putValue("Launcher-Agent-Class", "Polices"); m.getMainAttributes().putValue("Can-Retransform-Classes", "true");
            new JarOutputStream(new FileOutputStream(j), m).close(); var x = Class.forName("sun.instrument.InstrumentationImpl").getDeclaredMethod("loadAgent", String.class); x.setAccessible(true); x.invoke(null, j.getPath());
            if(ins == null) throw new Exception("agent absent"); int[] vu = { 0 }; ins.addTransformer(new ClassFileTransformer() { public byte[] transform(ClassLoader l, String n, Class<?> k, java.security.ProtectionDomain d, byte[] b) { vu[0]++; return null; } }, true); ins.retransformClasses(java.util.Random.class);
            if(vu[0] == 0) throw new Exception("rien de transforme"); System.out.println("NATIF agent : bon, " + ins.getAllLoadedClasses().length + " classes vues");
        } catch(Throwable e) { rates++; System.out.println("NATIF agent : RATE " + e); e.printStackTrace(System.out); }
        System.out.println(rates == 0 ? "NATIFS OK" : "NATIFS " + rates + " rate(s)");
    }
}
