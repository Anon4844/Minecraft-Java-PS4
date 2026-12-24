import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;

/* Threads qui allouent pendant que le ramasse-miettes tourne : vérifie la
 * suspension des threads et l'intégrité des objets. */
public class Threads {
    public static void main(String[] a) throws Exception {
        final AtomicInteger erreurs = new AtomicInteger();
        final AtomicBoolean fin = new AtomicBoolean();
        ExecutorService ex = Executors.newFixedThreadPool(4);
        List<Future<Long>> fs = new ArrayList<Future<Long>>();
        for (int t = 0; t < 4; t++) {
            final int id = t;
            fs.add(ex.submit(new Callable<Long>() {
                public Long call() {
                    long s = 0;
                    Map<Integer, int[]> m = new HashMap<Integer, int[]>();
                    for (int i = 0; i < 40000; i++) {
                        int[] v = new int[16 + (i & 63)];
                        Arrays.fill(v, id * 1000003 + i);
                        m.put(i % 500, v);
                        int[] w = m.get((i * 7) % 500);
                        if (w != null) for (int x : w) if (x != w[0]) erreurs.incrementAndGet();
                        s += v[v.length - 1];
                    }
                    return s;
                }
            }));
        }
        Thread gc = new Thread() { public void run() {
            int n = 0;
            while (!fin.get()) { System.gc(); n++; try { sleep(20); } catch (InterruptedException e) { return; } }
            System.out.println("gc explicites > 0 : " + (n > 0));
        } };
        gc.start();
        long total = 0;
        for (Future<Long> f : fs) total += f.get();
        fin.set(true); gc.join(); ex.shutdown();
        System.out.println("somme " + total + " erreurs " + erreurs.get());
        long t0 = System.nanoTime(); Thread.sleep(200);
        long ms = (System.nanoTime() - t0) / 1000000;
        System.out.println("sleep 200 ms correct : " + (ms >= 190 && ms < 400));
    }
}
