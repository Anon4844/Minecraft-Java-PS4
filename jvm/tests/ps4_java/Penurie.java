import java.util.*;
/** La mémoire de la console manque : 500 Mo d'objets gardés, beaucoup de passage, puis des classes et des tampons. Doit finir. */
public class Penurie {
    static final class Neuf extends ClassLoader { Class<?> faire(byte[] b) { return defineClass(null, b, 0, b.length); } }
    public static void main(String[] a) throws Exception {
        List<byte[]> garde = new ArrayList<>(); long t = System.nanoTime(), bruit = 0; int tours = a.length > 0 ? Integer.parseInt(a[0]) : 60000;
        for (int i = 0; i < 500; i++) garde.add(new byte[1 << 20]);
        System.out.println("500 Mo gardes, " + (System.nanoTime() - t) / 1000000 + " ms");
        for (int i = 0; i < tours; i++) { byte[] b = new byte[200000]; bruit += b.length; if (i % 3 == 0) garde.set(i % 500, new byte[1 << 20]); }
        System.out.println("passage fini, " + (System.nanoTime() - t) / 1000000 + " ms");
        List<Object> classes = new ArrayList<>(); byte[] c;
        try (java.io.InputStream s = Penurie.class.getResourceAsStream("Penurie$Neuf.class")) { java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream(); byte[] b = new byte[4096]; for (int n; (n = s.read(b)) > 0; ) o.write(b, 0, n); c = o.toByteArray(); }
        for (int i = 0; i < 4000; i++) classes.add(new Neuf().faire(c).getDeclaredMethods());
        System.out.println("PENURIE OK, " + (bruit >> 30) + " Go passes, " + classes.size() + " classes, tas " + (Runtime.getRuntime().totalMemory() >> 20) + " Mo, " + (System.nanoTime() - t) / 1000000 + " ms");
        try { for (int i = 0; i < 4000; i++) garde.add(new byte[1 << 20]); System.out.println("PENURIE ECHEC : tout est passe"); }
        catch (OutOfMemoryError e) { garde.clear(); System.out.println("PENURIE OK, manque dit proprement : " + e.getMessage()); }
    }
}
