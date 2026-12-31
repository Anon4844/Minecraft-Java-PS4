package java.util;

import java.util.concurrent.*;

/* PS4 : mêmes promesses que java.util.Timer d'OpenJDK (tâches d'une minuterie l'une après l'autre, dans l'ordre), sans un fil par minuterie :
 * un seul fil surveille l'heure pour toutes, et des fils prêtés exécutent les tâches puis s'arrêtent. Distant Horizons en ouvrait huit à lui seul.
 * TaskQueue, à la suite, est celle d'OpenJDK, ajoutée par construire.sh. Licence GPL-2.0 avec exception Classpath, comme OpenJDK. */
public class Timer {
    private static final class Commun {
        static final ThreadGroup GROUPE = groupe();
        static ThreadGroup groupe() { ThreadGroup g = Thread.currentThread().getThreadGroup(); while (g.getParent() != null && !g.getName().equals("main")) g = g.getParent(); return g; }
        static Thread fil(Runnable r, String nom) { Thread t = new Thread(GROUPE, r, nom); t.setDaemon(true); return t; }
        static final ScheduledThreadPoolExecutor HEURE = new ScheduledThreadPoolExecutor(1, r -> fil(r, "Minuteries"));
        static final ThreadPoolExecutor PRETES = new ThreadPoolExecutor(0, 64, 10, TimeUnit.SECONDS, new SynchronousQueue<>(), r -> fil(r, "Minuterie"));
        static { HEURE.setRemoveOnCancelPolicy(true); }
    }
    private static final java.util.concurrent.atomic.AtomicInteger numero = new java.util.concurrent.atomic.AtomicInteger();
    private final TaskQueue queue = new TaskQueue();
    private final String nom;
    private final ClassLoader classes = Thread.currentThread().getContextClassLoader();
    private boolean annulee, enCours;            // sous le verrou de queue
    private ScheduledFuture<?> reveil; private long heureReveil;

    public Timer() { this("Timer-" + numero.getAndIncrement()); }
    public Timer(boolean isDaemon) { this("Timer-" + numero.getAndIncrement(), isDaemon); }
    public Timer(String name) { this(name, false); }
    public Timer(String name, boolean isDaemon) { nom = Objects.requireNonNull(name); }

    public void schedule(TimerTask task, long delay) {
        if (delay < 0) throw new IllegalArgumentException("Negative delay.");
        sched(task, System.currentTimeMillis() + delay, 0);
    }
    public void schedule(TimerTask task, Date time) { sched(task, time.getTime(), 0); }
    public void schedule(TimerTask task, long delay, long period) {
        if (delay < 0) throw new IllegalArgumentException("Negative delay.");
        if (period <= 0) throw new IllegalArgumentException("Non-positive period.");
        sched(task, System.currentTimeMillis() + delay, -period);
    }
    public void schedule(TimerTask task, Date firstTime, long period) {
        if (period <= 0) throw new IllegalArgumentException("Non-positive period.");
        sched(task, firstTime.getTime(), -period);
    }
    public void scheduleAtFixedRate(TimerTask task, long delay, long period) {
        if (delay < 0) throw new IllegalArgumentException("Negative delay.");
        if (period <= 0) throw new IllegalArgumentException("Non-positive period.");
        sched(task, System.currentTimeMillis() + delay, period);
    }
    public void scheduleAtFixedRate(TimerTask task, Date firstTime, long period) {
        if (period <= 0) throw new IllegalArgumentException("Non-positive period.");
        sched(task, firstTime.getTime(), period);
    }
    private void sched(TimerTask task, long time, long period) {
        if (time < 0) throw new IllegalArgumentException("Illegal execution time.");
        if (Math.abs(period) > (Long.MAX_VALUE >> 1)) period >>= 1;
        synchronized (queue) {
            if (annulee) throw new IllegalStateException("Timer already cancelled.");
            synchronized (task.lock) {
                if (task.state != TimerTask.VIRGIN) throw new IllegalStateException("Task already scheduled or cancelled");
                task.nextExecutionTime = time; task.period = period; task.state = TimerTask.SCHEDULED;
            }
            queue.add(task);
            if (queue.getMin() == task) armer(0);
        }
    }
    /** Demande un réveil pour la première tâche ; verrou de queue tenu. */
    private void armer(long auMoins) {
        if (annulee || enCours || queue.isEmpty()) return;
        long quand = queue.getMin().nextExecutionTime, attente = Math.max(auMoins, quand - System.currentTimeMillis());
        if (reveil != null && !reveil.isDone()) { if (heureReveil <= quand && auMoins == 0) return; reveil.cancel(false); }
        heureReveil = quand; reveil = Commun.HEURE.schedule(this::reveiller, attente, TimeUnit.MILLISECONDS);
    }
    private void reveiller() {
        synchronized (queue) {
            reveil = null;
            if (annulee || enCours || queue.isEmpty()) return;
            if (queue.getMin().nextExecutionTime > System.currentTimeMillis()) { armer(0); return; }
            enCours = true;
        }
        try { Commun.PRETES.execute(this::jouer); }
        catch (RejectedExecutionException | OutOfMemoryError e) { synchronized (queue) { enCours = false; armer(100); } }     // aucun fil libre : on retente
    }
    /** Joue toutes les tâches dues, l'une après l'autre. */
    private void jouer() {
        Thread moi = Thread.currentThread(); boolean fini = false;
        moi.setName(nom); moi.setContextClassLoader(classes);
        try {
            while (true) {
                TimerTask task;
                synchronized (queue) {
                    if (annulee || queue.isEmpty()) break;
                    task = queue.getMin();
                    synchronized (task.lock) {
                        if (task.state == TimerTask.CANCELLED) { queue.removeMin(); continue; }
                        long maintenant = System.currentTimeMillis(), prevue = task.nextExecutionTime;
                        if (prevue > maintenant) break;
                        if (task.period == 0) { queue.removeMin(); task.state = TimerTask.EXECUTED; }
                        else queue.rescheduleMin(task.period < 0 ? maintenant - task.period : prevue + task.period);
                    }
                }
                task.run();
            }
            fini = true;
        } finally {      // une tâche qui échoue arrête sa minuterie, comme dans OpenJDK
            synchronized (queue) { enCours = false; if (fini) armer(0); else { annulee = true; queue.clear(); } }
            Thread.interrupted(); moi.setContextClassLoader(null); moi.setName("Minuterie");
        }
    }
    public void cancel() {
        synchronized (queue) { annulee = true; queue.clear(); if (reveil != null) { reveil.cancel(false); reveil = null; } }
    }
    public int purge() {
        int result = 0;
        synchronized (queue) {
            for (int i = queue.size(); i > 0; i--) if (queue.get(i).state == TimerTask.CANCELLED) { queue.quickRemove(i); result++; }
            if (result != 0) queue.heapify();
        }
        return result;
    }
}

