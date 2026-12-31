#!/usr/bin/env bash
# Réserves de fils de Java adaptées à la PS4 (environ 86 fils au plus) : build/lanceur_jars/ps4-fils{17,21,25}.jar, donnés à Java par --patch-module.
# Le code de départ est celui du JDK employé (src.zip) ; des retouches, et la construction s'arrête si l'une d'elles ne s'applique pas :
#  1. les fils de base d'une réserve s'arrêtent après 20 s sans travail, sauf le dernier (certains mods reconnaissent leur unique fil) ;
#  2. un fil arrêté ainsi n'est pas remplacé d'office, il revient à la prochaine tâche ;
#  4. ForkJoinPool : fil refusé alors que la réserve en a d'autres, on continue avec eux ; et repos de 15 s au lieu de 60 ;
#     (Java 25 : une réserve fermée juste après un refus peut, rarement, ne pas se dire finie ; ses tâches, elles, sont faites)
#  3. si le système refuse un fil et que la réserve en a d'autres, la tâche attend son tour au lieu de faire planter le jeu ;
#  5. les fils en plus s'arrêtent après 15 s sans travail au lieu de 60 (IO-Worker du jeu : jusqu'à 28 fils ouverts pour rien).
#  6. surveillance de fichiers : un seul fil pour tous les mods (Homestead en ouvrait 12), et elle marche vraiment, regard toutes les 10 s.
#  7. minuteries (java.util.Timer) : un fil pour toutes au lieu d'un chacune (Timer.java).
#  8. « java.awt.headless » reste vrai quoi que demande un mod : sans bureau, Java cherchait un écran X11 et plus aucune image AWT ne se chargeait (Homestead).
#  9. un seul fil de ménage (Cleaner.create) pour tous les mods.
# 10. avec -Dps4.guetteurs=non (très gros packs, voir coeur.c) : les fils des mods qui guettent un réglage modifié à la main ne partent pas.
#     Seul effet : un fichier de réglages changé pendant la partie n'est relu qu'au lancement suivant.
# 11. Architectury : ses événements ne refont plus toute la recherche de méthode à chaque appel (Ps4Appels.java).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"; mkdir -p "$ROOT/build/lanceur_jars"
for v in 17 21 25; do
    J="$ROOT/tools/jdk$v"; T="$ROOT/build/fils_java/$v"; rm -rf "$T"; mkdir -p "$T/src" "$T/cls"
    F=java/util/concurrent/ThreadPoolExecutor.java
    if [ -f "$J/lib/src.zip" ]; then unzip -p "$J/lib/src.zip" "java.base/$F" > "$T/src/ThreadPoolExecutor.java"; else cp "$ROOT/tools/jdk${v}u-bsd/src/java.base/share/classes/$F" "$T/src/"; fi
    perl -0pi -e '
        $n  = s/boolean timed = allowCoreThreadTimeOut \|\| wc > corePoolSize;/boolean base = !allowCoreThreadTimeOut && wc <= corePoolSize;   \/\/ PS4 : fil de base\n            boolean timed = !base || wc > 1;/;
        $n += s/workQueue\.poll\(keepAliveTime, TimeUnit\.NANOSECONDS\)/workQueue.poll(base ? Math.max(keepAliveTime, 20_000_000_000L) : Math.min(keepAliveTime, 15_000_000_000L), TimeUnit.NANOSECONDS)/;
        $n += s/int min = allowCoreThreadTimeOut \? 0 : corePoolSize;/int min = allowCoreThreadTimeOut ? 0 : Math.min(corePoolSize, 1);   \/\/ PS4 : le dernier reste/;
        $n += s/( +)(t\.start\(\)|container\.start\(t\));\n( +)workerStarted = true;/$1try { $2; }\n$1catch (OutOfMemoryError e) {   \/\/ PS4 : fil refusé, la tâche ira dans la file\n$1    if (core \&\& workerCountOf(ctl.get()) > 1) return false;\n$1    if (!core \&\& firstTask != null \&\& ps4Attendre(firstTask)) return true;\n$1    throw e;\n$1}\n$3workerStarted = true;/;
        $n += s/(\n    private boolean addWorker\()/\n    \/\/ PS4 : fil refusé à une réserve sans file : la tâche attend, dix secondes au plus, qu un de ses fils se libère\n    private boolean ps4Attendre(Runnable tache) {\n        boolean coupe = false;\n        try {\n            for (long fin = System.nanoTime() + 10_000_000_000L; System.nanoTime() < fin \&\& workerCountOf(ctl.get()) > 1 \&\& isRunning(ctl.get()); )\n                try { if (workQueue.offer(tache, 100, TimeUnit.MILLISECONDS)) return true; }\n                catch (InterruptedException e) { coupe = true; }\n            return false;\n        } finally { if (coupe) Thread.currentThread().interrupt(); }\n    }\n$1/;
        die "retouches appliquées : $n sur 5\n" if $n != 5;' "$T/src/ThreadPoolExecutor.java"
    "$J/bin/javac" -nowarn -g:source,lines --patch-module java.base="$T/src" -d "$T/cls" "$T/src/ThreadPoolExecutor.java" 2>&1 | grep -v '^Note' || true
    [ -f "$T/cls/java/util/concurrent/ThreadPoolExecutor.class" ]
    F=java/util/concurrent/ForkJoinPool.java
    if [ -f "$J/lib/src.zip" ]; then unzip -p "$J/lib/src.zip" "java.base/$F" > "$T/src/ForkJoinPool.java"; else cp "$ROOT/tools/jdk${v}u-bsd/src/java.base/share/classes/$F" "$T/src/"; fi
    perl -0pi -e '
        $n  = s/(private boolean createWorker\(\) \{.*?catch \(Throwable rex\) \{\n\s+)ex = rex;/$1if (!(rex instanceof OutOfMemoryError) || getPoolSize() <= 1) ex = rex;   \/\/ PS4 : les autres fils feront le travail/s;
        $n += s/(static final long DEFAULT_KEEPALIVE = )60_000L;/${1}15_000L;/;
        die "ForkJoinPool, retouches appliquées : $n sur 2\n" if $n != 2;' "$T/src/ForkJoinPool.java"
    "$J/bin/javac" -nowarn -g:source,lines --patch-module java.base="$T/src" -d "$T/cls" "$T/src/ForkJoinPool.java" "$T/src/ThreadPoolExecutor.java" 2>&1 | grep -v '^Note' || true
    [ -f "$T/cls/java/util/concurrent/ForkJoinPool.class" ]
    mkdir -p "$T/fs"; for F in LinuxFileSystem PollingWatchService; do unzip -p "$J/lib/src.zip" "java.base/sun/nio/fs/$F.java" > "$T/fs/$F.java"; done
    perl -0pi -e '$n = s/return new LinuxWatchService\(this\);/return new PollingWatchService();   \/\/ PS4 : pas de inotify/; die "LinuxFileSystem : $n sur 1\n" if $n != 1;' "$T/fs/LinuxFileSystem.java"
    perl -0pi -e '
        $n  = s/private final ScheduledExecutorService scheduledExecutor;\s+PollingWatchService\(\) \{.*?\n(\s+)scheduledExecutor = (Executors.*?\}\}\));\n\s+\}/private static final ScheduledExecutorService scheduledExecutor =   \/\/ PS4 : un seul fil pour toutes les surveillances\n        $2;\n\n    PollingWatchService() { }/s;
        $n += s/scheduledExecutor\.shutdown\(\);/;/;
        $n += s/(POLLING_INTERVAL =) \d+;/$1 10;/;
        die "PollingWatchService : $n sur 3\n" if $n != 3;' "$T/fs/PollingWatchService.java"
    "$J/bin/javac" -nowarn -g:source,lines --patch-module java.base="$T/fs" -d "$T/cls" "$T/fs"/*.java 2>&1 | grep -v '^Note' || true
    [ -f "$T/cls/sun/nio/fs/PollingWatchService.class" ] && [ -f "$T/cls/sun/nio/fs/LinuxFileSystem.class" ]
    mkdir -p "$T/mi/java/util"; { cat "$ROOT/ps4/fils_java/Timer.java"; unzip -p "$J/lib/src.zip" java.base/java/util/Timer.java | sed -n '/^class TaskQueue {/,$p'; } > "$T/mi/java/util/Timer.java"; grep -q '^class TaskQueue {' "$T/mi/java/util/Timer.java"
    "$J/bin/javac" -nowarn -g:source,lines --patch-module java.base="$T/mi" -d "$T/cls" "$T/mi/java/util/Timer.java" 2>&1 | grep -v '^Note' || true
    [ -f "$T/cls/java/util/Timer.class" ]
    mkdir -p "$T/pr/java/util"; unzip -p "$J/lib/src.zip" java.base/java/util/Properties.java > "$T/pr/java/util/Properties.java"
    perl -0pi -e '$n = s/(public synchronized Object setProperty\(String key, String value\) \{\n\s+)return put\(key, value\);/${1}return put(key, "java.awt.headless".equals(key) ? "true" : value);   \/\/ PS4 : jamais de bureau/; die "Properties : $n sur 1\n" if $n != 1;' "$T/pr/java/util/Properties.java"
    "$J/bin/javac" -nowarn -g:source,lines --patch-module java.base="$T/pr" -d "$T/cls" "$T/pr/java/util/Properties.java" 2>&1 | grep -v '^Note' || true
    [ -f "$T/cls/java/util/Properties.class" ]
    mkdir -p "$T/th/java/lang/ref"; unzip -p "$J/lib/src.zip" java.base/java/lang/Thread.java > "$T/th/java/lang/Thread.java"; unzip -p "$J/lib/src.zip" java.base/java/lang/ref/Cleaner.java > "$T/th/java/lang/ref/Cleaner.java"
    V=$v perl -0pi -e '
        $n  = s/(\n    public (?:synchronized )?void start\(\) \{\n)/\n    \/\/ PS4 : fil qui guette un fichier de reglages, inutile dans un tres gros pack\n    private boolean ps4Guetteur() {\n        String n = getName();\n        return n != null && (n.contains("atch")) && !n.equals("FileSystemWatcher") && !n.toLowerCase(java.util.Locale.ROOT).contains("dog") && n.toLowerCase(java.util.Locale.ROOT).matches(".*(config|file|watcher).*") && n.toLowerCase(java.util.Locale.ROOT).contains("watch") && "non".equals(System.getProperty("ps4.guetteurs"));\n    }\n$1        if (ps4Guetteur()) return;\n/;
        $n += s/(\n    void start\(ThreadContainer container\) \{\n)/$1        if (ps4Guetteur()) return;\n/ if $ENV{V} > 17;
        my $v = $ENV{V} > 17 ? 2 : 1; die "Thread : $n sur $v\n" if $n != $v;' "$T/th/java/lang/Thread.java"
    perl -0pi -e '$n = s/(public static Cleaner create\(\) \{\n).*?\n    \}/$1        return Commun.UN;   \/\/ PS4 : le même pour tous\n    }\n    private static final class Commun {\n        static final Cleaner UN = new Cleaner();\n        static { UN.impl.start(UN, null); }\n    }/s; die "Cleaner : $n sur 1\n" if $n != 1;' "$T/th/java/lang/ref/Cleaner.java"
    "$J/bin/javac" -nowarn -XDenableSunApiLintControl -g:source,lines --patch-module java.base="$T/th" -d "$T/cls" "$T/th/java/lang/Thread.java" "$T/th/java/lang/ref/Cleaner.java" 2>&1 | grep -E 'error' -A3 || true
    [ -f "$T/cls/java/lang/Thread.class" ] && [ -f "$T/cls/java/lang/ref/Cleaner\$Commun.class" ]
    mkdir -p "$T/ap/java/util" "$T/ap/java/lang"; cp "$ROOT/ps4/fils_java/Ps4Appels.java" "$T/ap/java/util/"; unzip -p "$J/lib/src.zip" java.base/java/lang/ClassLoader.java > "$T/ap/java/lang/ClassLoader.java"
    perl -0pi -e '$n = s/(protected final Class<\?> defineClass\(String name, byte\[\] b, int off, int len,\s+ProtectionDomain protectionDomain\)\s+throws ClassFormatError\s+\{\n)/$1        if (name != null \&\& name.endsWith("architectury.event.EventFactory")) { byte[] n = java.util.Ps4Appels.ps4(b, off, len); if (n != null) { b = n; off = 0; len = n.length; } }   \/\/ PS4\n/; die "ClassLoader : $n sur 1\n" if $n != 1;' "$T/ap/java/lang/ClassLoader.java"
    "$J/bin/javac" -nowarn -g:source,lines --patch-module java.base="$T/ap" -d "$T/cls" "$T/ap/java/util/Ps4Appels.java" "$T/ap/java/lang/ClassLoader.java" 2>&1 | grep -E 'error' -A3 || true
    [ -f "$T/cls/java/util/Ps4Appels.class" ] && [ -f "$T/cls/java/lang/ClassLoader.class" ]
    "$J/bin/jar" --create --file "$ROOT/build/lanceur_jars/ps4-fils$v.jar" -C "$T/cls" .
    echo "Java $v : $(stat -c %s "$ROOT/build/lanceur_jars/ps4-fils$v.jar") octets"
done
touch "$ROOT/ps4/lanceur/fils_java.c"      # les jars y sont inclus : à recompiler
