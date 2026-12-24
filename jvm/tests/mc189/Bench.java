/* Mesure de vitesse : entiers et tableaux, flottants, objets et collections. */
import java.util.*;

public class Bench {
    public static void main(String[] a) {
        long t = System.nanoTime();
        int[] v = new int[4096]; int h = 1;
        for (int r = 0; r < 2000; r++) for (int i = 0; i < v.length; i++) { h = h * 31 + i; v[i] ^= h; }
        System.out.println("entiers " + h); t = lap("entiers", t);
        double d = 0;
        for (int i = 1; i < 5000000; i++) d += Math.sqrt(i) / (i + 0.5);
        System.out.println("flottants " + d); t = lap("flottants", t);
        Map<Integer, String> m = new HashMap<Integer, String>(); long s = 0;
        for (int i = 0; i < 300000; i++) m.put(i, "b" + (i & 255));
        for (String x : m.values()) s += x.hashCode();
        System.out.println("objets " + s); lap("objets", t);
    }
    static long lap(String n, long t) {
        long u = System.nanoTime(); System.err.println(n + " " + (u - t) / 1000000 + " ms"); return u;
    }
}
