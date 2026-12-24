package ps4;

import java.util.*;

/** Diagnostic : Veille "s1,s2,..." Classe args... lance Classe et affiche l'état de tous les threads à ces instants. 
 *  Avec "lent" : sous 15 images/s, relève 20 fois par seconde ce que fait le fil principal, et résume toutes les 10 s. */
public final class Veille {
    private static void lent() throws InterruptedException {
        Map<String, Integer> vus = new HashMap<String, Integer>();
        Thread jeu = null; int images = Gfx.images(), releves = 0, tour = 0, debut = images; long t = System.nanoTime(), bilan = t; boolean lent = false; long vu = t, gele = 0; int gels = 0;
        for (;;) {
            Thread.sleep(50);
            long m = System.nanoTime(), r = m - vu - 50000000L; vu = m;
            if (r > 15000000L) { gele += r / 1000000; gels++; }       // tous les fils arrêtés : ramasse-miettes
            if (m - t > 500000000L) { int i = Gfx.images(); lent = i > 300 && (i - images) * 1e9 / (m - t) < 15; images = i; t = m; }
            if (jeu == null) { for (Thread x : Thread.getAllStackTraces().keySet()) if (x.getName().equals("Client thread")) jeu = x; continue; }
            if (lent) {
                Set<String> f = new LinkedHashSet<String>();
                StackTraceElement[] p = jeu.getStackTrace();
                for (int k = 0; k < p.length; k++) f.add((k == 0 ? "* " : "  ") + p[k].getClassName().replaceAll(".*\\.", "") + '.' + p[k].getMethodName() + (k == 0 ? "" : ":" + p[k].getLineNumber()));
                for (String s : f) { Integer v = vus.get(s); vus.put(s, v == null ? 1 : v + 1); }
                releves++;
            }
            if (m - bilan > 10000000000L) {
                if (releves > 0) {
                    List<Map.Entry<String, Integer>> l = new ArrayList<Map.Entry<String, Integer>>(vus.entrySet());
                    Collections.sort(l, new Comparator<Map.Entry<String, Integer>>() { public int compare(Map.Entry<String, Integer> p, Map.Entry<String, Integer> q) { return q.getValue() - p.getValue(); } });
                    StringBuilder b = new StringBuilder("== lent : " + releves + " releves, " + (images - debut) * 1000000000L / (m - bilan) + " images/s, tout arrete " + gele + " ms en " + gels + " fois\n");
                    for (int k = 0; k < Math.min(45, l.size()); k++) b.append(String.format("%4d %s%n", l.get(k).getValue(), l.get(k).getKey()));
                    System.out.print(b);
                }
                vus.clear(); releves = 0; gele = 0; gels = 0; bilan = m; debut = images;
            }
        }
    }
    public static void main(final String[] a) throws Throwable {
        Thread t = new Thread("veille") {
            public void run() {
                if (a[0].equals("lent")) { try { lent(); } catch (InterruptedException e) { } return; }
                int avant = 0;
                for (String s : a[0].split(",")) {
                    int x = Integer.parseInt(s);
                    try { sleep((x - avant) * 1000L); } catch (InterruptedException e) { return; }
                    avant = x;
                    StringBuilder b = new StringBuilder("== threads a " + x + " s, " + Gfx.images() + " images\n");
                    for (Map.Entry<Thread, StackTraceElement[]> e : getAllStackTraces().entrySet()) {
                        if (e.getKey() == this) continue;
                        b.append(e.getKey().getName()).append(" [").append(e.getKey().getState()).append("]\n");
                        int n = 0;
                        for (StackTraceElement f : e.getValue()) if (n++ < 14) b.append("   ").append(f).append('\n');
                    }
                    System.out.print(b);
                }
            }
        };
        t.setDaemon(true); t.setPriority(Thread.MAX_PRIORITY); t.start();
        try {
            Class.forName(a[1]).getMethod("main", String[].class).invoke(null, (Object) Arrays.copyOfRange(a, 2, a.length));
        } catch (java.lang.reflect.InvocationTargetException e) { throw e.getCause(); }
    }
}
