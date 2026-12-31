package org.lwjgl.opengl;

import java.lang.reflect.*;
import java.net.InetAddress;

/**
 * Écran partagé, comme sur Bedrock : deux Minecraft dans la même machine Java, chacun dans son chargeur de classes (ps4.Duo),
 * donc avec sa propre copie de cette classe. Le joueur 1 joue seul, en plein écran. Une fois son monde chargé, le joueur 2
 * appuie sur OPTIONS (Start) : le monde s'ouvre, l'écran se partage et le second jeu, déjà chargé et endormi, y entre sans menu.
 */
public final class Partage {
    /** 0 : seul, ou à gauche ; 1 : à droite. */
    public static int joueur;
    public static boolean duo;
    /** Joueur 2 : son jeu tourne sans se montrer. */
    static boolean cache;
    /** Port du monde à rejoindre ; présent tant que le joueur 2 n'y est pas entré. */
    private static final String PORT = "ps4.duo.port";
    private static native void nDuo();
    private static native void nParti(int joueur);
    private static native void nDormir();
    private static native void nReveiller();
    private static native int nEtat();
    private static native int nCompte(int op);

    /** Appelé par ps4.Duo avant le départ du jeu, une fois par chargeur de classes. */
    public static void choisir(int j) throws Exception {
        joueur = j; duo = true; cache = j == 1;
        // Java refuse qu'une bibliothèque serve à deux chargeurs ; la nôtre est dans le programme et n'a pas d'état propre à l'un d'eux
        Field f = ClassLoader.class.getDeclaredField("loadedLibraryNames"); f.setAccessible(true);
        ((java.util.Vector<?>) f.get(null)).remove("lwjgl64");
        System.loadLibrary("lwjgl64");
        if (j == 0) nDuo();
    }
    public static void parti() { nParti(joueur); }

    /* ---- noms du jeu : ceux de chaque version (relevés par tests/duo/noms.py), ou ceux, toujours les mêmes, que donne Forge ---- */
    /** Minecraft, GuiScreen, GuiMainMenu, GuiDisconnected, GuiConnecting ; puis les méthodes ; puis les champs. */
    private static final String[] NOMS = {
        "1.7.10 bao bdw bee bdf bcx B H a aj d ai a a f n m r", "1.8.9 ave axu aya axh awz A G a ar d aq a a f m o q", "1.9.4 bcd bez bfg ben beg z F a an d am a a f m o r",
        "1.10.2 bcx bft bga bfh bfa z F a an d am a a f m o r", "1.12.2 bib blk blr bky bkr z F a ao d an a a f m o q" };
    private static Class<?> jeu, ecran, accueil, coupe, connexion;
    private static Method mc, serveur, tourne, licence, afficher;
    private static Method annoncer, reseauDe, entrer;
    private static Field monde, vu, bandeau, commun;
    private static int images;
    private static boolean pret, rate;
    private static long suite;

    private static Class<?> classe(String a, String b) throws ClassNotFoundException {
        ClassLoader l = Thread.currentThread().getContextClassLoader();
        try { return Class.forName(b, false, l); } catch (ClassNotFoundException e) { return Class.forName(a, false, l); }
    }
    private static Method methode(Class<?> c, String a, String b, Class<?>... t) throws NoSuchMethodException {
        Method m;
        try { m = c.getMethod(b, t); } catch (NoSuchMethodException e) { m = c.getMethod(a, t); }
        m.setAccessible(true); return m;
    }
    private static Field champ(Class<?> c, String a, String b) throws NoSuchFieldException {
        Field f;
        try { f = c.getDeclaredField(b); } catch (NoSuchFieldException e) { f = c.getDeclaredField(a); }
        f.setAccessible(true); return f;
    }
    private static void preparer() throws Exception {
        String mcv = System.getProperty("ps4.duo.mc", "1.8.9"); String[] n = null;
        for (String l : NOMS) if (l.startsWith(mcv + " ")) n = l.split(" ");
        if (n == null) throw new Exception("version inconnue " + mcv);
        jeu = classe(n[1], "net.minecraft.client.Minecraft"); ecran = classe(n[2], "net.minecraft.client.gui.GuiScreen");
        accueil = classe(n[3], "net.minecraft.client.gui.GuiMainMenu"); coupe = classe(n[4], "net.minecraft.client.gui.GuiDisconnected");
        connexion = classe(n[5], "net.minecraft.client.multiplayer.GuiConnecting");
        Class<?> s = classe("net.minecraft.server.MinecraftServer", "net.minecraft.server.MinecraftServer");
        mc = methode(jeu, n[6], "func_71410_x"); serveur = methode(jeu, n[7], "func_71401_C"); afficher = methode(jeu, n[8], "func_147108_a", ecran);
        monde = champ(jeu, n[14], "field_71441_e"); vu = champ(jeu, n[15], "field_71462_r");
        tourne = methode(s, n[9], "func_71200_ad"); licence = methode(s, n[10], "func_71229_d", boolean.class);
        reseauDe = methode(s, n[11], "func_147137_ag"); entrer = methode(reseauDe.getReturnType(), n[12], "func_151265_a", InetAddress.class, int.class);
        commun = champ(serveur.getReturnType(), n[16], "field_71346_p");
        bandeau = champ(jeu, n[17], "field_71456_v"); annoncer = methode(bandeau.getType(), n[13], "func_110326_a", String.class, boolean.class);
        pret = true;
    }

    /** À la fin de chaque image, sur le fil du jeu. */
    static void image() {
        if (!duo || rate) return;
        try {
            if (!pret) preparer();
            Object m = mc.invoke(null);
            if (m == null) return;
            if (joueur == 0) premier(m); else second(m);
        } catch (Throwable t) {
            rate = true; System.out.println("duo: joueur " + (joueur + 1) + ", rattachement impossible : " + t);
            t.printStackTrace();
            if (joueur == 1) nParti(1);
        }
    }

    private static final int[] boutons = new int[5];
    private static int avant = -1, etatAvant;
    private static long entree, annonce;
    private static final boolean essai = System.getProperty("ps4.manette2") != null;
    private static boolean compte;             // choix du compte ouvert
    private static long sorti;                 // instant de sa fermeture
    /** Le joueur 2 vient-il d'appuyer sur OPTIONS ? Son jeu dort : c'est le premier qui lit sa manette. */
    private static boolean demande(long t) {
        if (System.getProperty("ps4.manette2") != null) { if (t - entree < 5000 || avant == 0) return false; avant = 0; return true; }      // essais
        boolean la = Manette.nLire(1, boutons) == 1;
        int b = la ? boutons[0] & Manette.OPTIONS : 0, neufs = avant < 0 ? 0 : b & ~avant;
        if (la && avant < 0) annonce = t + 8000;        // sa manette vient de s'allumer
        avant = la ? b : -1;
        return neufs != 0;
    }
    private static void premier(Object m) throws Exception {
        int etat = nEtat();
        LinuxDisplay.largeur(etat == 2 ? LinuxDisplay.PLEIN / 2 : LinuxDisplay.PLEIN);
        Object s = serveur.invoke(m);
        long t = System.currentTimeMillis();
        if (s == null || monde.get(m) == null) { System.clearProperty(PORT); entree = 0; return; }
        if (!(Boolean) tourne.invoke(s)) return;
        if (etat == 1 && etatAvant == 2) { entree = t; annonce = t + 5000; avant = -1; }       // le joueur 2 vient de sortir : il peut revenir
        etatAvant = etat;
        if (entree == 0) { entree = t; annonce = t + 10000; if (System.getProperty("ps4.manette2") != null) avant = -1; }
        if (commun.getBoolean(s) != (etat == 2)) commun.setBoolean(s, etat == 2);     // à deux, le menu de l'un n'arrête pas le monde
        if (etat >= 2) return;
        if (t < annonce && ++images % 20 == 0)
            annoncer.invoke(bandeau.get(m), Phrases.de(etat == 1 ? Phrases.MANETTE : Phrases.BIENTOT), false);
        if (compte) {                   // la fenêtre du système « choisir un compte » est ouverte
            if (essai && t - sorti > 3000) nCompte(3);
            if (nCompte(2) == 0) return;
            compte = false; avant = -1; sorti = t;
        } else {
            if (etat != 1) { sorti = 0; return; }
            // après le choix, on attend que sa manette soit de nouveau lisible, dix secondes au plus
            if (sorti != 0) { if (!essai && Manette.nLire(1, boutons) != 1) { if (t - sorti > 10000) sorti = 0; return; } }
            else { if (!demande(t)) return; if ((!essai || System.getProperty("ps4.compte.essai") != null) && nCompte(1) == 0) { compte = true; sorti = t; return; } }
        }
        if (sorti != 0 && !essai && Manette.nLire(1, boutons) != 1) return;
        sorti = 0;
        if (serveurOuvert != s) {
            // une entrée de plus, sur la boucle locale seulement : rien n'est visible du réseau de la maison, ni compte à vérifier
            licence.invoke(s, false);
            Object reseau = reseauDe.invoke(s);
            InetAddress ici = InetAddress.getByAddress(new byte[] { 127, 0, 0, 1 });
            port = null;
            for (int p = 25570; p < 25580 && port == null; p++) try { entrer.invoke(reseau, ici, p); port = String.valueOf(p); } catch (InvocationTargetException x) { System.out.println("duo: port " + p + " : " + x.getCause()); }
            System.out.println("duo: monde ouvert, port " + port);
            if (port == null) { annoncer.invoke(bandeau.get(m), Phrases.de(Phrases.ECHEC), false); return; }
            serveurOuvert = s;
        }
        System.setProperty(PORT, port);
        nReveiller();
    }
    private static String port;
    private static Object serveurOuvert;
    private static int essais;
    private static boolean dit, charge;
    /** L'entrée traîne : ce que font les fils du réseau et du serveur, dans le journal. */
    private static void photo(Object ecran) {
        System.out.println("duo: entree lente, ecran " + ecran);
        for (java.util.Map.Entry<Thread, StackTraceElement[]> t : Thread.getAllStackTraces().entrySet()) {
            String n = t.getKey().getName();
            if (!n.contains("Netty") && !n.contains("Server") && !n.contains("User Auth")) continue;
            System.out.println("duo: fil " + n + " " + t.getKey().getState());
            for (int i = 0; i < 12 && i < t.getValue().length; i++) System.out.println("duo:    " + t.getValue()[i]);
        }
    }
    private static void second(Object m) throws Exception {
        Object e = vu.get(m);
        cache = nEtat() != 2;
        if (monde.get(m) != null) { if (essais > 0) { System.out.println("duo: le joueur 2 est dans le monde"); essais = 0; } System.clearProperty(PORT); return; }
        if (essais > 0 && !dit && System.currentTimeMillis() > suite + 3000) { dit = true; photo(e); }
        // Forge 1.7.10 perd parfois un message à l'entrée et attendrait trente secondes : on frappe de nouveau, le serveur ferme l'ancienne
        if (connexion.isInstance(e) && essais > 0 && essais < 5 && System.getProperty(PORT) != null && "1.7.10".equals(System.getProperty("ps4.duo.mc")) && System.currentTimeMillis() > suite + 5000) { afficher.invoke(m, accueil.getConstructor().newInstance()); return; }
        if (e == null || connexion.isInstance(e) || !charge && !accueil.isInstance(e)) return;      // hors du monde, seul l’accueil l’attend
        charge = true;
        String p = System.getProperty(PORT);
        if (p != null && essais < 5) {
            if (System.currentTimeMillis() < suite) return;
            suite = System.currentTimeMillis() + 3000; essais++;
            System.out.println("duo: le joueur 2 rejoint le port " + p);
            Object retour = accueil.isInstance(e) ? e : accueil.getConstructor().newInstance();
            afficher.invoke(m, connexion.getConstructor(ecran, jeu, String.class, int.class).newInstance(retour, m, "127.0.0.1", Integer.parseInt(p)));
            return;
        }
        // rien à rejoindre, ou partie quittée : le joueur 1 reprend tout l'écran
        if (!accueil.isInstance(e)) { afficher.invoke(m, accueil.getConstructor().newInstance()); return; }
        System.clearProperty(PORT); essais = 0; suite = 0; cache = true;
        System.out.println("duo: le joueur 2 attend");
        nDormir();
    }
}
