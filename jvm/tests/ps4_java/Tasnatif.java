import java.lang.reflect.Field;
/** 400 Mo natifs en petits morceaux, sur quatre fils, relus puis rendus deux fois : le tas de la libc grandit par paliers. */
public class Tasnatif {
    public static void main(String[] a) throws Exception {
        Field f = Class.forName("sun.misc.Unsafe").getDeclaredField("theUnsafe"); f.setAccessible(true);
        final sun.misc.Unsafe u = (sun.misc.Unsafe) f.get(null);
        final int[] fautes = new int[4];
        for (int tour = 0; tour < 2; tour++) {
            Thread[] t = new Thread[4];
            for (int k = 0; k < 4; k++) { final int n = k; (t[k] = new Thread(() -> {
                long[] p = new long[12000]; java.util.Random r = new java.util.Random(n);
                for (int i = 0; i < p.length; i++) { int l = 16 + r.nextInt(17000); p[i] = u.allocateMemory(l); u.putLong(p[i], i * 31L + n); u.putByte(p[i] + l - 1, (byte) i); }
                for (int i = 0; i < p.length; i++) { if (u.getLong(p[i]) != i * 31L + n) fautes[n]++; u.freeMemory(p[i]); }
            })).start(); }
            for (Thread x : t) x.join();
        }
        System.out.println("tas natif : " + (fautes[0] + fautes[1] + fautes[2] + fautes[3]) + " fautes");
    }
}
