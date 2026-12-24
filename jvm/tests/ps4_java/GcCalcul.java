/* Le ramasse-miettes doit pouvoir suspendre un thread qui calcule sans jamais
 * se bloquer. */
public class GcCalcul {
    static volatile boolean fin;
    static volatile long resultat;
    public static void main(String[] a) throws Exception {
        Thread t = new Thread() { public void run() {
            long h = 1; while (!fin) for (int i = 0; i < 1000; i++) h = h * 31 + i; resultat = h;
        } };
        t.start(); Thread.sleep(100);
        long t0 = System.nanoTime();
        for (int i = 0; i < 20; i++) System.gc();
        long ms = (System.nanoTime() - t0) / 1000000;
        fin = true; t.join();
        System.out.println("20 gc pendant un calcul : ok");
        System.err.println("duree " + ms + " ms");
    }
}
