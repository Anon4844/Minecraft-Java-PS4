import java.util.concurrent.atomic.*;
/* Ramasse-miettes sous pression : des threads passent sans cesse par les sections
 * critiques de la VM (chaînes internes, verrous disputés) et s'échangent des objets
 * tout neufs, pendant que la mémoire se remplit. Un objet libéré à tort se voit. */
public class Pression {
    static final class Boite { final int a; final int[] t; final String s; Boite(int a) { this.a = a; t = new int[]{ a, ~a, a * 31 }.clone(); s = ("p" + a % 977 + "x" + a).intern(); }
        boolean bonne() { return t[0] == a && t[1] == ~a && t[2] == a * 31 && s.equals("p" + a % 977 + "x" + a); } }
    static final AtomicReferenceArray<Boite> place = new AtomicReferenceArray<Boite>(256);
    static final AtomicInteger erreurs = new AtomicInteger();
    static final AtomicLong tours = new AtomicLong();
    static final Object verrou = new Object();
    static Boite partagee;
    public static void main(String[] args) throws Exception {
        final long fin = System.currentTimeMillis() + Integer.parseInt(args[0]) * 1000L;
        Thread[] ts = new Thread[8];
        for (int i = 0; i < ts.length; i++) {
            final int n = i;
            ts[i] = new Thread() { public void run() {
                int x = n * 1000003;
                long k = 0;
                if (n < 6) {        /* objets connus du seul code natif pendant un instant */
                    while (System.currentTimeMillis() < fin) for (int j = 0; j < 2000; j++) {
                        int v = (int) k++ ^ x;
                        int[] a = { v, ~v };
                        int[] b = a.clone(); a = null; b = b.clone(); b = b.clone(); b = b.clone();
                        if (b.length != 2 || b[0] != v || b[1] != ~v) erreurs.incrementAndGet();
                    }
                }
                while (System.currentTimeMillis() < fin) {
                    for (int j = 0; j < 50; j++) {
                        x = x * 1103515245 + 12345 + n;
                        Boite b = place.getAndSet((x >>> 8) & 255, new Boite(x & 0xFFFFFF));
                        Object[] r = new Object[4]; r[x & 3] = b;       /* contrôle de type comme dans le jeu */
                        if (b != null && !b.bonne()) erreurs.incrementAndGet();
                        synchronized (verrou) { Boite c = partagee; partagee = new Boite(j); if (c != null && !c.bonne()) erreurs.incrementAndGet(); }
                        k++;
                    }
                }
                tours.addAndGet(k);
            } };
            ts[i].start();
        }
        /* ramasse-miettes en continu : chaque passage suspend les huit threads n'importe où */
        long gc = 0;
        while (System.currentTimeMillis() < fin) { System.gc(); gc++; Thread.sleep(1); }
        for (Thread t : ts) t.join();
        System.out.println("pression: tours " + tours + ", erreurs " + erreurs + ", gc " + gc);
    }
}
