package profil;
import java.util.*;

/* Échantillonne les fils Java en marche et écrit toutes les 20 s où ils passent leur temps. Usage : Profil CLASSE ARGUMENTS... */
public class Profil {
    static void ajouter(Map<String, Integer> m, String k) { m.merge(k, 1, Integer::sum); }
    static void montrer(String titre, Map<String, Integer> m, int n, int max) {
        System.out.println("profil: " + titre);
        m.entrySet().stream().sorted((a, b) -> b.getValue() - a.getValue()).limit(max).forEach(e -> System.out.println("profil:   " + e.getValue() * 100 / n + "% " + e.getKey()));
    }
    public static void main(String[] a) throws Exception {
        Thread t = new Thread(() -> {
            Map<String, Integer> fils = new HashMap<>(), haut = new HashMap<>(), dedans = new HashMap<>();
            int n = 0;
            long fin = System.currentTimeMillis() + 20000;
            for(;;) {
                try { Thread.sleep(50); } catch(InterruptedException e) { return; }
                for(Map.Entry<Thread, StackTraceElement[]> e : Thread.getAllStackTraces().entrySet()) {
                    StackTraceElement[] p = e.getValue();
                    if(e.getKey() == Thread.currentThread() || p.length == 0 || e.getKey().getState() != Thread.State.RUNNABLE) continue;
                    String nom = e.getKey().getName();
                    ajouter(fils, nom); ajouter(haut, nom.replaceAll("[0-9]+", "") + " " + p[0].getClassName() + "." + p[0].getMethodName());
                    Set<String> vu = new HashSet<>();
                    for(StackTraceElement x : p) if(vu.add(x.getClassName() + "." + x.getMethodName())) ajouter(dedans, nom.replaceAll("[0-9]+", "") + " " + x.getClassName() + "." + x.getMethodName());
                }
                n++;
                if(System.currentTimeMillis() < fin) continue;
                montrer(n + " releves, fils", fils, n, 14); montrer("en haut de pile", haut, n, 25); montrer("quelque part dans la pile", dedans, n, 60);
                fils.clear(); haut.clear(); dedans.clear(); n = 0; fin = System.currentTimeMillis() + 20000;
            }
        }, "profil");
        t.setDaemon(true); t.setPriority(Thread.MAX_PRIORITY); t.start();
        Class.forName(a[0]).getMethod("main", String[].class).invoke(null, (Object)Arrays.copyOfRange(a, 1, a.length));
    }
}
