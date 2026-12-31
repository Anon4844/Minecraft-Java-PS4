package ps4;

import java.io.*;
import java.lang.reflect.*;
import java.net.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;

/**
 * Écran partagé de Minecraft 1.13 et plus : Duo3 CLASSE ARGUMENTS... Le second jeu ne démarre que lorsque le joueur 2 le demande ; il a ses classes,
 * son dossier (joueur2) et entre droit dans le monde du premier, par la boucle locale. Appelé par ps4/lwjgl3/duo.c, sur le fil du jeu.
 * Les noms du jeu changent à chaque version : tout est reconnu à sa forme (types, textes), jamais par une table.
 */
public class Duo3 {
    static int joueur, port;
    static boolean actif;
    static volatile boolean mort;
    static String[] depart;
    private static final String SERVEUR = "net.minecraft.server.MinecraftServer";
    private static Class<?> jeu;
    private static Object mc, ouvert;
    private static Field integre;
    private static Method reseau;
    private static volatile String[] trouves;         // la classe du jeu et celle de l'écran de connexion

    /** L'adresse d'un fichier pour le joueur 2, écrite autrement (/./dossier/nom) : Java garde ouvert un seul exemplaire par adresse, et l'un des
     * deux jeux le fermait pendant que l'autre le lisait (« Stream closed », Forge 1.12.2). */
    private static URL aPart(File f) throws IOException {
        String s = f.toURI().toURL().toString();
        return new URL(s.endsWith("/") || !s.startsWith("file:/") ? s : "file:/." + s.substring(5));
    }
    public static void main(String[] a) throws Throwable {
        actif = true; depart = a; if (System.getProperty("java.version").startsWith("1.8")) ZipADeux.installer(); lancer(Duo3.class.getClassLoader(), a);
    }
    private static void lancer(ClassLoader l, String[] a) throws Throwable {
        toutes().put(l, Duo3.class); toutes().put(Thread.currentThread().getThreadGroup(), Duo3.class);
        if (trouves == null) { Thread t = new Thread(new Runnable() { public void run() { try { chercher(); } catch (Throwable e) { System.out.println("duo: recherche impossible : " + e); } } }, "Duo"); t.setDaemon(true); t.start(); }
        try { Class.forName(a[0], true, l).getMethod("main", String[].class).invoke(null, (Object) Arrays.copyOfRange(a, 1, a.length)); }
        catch (InvocationTargetException t) { throw t.getCause(); }
    }
    static int joueur() { return ailleurs() ? relais("joueur") : joueur; }
    static int actif() { return ailleurs() ? relais("actif") : actif ? 1 : 0; }

    /* ---- Fabric et Forge rechargent nos classes dans leur propre chargeur : cette copie-là ne sait rien. Elle passe la main à celle qui a lancé
     * ce joueur, reconnue au groupe de son fil (les fils créés par un jeu en héritent), sinon de chargeur en chargeur. ---- */
    private static final String CLE = "ps4.duo.classes";
    private static Class<?> vraie;
    @SuppressWarnings("unchecked") private static Map<Object, Class<?>> toutes() {
        synchronized (System.class) {
            Object o = System.getProperties().get(CLE);
            if (o == null) System.getProperties().put(CLE, o = Collections.synchronizedMap(new IdentityHashMap<Object, Class<?>>()));
            return (Map<Object, Class<?>>) o;
        }
    }
    private static boolean ailleurs() {
        if (actif) return false;
        if (vraie == null) {
            Map<Object, Class<?>> t = toutes(); Set<ClassLoader> vus = Collections.newSetFromMap(new IdentityHashMap<ClassLoader, Boolean>()); Deque<ClassLoader> f = new ArrayDeque<>();
            for (ThreadGroup g = Thread.currentThread().getThreadGroup(); vraie == null && g != null; g = g.getParent()) vraie = t.get(g);
            f.add(Duo3.class.getClassLoader());
            while (vraie == null && !f.isEmpty()) {
                ClassLoader l = f.poll(); if (!vus.add(l)) continue;
                vraie = t.get(l);
                if (l.getClass().getClassLoader() != null) f.add(l.getClass().getClassLoader());
                if (l.getParent() != null) f.add(l.getParent());
            }
            if (vraie == null) vraie = Duo3.class;
        }
        return vraie != Duo3.class;
    }
    private static int relais(String nom) {
        try { Method m = vraie.getDeclaredMethod(nom); m.setAccessible(true); return (Integer) m.invoke(null); }
        catch (Throwable t) { echec(t); return 0; }
    }
    static int essai() { return System.getProperty("ps4.manette2") != null ? 1 : 0; }
    static int langue() { String l = System.getProperty("ps4.langue", "en"); return l.length() < 2 ? 0 : l.charAt(0) << 8 | l.charAt(1); }

    /* ---- reconnaître le jeu ---- */
    private static boolean contient(byte[] b, byte[] t) {
        boucle: for (int i = 0; i <= b.length - t.length; i++) { for (int k = 0; k < t.length; k++) if (b[i + k] != t[k]) continue boucle; return true; }
        return false;
    }
    private static byte[] lire(InputStream i) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream(); byte[] t = new byte[16384];
        for (int k; (k = i.read(t)) > 0; ) o.write(t, 0, k);
        i.close(); return o.toByteArray();
    }
    /** Dans le jar d'origine, d'après deux textes du journal du jeu ; gardé dans un fichier, car il faut lire huit mille classes. */
    private static void chercher() throws Exception {
        for (String s : System.getProperty("java.class.path").split(":")) {
            File f = new File(s); if (!s.contains("/com/mojang/minecraft/") || !f.isFile()) continue;
            File g = new File(System.getProperty("user.dir"), "ps4_duo.txt"); String cle = f.getName() + " " + f.length();
            if (g.isFile()) { String[] v = new String(Files.readAllBytes(g.toPath()), "UTF-8").split("\n"); if (v.length == 3 && v[0].equals(cle)) { trouves = new String[] { v[1], v[2] }; return; } }
            byte[] a = "Setting user: ".getBytes("UTF-8"), b = "Connecting to {}, {}".getBytes("UTF-8"); String[] r = { "", "" };
            try (ZipFile z = new ZipFile(f)) {
                for (Enumeration<? extends ZipEntry> e = z.entries(); e.hasMoreElements() && (r[0].isEmpty() || r[1].isEmpty()); ) {
                    ZipEntry x = e.nextElement(); String n = x.getName();
                    if (!n.endsWith(".class") || n.contains("$") || n.contains("/") && !n.startsWith("net/minecraft/client/")) continue;
                    byte[] c = lire(z.getInputStream(x)); n = n.substring(0, n.length() - 6).replace('/', '.');
                    if (contient(c, a)) r[0] = n;
                    if (contient(c, b)) r[1] = n;
                }
            }
            trouves = r; System.out.println("duo: jeu " + r[0] + ", connexion " + r[1]);
            Files.write(g.toPath(), (cle + "\n" + r[0] + "\n" + r[1]).getBytes("UTF-8")); return;
        }
    }
    private static Class<?> classe(int n, String... noms) {
        ClassLoader l = Thread.currentThread().getContextClassLoader();
        for (String s : noms) try { return Class.forName(s, false, l); } catch (ClassNotFoundException e) { }
        String[] t = trouves; if (t == null || t[n].isEmpty()) return null;
        try { return Class.forName(t[n], false, l); } catch (ClassNotFoundException e) { return null; }
    }
    private static Object instance() throws Exception {
        if (jeu == null && (jeu = classe(0, "net.minecraft.class_310", "net.minecraft.client.Minecraft")) == null) return null;
        if (mc == null) for (Field f : jeu.getDeclaredFields()) if (Modifier.isStatic(f.getModifiers()) && f.getType() == jeu) { f.setAccessible(true); mc = f.get(null); }
        return mc;
    }
    private static Object serveur() throws Exception {
        if (instance() == null) return null;
        if (integre == null) {
            for (Field f : jeu.getDeclaredFields()) { Class<?> p = f.getType().getSuperclass(); if (p != null && p.getName().equals(SERVEUR)) { f.setAccessible(true); integre = f; } }
            if (integre == null) throw new Exception("serveur du jeu introuvable");
            for (Method m : integre.getType().getSuperclass().getDeclaredMethods())
                if (m.getParameterTypes().length == 0 && !m.getReturnType().isPrimitive() && !Modifier.isStatic(m.getModifiers()) && entree(m.getReturnType()) != null) { m.setAccessible(true); reseau = m; }
            if (reseau == null) throw new Exception("reseau du jeu introuvable");
        }
        return integre.get(mc);
    }
    private static Method entree(Class<?> c) {
        if (c.getName().startsWith("java.")) return null;
        for (Method m : c.getDeclaredMethods()) { Class<?>[] p = m.getParameterTypes(); if (p.length == 2 && p[0] == InetAddress.class && p[1] == int.class && m.getReturnType() == void.class) { m.setAccessible(true); return m; } }
        return null;
    }
    /** 0 : pas de monde ; sinon le nombre de joueurs reliés ; -1 : le jeu du second est tombé. */
    static int monde() {
        if (ailleurs()) return relais("monde");
        if (mort) { systeme(null); return -1; }
        try {
            Object s = serveur(); if (s == null) return 0;
            Object r = reseau.invoke(s); int n = 0; if (r == null) return 0;
            for (Field f : r.getClass().getDeclaredFields()) if (List.class.isAssignableFrom(f.getType())) {
                f.setAccessible(true); List<?> l = (List<?>) f.get(r);
                synchronized (l) { if (!l.isEmpty() && !(l.get(0) instanceof java.util.concurrent.Future)) n = Math.max(n, l.size()); }
            }
            if (n > 1) systeme(null);
            return n;
        } catch (Throwable t) { echec(t); return 0; }
    }
    private static boolean dit;
    private static void echec(Throwable t) { if (!dit) { dit = true; System.out.println("duo: rattachement impossible : " + t); t.printStackTrace(); } }

    /** Le serveur du jeu demande un compte vérifié à qui vient du réseau. Le jeu allume ce réglage en premier à l'ouverture d'un monde : on retrouve la même fonction, pour l'éteindre. */
    private static void sansVerification(Object s) throws Exception {
        Class<?> c = integre.getType(); byte[] b = lire(c.getClassLoader().getResourceAsStream(c.getName().replace('.', '/') + ".class"));
        DataInputStream d = new DataInputStream(new ByteArrayInputStream(b)); d.readLong(); int n = d.readUnsignedShort();
        Object[] v = new Object[n]; int[][] p = new int[n][];
        for (int i = 1; i < n; i++) { int t = d.readUnsignedByte(); switch (t) {
            case 1: v[i] = d.readUTF(); break; case 3: case 4: d.readInt(); break; case 5: case 6: d.readLong(); i++; break;
            case 7: case 8: case 16: case 19: case 20: d.readUnsignedShort(); break; case 15: d.readUnsignedByte(); d.readUnsignedShort(); break;
            default: p[i] = new int[] { t, d.readUnsignedShort(), d.readUnsignedShort() }; } }
        for (int i = b.length - d.available(); i + 3 < b.length; i++) if (b[i] == 4 && (b[i + 1] & 255) == 0xB6) {       // iconst_1, invokevirtual
            int k = (b[i + 2] & 255) << 8 | b[i + 3] & 255; if (k == 0 || k >= n || p[k] == null || p[k][0] != 10) continue;
            int[] q = p[p[k][2]]; if (q == null || q[0] != 12 || !"(Z)V".equals(v[q[2]])) continue;
            for (Class<?> x = c; x != null; x = x.getSuperclass()) try { Method m = x.getDeclaredMethod((String) v[q[1]], boolean.class); m.setAccessible(true); m.invoke(s, false); return; } catch (NoSuchMethodException e) { }
        }
        throw new Exception("verification des comptes introuvable");
    }
    private static boolean ouvrirMonde() throws Exception {
        Object s = serveur(); if (s == null) return false;
        if (ouvert == s) return true;
        sansVerification(s);
        Object r = reseau.invoke(s); Method m = entree(r.getClass()); InetAddress ici = InetAddress.getByAddress(new byte[] { 127, 0, 0, 1 });
        int q = 0;
        for (int p = 25570; p < 25580 && q == 0; p++) try { m.invoke(r, ici, p); q = p; } catch (InvocationTargetException x) { System.out.println("duo: port " + p + " : " + x.getCause()); }
        if (q == 0) return false;
        int n = 0;          // un monde publié continue quand le joueur 1 ouvre un menu
        for (Field f : integre.getType().getDeclaredFields()) if (f.getType() == int.class && !Modifier.isStatic(f.getModifiers())) { f.setAccessible(true); if (f.getInt(s) == -1) { f.setInt(s, q); n++; } }
        port = q; ouvert = s; System.out.println("duo: monde ouvert, port " + q + ", " + n + " champ publie"); return true;
    }

    /* ---- le second jeu ---- */
    private static void copier(File de, File vers) throws IOException {
        File[] l = de.listFiles(); if (l == null) return;
        vers.mkdirs();
        for (File f : l) { File g = new File(vers, f.getName()); if (f.isDirectory()) copier(f, g); else if (g.length() != f.length()) Files.copy(f.toPath(), g.toPath(), StandardCopyOption.REPLACE_EXISTING); }
    }
    private static void preparer(File de, File vers) throws IOException {
        vers.mkdirs(); copier(new File(de, "mods"), new File(vers, "mods"));
        if (!new File(vers, "config").exists()) copier(new File(de, "config"), new File(vers, "config"));
        File o = new File(vers, "options.txt"), p = new File(de, "options.txt");
        if (o.exists() || !p.exists()) return;
        List<String> n = new ArrayList<>();
        for (String s : Files.readAllLines(p.toPath())) if (!s.startsWith("renderDistance:") && !s.startsWith("simulationDistance:")) n.add(s);
        n.add("renderDistance:6"); Files.write(o.toPath(), n);
    }
    /** Java refuse qu'une bibliothèque serve à deux chargeurs ; les nôtres sont dans le programme : on oublie qu'elles sont prises. */
    private static void bibliotheques() throws Exception {
        try { Field f = ClassLoader.class.getDeclaredField("loadedLibraryNames"); f.setAccessible(true); ((Collection<?>) f.get(null)).clear(); }
        catch (NoSuchFieldException e) { Field f = Class.forName("jdk.internal.loader.NativeLibraries").getDeclaredField("loadedLibraryNames"); f.setAccessible(true); ((Collection<?>) f.get(null)).clear(); }
    }
    /** Forge 1.13 à 1.16.5 cherche ses pièces par le chargeur du système, celui du joueur 1. Il est prêté au second jeu le temps qu'il se charge. */
    private static ClassLoader prete;
    /** Forge pose son lecteur d'adresses « modjar: », ce que Java permet une fois, et le second effaçait celui du premier : le monde tombait.
     * Chaque joueur retrouve ici le sien. */
    @SuppressWarnings("unchecked") private static void lecteurs() throws Exception {
        final String genre = "modjar";
        try { new URL(genre + "://forge/a"); } catch (MalformedURLException e) { return; }
        final Field f = URL.class.getDeclaredField("factory"); f.setAccessible(true); f.set(null, null);
        Field h = URL.class.getDeclaredField("handlers"); h.setAccessible(true);
        Hashtable<String, URLStreamHandler> t = new Hashtable<String, URLStreamHandler>() {
            private URLStreamHandler second;
            @Override public synchronized void clear() { }
            @Override public synchronized URLStreamHandler get(Object k) {
                if (!genre.equals(k) || !ZipADeux.deux()) return super.get(k);
                try { URLStreamHandlerFactory a = (URLStreamHandlerFactory) f.get(null); if (second == null && a != null) second = a.createURLStreamHandler(genre); } catch (IllegalAccessException e) { }
                return second != null ? second : super.get(k);
            }
        };
        t.putAll((Hashtable<String, URLStreamHandler>) h.get(null)); h.set(null, t);
    }
    private static synchronized void systeme(ClassLoader l) {
        if (!System.getProperty("java.version").startsWith("1.8")) return;
        try {
            Field f = ClassLoader.class.getDeclaredField("scl"); f.setAccessible(true);
            if (l != null) { if (prete == null) prete = ClassLoader.getSystemClassLoader(); f.set(null, l); }
            if (l != null) lecteurs();
            if (l == null && prete != null) { f.set(null, prete); prete = null; }
        } catch (Exception e) { System.out.println("duo: chargeur du systeme : " + e); }
    }
    static int ouvrir() {
        if (ailleurs()) return relais("ouvrir");
        try {
            if (!ouvrirMonde()) return 0;
            String nom = System.getProperty("ps4.joueur2", "Joueur2"); final List<String> b = new ArrayList<>();
            for (int i = 0; i < depart.length; i++) {
                String s = depart[i];
                if (s.startsWith("--quickPlay")) { i++; continue; }
                b.add(s); if (i + 1 >= depart.length) break;
                if (s.equals("--gameDir")) { File d = new File(depart[++i]), j = new File(d, "joueur2"); preparer(d, j); b.add(j.getPath()); }
                else if (s.equals("--width")) b.add(String.valueOf(Integer.parseInt(depart[++i]) / 2));
                else if (s.equals("--username")) { b.add(nom); i++; }
                else if (s.equals("--accessToken")) { b.add("0"); i++; }       // le compte est celui du joueur 1
                else if (s.equals("--uuid")) { b.add(UUID.nameUUIDFromBytes(("OfflinePlayer:" + nom).getBytes("UTF-8")).toString().replace("-", "")); i++; }
            }
            System.setProperty("ps4.duo.port", String.valueOf(port));      // il entrera par attendre()
            List<URL> u = new ArrayList<>();
            for (String s : System.getProperty("java.class.path").split(":")) if (!s.isEmpty()) u.add(aPart(new File(s)));
            final ClassLoader deux = new URLClassLoader(u.toArray(new URL[0]), Duo3.class.getClassLoader().getParent());
            bibliotheques();
            Class<?> c = Class.forName("ps4.Duo3", true, deux);
            for (Object[] v : new Object[][] { { "joueur", 1 }, { "actif", true }, { "port", port }, { "trouves", trouves } }) { Field f = c.getDeclaredField((String) v[0]); f.setAccessible(true); f.set(null, v[1]); }
            final Method l = c.getDeclaredMethod("lancer", ClassLoader.class, String[].class); l.setAccessible(true);
            Thread t = new Thread(new ThreadGroup("Joueur 2"), new Runnable() { public void run() {
                try { l.invoke(null, deux, b.toArray(new String[0])); System.out.println("duo: le jeu du joueur 2 est fini"); } catch (Throwable e) { System.out.println("duo: le jeu du joueur 2 s'est arrete"); e.printStackTrace(); }
                mort = true;
            } }, "Joueur 2", 8 << 20);
            systeme(deux); t.setContextClassLoader(deux); t.start(); System.out.println("duo: le jeu du joueur 2 demarre"); return 1;
        } catch (Throwable t) { System.out.println("duo: le second jeu ne part pas : " + t); t.printStackTrace(); return 0; }
    }
    private static List<Field> voiles; private static int tours, libre;
    /** « --server » et « --quickPlayMultiplayer » entrent dans le monde avant la fin du chargement et les blocs manquent. Le voile de chargement est un objet
     *  abstrait que le jeu tient pendant ce temps, puis oublie ; sans voile (1.13), quelques images suffisent. 1 : plus rien à attendre. */
    static int attendre() {
        if (ailleurs()) return relais("attendre");
        try {
            Object m = instance(); if (m == null) return 0;
            if (voiles == null) { voiles = new ArrayList<>();
                for (Field f : jeu.getDeclaredFields()) if (!Modifier.isStatic(f.getModifiers()) && !f.getType().isPrimitive() && !f.getType().isInterface() && !f.getType().getName().startsWith("java.") && Modifier.isAbstract(f.getType().getModifiers())) { f.setAccessible(true); if (f.get(m) != null) voiles.add(f); } }
            tours++;
            boolean parti = false; for (Field f : voiles) if (f.get(m) == null) parti = true;
            if (parti || tours > 40 && voiles.size() < 2) libre++;
            if (libre < 4) return 0;
            System.out.println("duo: le joueur 2 a fini de charger"); revenir(); return 1;
        } catch (Throwable t) { echec(t); return 1; }
    }
    /** Du premier : le monde a pu changer. Du second (sur son fil) : il y retourne. */
    static int revenir() {
        if (ailleurs()) return relais("revenir");
        try {
            if (joueur == 0) { if (!ouvrirMonde()) return 0; System.setProperty("ps4.duo.port", String.valueOf(port)); return 1; }
            Object m = instance(); Class<?> c = classe(1, "net.minecraft.class_412", "net.minecraft.client.gui.screens.ConnectScreen", "net.minecraft.client.gui.screen.ConnectingScreen"); if (m == null || c == null) return 0;
            port = Integer.parseInt(System.getProperty("ps4.duo.port", String.valueOf(port)));
            Class<?> ecran = c.getSuperclass(); Object vu = null; Method montrer = null;
            for (Field f : jeu.getDeclaredFields()) if (f.getType() == ecran && !Modifier.isStatic(f.getModifiers())) { f.setAccessible(true); vu = f.get(m); break; }
            for (Constructor<?> k : c.getDeclaredConstructors()) { Class<?>[] p = k.getParameterTypes(); if (p.length == 4 && p[0] == ecran && p[1] == jeu && p[2] == String.class && p[3] == int.class) {
                for (Method x : jeu.getDeclaredMethods()) if (x.getParameterTypes().length == 1 && x.getParameterTypes()[0] == ecran && x.getReturnType() == void.class) montrer = x;
                k.setAccessible(true); montrer.setAccessible(true); montrer.invoke(m, k.newInstance(vu, m, "127.0.0.1", port)); return 1; } }
            for (Method x : c.getDeclaredMethods()) { Class<?>[] p = x.getParameterTypes(); if (!Modifier.isStatic(x.getModifiers()) || p.length < 4 || p[0] != ecran || p[1] != jeu) continue;
                Object[] v = new Object[p.length]; v[0] = vu; v[1] = m;
                Constructor<?> k = p[2].getDeclaredConstructor(String.class, int.class); k.setAccessible(true); v[2] = k.newInstance("127.0.0.1", port);
                for (Constructor<?> q : p[3].getDeclaredConstructors()) { Class<?>[] w = q.getParameterTypes(); if (w.length != 3 || w[0] != String.class || w[1] != String.class) continue;
                    q.setAccessible(true); v[3] = q.newInstance("Joueur 1", "127.0.0.1:" + port, w[2] == boolean.class ? (Object) false : w[2].isEnum() ? w[2].getEnumConstants()[w[2].getEnumConstants().length - 1] : null); }
                for (int i = 4; i < p.length; i++) if (p[i] == boolean.class) v[i] = false;
                x.setAccessible(true); x.invoke(null, v); return 1; }
            return 0;
        } catch (Throwable t) { System.out.println("duo: retour impossible : " + t); t.printStackTrace(); return 0; }
    }
}
