package profil;
import java.util.*;

/* Échantillonne les fils Java en marche et écrit toutes les 30 s où ils passent leur temps. Usage : Profil CLASSE ARGUMENTS...
 * « processeur » : temps réel de chaque fil, en % d'un coeur (si la machine sait le dire) ; le reste : part des relevés, fil par fil. */
public class Profil {
    static void ajouter(Map<String, Integer> m, String k) { m.merge(k, 1, Integer::sum); }
    static void montrer(String titre, Map<String, Integer> m, int n, int max) {
        StringBuilder b = new StringBuilder("profil: " + titre + "\n");
        m.entrySet().stream().sorted((a, b1) -> b1.getValue() - a.getValue()).limit(max).forEach(e -> b.append("profil:   " + e.getValue() * 100 / n + "% " + e.getKey() + "\n"));
        System.out.print(b);
    }
    static boolean suivi(String f) { return f.startsWith("Render thread") || f.startsWith("Server thread"); }
    static void processeur(Map<Long, Long> avant, long duree) {
        try {
            java.lang.management.ThreadMXBean x = java.lang.management.ManagementFactory.getThreadMXBean();
            Map<String, Integer> m = new HashMap<>();
            for(java.lang.management.ThreadInfo i : x.getThreadInfo(x.getAllThreadIds())) {
                if(i == null) continue;
                long c = x.getThreadCpuTime(i.getThreadId()); Long v = avant.put(i.getThreadId(), c);
                if(c >= 0 && v != null && c - v > duree / 100) m.merge(i.getThreadName(), (int)((c - v) * 100 / duree), Integer::sum);
            }
            montrer("processeur, % d'un coeur", m, 100, 16);
        } catch(Throwable e) { System.out.println("profil: processeur inconnu, " + e); }
    }
    public static void main(String[] a) throws Exception {
        Thread t = new Thread(() -> {
            Map<String, Integer> fils = new HashMap<>(), haut = new HashMap<>(), dedans = new HashMap<>();
            Map<Long, Long> cpu = new HashMap<>();
            int n = 0;
            long debut = System.nanoTime();
            for(;;) {
                try { Thread.sleep(100); } catch(InterruptedException e) { return; }
                for(Map.Entry<Thread, StackTraceElement[]> e : Thread.getAllStackTraces().entrySet()) {
                    StackTraceElement[] p = e.getValue();
                    if(e.getKey() == Thread.currentThread() || p.length == 0) continue;
                    String nom = e.getKey().getName(), court = nom.replaceAll("[0-9]+", "");
                    boolean marche = e.getKey().getState() == Thread.State.RUNNABLE;
                    if(marche) ajouter(fils, nom);
                    if(!marche && !suivi(nom)) continue;
                    ajouter(haut, court + " " + (marche ? "" : "[attend] ") + p[0].getClassName() + "." + p[0].getMethodName());
                    if(!suivi(nom)) continue;
                    Set<String> vu = new HashSet<>();
                    for(StackTraceElement x : p) if(vu.add(x.getClassName() + "." + x.getMethodName())) ajouter(dedans, court + " " + x.getClassName() + "." + x.getMethodName());
                }
                n++;
                long m = System.nanoTime();
                if(m - debut < 30000000000L) continue;
                montrer(n + " releves, fils", fils, n, 16); processeur(cpu, m - debut);
                montrer("en haut de pile", haut, n, 30); montrer("quelque part dans la pile", dedans, n, 110);
                fils.clear(); haut.clear(); dedans.clear(); n = 0; debut = System.nanoTime();
            }
        }, "profil");
        t.setDaemon(true); t.setPriority(Thread.MAX_PRIORITY); t.start();
        Class.forName(a[0]).getMethod("main", String[].class).invoke(null, (Object)Arrays.copyOfRange(a, 1, a.length));
    }
}
