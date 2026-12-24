package org.lwjgl.opengl;

import java.io.*;
import java.lang.reflect.*;
import java.nio.*;
import java.util.*;
import org.lwjgl.input.Mouse;

/**
 * La manette, présentée au jeu comme un clavier et une souris.
 * Le jeu capture la souris quand on joue et la relâche dans les menus : c'est ce
 * qui choisit entre les deux jeux de commandes.
 */
final class Manette {
    static final int L3 = 2, R3 = 4, OPTIONS = 8, HAUT = 0x10, DROITE = 0x20, BAS = 0x40, GAUCHE = 0x80,
        L2 = 0x100, R2 = 0x200, L1 = 0x400, R1 = 0x800, TRIANGLE = 0x1000, ROND = 0x2000,
        CROIX = 0x4000, CARRE = 0x8000, PAVE = 0x100000;
    private static final int ESC = 1, TAB = 15, Q = 16, W = 17, E = 18, T = 20, CTRL = 29, A = 30, S = 31, D = 32,
        MAJ = 42, ESPACE = 57, F5 = 63, BARRE = 53;

    /** out : boutons, puis les sticks gauche x y et droit x y (0 à 255, 128 au repos). Renvoie 1 si branchée. */
    static native int nLire(int joueur, int[] out);
    /** Joueur à distance (commande « piloter » de l'atelier) : dx, dy, molette, 8 touches. 0 : personne. */
    private static native int nDistant(int[] out);
    private static native void nPointeur(int joueur, int x, int y, boolean visible);
    /** Clavier à l'écran (clavier.c). op : 0 fermer, 1 ouvrir, 2 lire. Renvoie frappes * 2 + ouvert. */
    private static native int nClavier(int joueur, int op, int boutons, int[] frappes);

    /** Clavier de la PS4 (ime.c). nIme : 0 s'il s'ouvre. nImeLire : null tant qu'il est ouvert, « + » et le texte, ou « - ». */
    private static native int nIme(int joueur, String texte, int max, int options, String essai);
    private static native String nImeLire(int joueur);

    private int w;
    private final int h;
    private final EventQueue souris = new EventQueue(Mouse.EVENT_SIZE), clavier = new EventQueue(18);
    private final int[] brut = new int[5];
    private boolean[] touches = new boolean[256], avantT = new boolean[256];
    private boolean[] clics = new boolean[3], avantC = new boolean[3];
    private boolean jeu, accroupi, branchee;
    private boolean recentre;               // le pointeur revient au centre en quittant la partie
    private int bloques, avant;             // boutons ignorés jusqu'à leur relâchement ; boutons précédents
    private float x, y, resteX, resteY;     // pointeur, origine en bas à gauche
    private int dx, dy, molette;            // cumul depuis la dernière lecture
    private long derniere, croixDepuis, croixSuite, moletteSuite;
    private final int[] distant = new int[11];
    private final boolean[] tenues = new boolean[259], bloquees = new boolean[259];   // touches à distance, ignorées de même jusqu'à leur relâchement
    private Scenario scenario;
    private final int[] frappes = new int[24];
    private boolean saisie, course;             // clavier à l'écran ouvert ; sprint, tant qu'on avance
    private float arret;
    private long chatDemande;
    private boolean ime, imeChat;               // clavier de la PS4 ouvert ; pour la discussion, qui part aussitôt
    private String imeAvant;                    // texte du champ à son ouverture ; null : on écrit à la suite
    private long champDemande;                  // un clic vient de partir : était-ce un champ de texte ?
    private float champX, champY;
    private final ArrayDeque<int[]> attente = new ArrayDeque<int[]>();     // frappes à donner au jeu, quelques-unes par image
    private static final boolean MAISON = "maison".equals(System.getProperty("ps4.clavier"));
    private final float sensibilite = Integer.getInteger("ps4.manette.sensibilite", 100) / 100f, courbe = reel("ps4.manette.courbe", 3),
        inverser = Integer.getInteger("ps4.manette.inverser", 0) == 1 ? -1 : 1;
    private static float reel(String nom, float defaut) {
        try { return Math.max(1, Float.parseFloat(System.getProperty(nom))); } catch (Exception e) { return defaut; }
    }

    Manette(int w, int h) {
        this.w = w; this.h = h; x = w / 2; y = h / 2;
        String f = System.getProperty(Partage.joueur == 0 ? "ps4.manette" : "ps4.manette2");
        if (f != null) scenario = new Scenario(f);
    }

    void largeur(int l) { if (l != w) { x = x * l / w; w = l; bloques = -1; } }     // l'écran se partage : attendre des boutons relâchés

    /* ---- appelé à chaque image ---- */
    void lire() {
        long t = System.nanoTime();
        float dt = derniere == 0 ? 0 : Math.min((t - derniere) / 1e9f, .2f);
        derniere = t;
        recentre = false;
        boolean ok = scenario != null ? scenario.lire(t / 1000000) : nLire(Partage.joueur, brut) == 1;
        if (ok != branchee) { branchee = ok; System.out.println((Partage.joueur == 0 ? "manette: " : "manette 2: ") + (ok ? "branchee" : "debranchee")); }
        boolean loin = scenario == null && Partage.joueur == 0 && nDistant(distant) == 1;
        if (loin) ok = false;
        if (Partage.cache) { ok = false; bloques = -1; }        // le joueur 2 n'est pas encore entré
        if (!ok) { brut[0] = 0; brut[1] = brut[2] = brut[3] = brut[4] = 128; }

        if (!Partage.cache) bloques &= brut[0];
        int b = brut[0] & ~bloques, neufs = b & ~avant;
        avant = b;
        boolean[] e = avantT; avantT = touches; touches = e; Arrays.fill(touches, false);
        e = avantC; avantC = clics; clics = e; Arrays.fill(clics, false);
        float gx = axe(brut[1]), gy = axe(brut[2]), ry = axe(brut[4]);
        if (chatDemande != 0 && !jeu) {
            if (t - chatDemande < 1500000000L) { String d = Champs.sous(w / 2, h - 12, w, h); ecrire(d == null ? "" : d, true, false); }
            chatDemande = 0; champDemande = 0;
        }
        if (!jeu && !Partage.cache && !ime && !saisie && attente.isEmpty() && ok) {
            if (Champs.feuille()) ecrire(null, false, true);
            else if (champDemande != 0 && t > champDemande) {
                champDemande = 0;
                String d = Champs.sous(champX, champY, w, h);
                if (d != null) ecrire(d, false, false);
            }
        }
        if (ime) lireIme();
        donner();
        if (saisie && Partage.cache) clavierOuvrir(false);
        if (jeu) enJeu(b, neufs, gx, gy, brut[3], brut[4], dt);
        else if (saisie) saisir(brut[0]);
        else if (ime || !attente.isEmpty()) bloques |= brut[0];
        else if ((neufs & PAVE) != 0) { String d = Champs.sous(x, h - 1 - y, w, h); ecrire(d, false, false); }
        else enMenu(b, neufs, gx, gy, ry, dt, t / 1000000);

        if (loin) aDistance(); else Arrays.fill(tenues, false);
        if (scenario != null && scenario.touche > 0) touches[scenario.touche] = true;
        for (int i = 0; i < 256; i++) if (touches[i] != avantT[i]) touche(i, touches[i]);
        for (int i = 0; i < 3; i++) if (clics[i] != avantC[i]) evenement(i, clics[i], 0, 0, 0);
        nPointeur(Partage.joueur, (int) x, h - 1 - (int) y, (branchee || loin) && !jeu);
    }

    private void aDistance() {
        Arrays.fill(tenues, false);
        for (int i = 3; i < 11; i++) if (distant[i] > 0 && distant[i] < 259) tenues[distant[i]] = true;
        for (int k = 1; k < 259; k++) {
            bloquees[k] &= tenues[k];
            if (tenues[k] && !bloquees[k]) if (k < 256) touches[k] = true; else clics[k - 256] = true;
        }
        int mx = distant[0], my = -distant[1];
        if (mx != 0 || my != 0) {
            if (jeu) { dx += mx; dy += my; }
            else { x = Math.max(0, Math.min(w - 1, x + mx)); y = Math.max(0, Math.min(h - 1, y + my)); }
            evenement(-1, false, jeu ? mx : 0, jeu ? my : 0, 0);
        }
        if (distant[2] != 0) evenement(-1, false, 0, 0, distant[2]);
    }

    /** Position d'un stick de -1 à 1, sans la zone de repos. */
    private static float axe(int v) {
        float f = (v - 127.5f) / 127.5f, a = Math.abs(f);
        return a < .2f ? 0 : Math.signum(f) * Math.min((a - .2f) / .75f, 1);
    }

    private void clavierOuvrir(boolean o) {
        saisie = (nClavier(Partage.joueur, o ? 1 : 0, 0, frappes) & 1) != 0;
    }
    /** Ouvre le clavier de la PS4, ou le nôtre s'il est refusé. avant : texte à remplacer, null pour écrire à la suite. */
    private void ecrire(String avant, boolean chat, boolean lignes) {
        if (!MAISON && nIme(Partage.joueur, avant == null ? "" : avant, chat ? 256 : 0, (lignes ? 1 : 0) | (chat ? 2 : 0), System.getProperty("ps4.clavier.essai")) == 0) {
            ime = true; imeChat = chat; imeAvant = avant; bloques |= brut[0];
        } else clavierOuvrir(true);
    }
    private void lireIme() {
        String r = nImeLire(Partage.joueur);
        if (r == null) return;
        ime = false; bloques = -1;
        if (r.charAt(0) != '+') return;
        if (imeAvant != null) {
            attente.add(new int[] { 207, 0 });              // Fin, puis tout effacer
            for (int i = imeAvant.length(); i > 0; i--) attente.add(new int[] { 14, 8 });
        }
        // 113 (F18), touche que personne n'emploie : avec 0, la 1.8.9 prend le caractère pour un code, et « @ » pour F6
        for (int i = 1; i < r.length(); i++) attente.add(r.charAt(i) == '\n' ? new int[] { 28, 13 } : new int[] { r.charAt(i) == ' ' ? ESPACE : 113, r.charAt(i) });
        if (imeChat) attente.add(new int[] { 28, 13 });
    }
    private void donner() {
        for (int i = 0; i < 40 && !attente.isEmpty(); i++) {
            int[] k = attente.poll();
            touche(k[0], true, k[1]);
            if (k[0] != 0) touche(k[0], false, 0);
        }
    }
    /** Boutons vers le clavier à l'écran, ses frappes vers le jeu. */
    private void saisir(int boutons) {
        int r = nClavier(Partage.joueur, 2, boutons, frappes);
        for (int i = 0; i < r / 2; i++) {
            int code = frappes[i * 3], car = frappes[i * 3 + 2];
            touche(code, true, car);
            if (code != 0) touche(code, false, 0);      // sans code, un relâchement écrirait deux fois
        }
        saisie = (r & 1) != 0;
        if (!saisie) bloques |= brut[0];                // ce qui est tenu en fermant ne compte pas
    }

    private void enJeu(int b, int neufs, float gx, float gy, int vh, int vv, float dt) {
        touches[W] = gy < -.3f; touches[S] = gy > .3f; touches[A] = gx < -.3f; touches[D] = gx > .3f;
        touches[ESPACE] = (b & CROIX) != 0;
        touches[Q] = (b & ROND) != 0;
        touches[E] = (b & (TRIANGLE | CARRE)) != 0;
        touches[ESC] = (b & OPTIONS) != 0;
        if ((neufs & L3) != 0) { course = !course; if (course) accroupi = false; arret = 0; }
        if (gy < -.3f) arret = 0; else if ((arret += dt) > .5f) course = false;
        touches[F5] = (b & HAUT) != 0;
        touches[TAB] = (b & GAUCHE) != 0;
        touches[T] = (b & PAVE) != 0;
        touches[BARRE] = (b & DROITE) != 0;         // commandes : la discussion, déjà commencée par « / »
        if ((neufs & R3) != 0) { accroupi = !accroupi; course = false; }
        touches[MAJ] = accroupi; touches[CTRL] = course && (b & ROND) == 0;   // Ctrl+Q jetterait toute la pile
        if ((neufs & (PAVE | DROITE)) != 0) chatDemande = System.nanoTime();       // le clavier s'ouvrira avec la discussion
        clics[0] = (b & R2) != 0; clics[1] = (b & L2) != 0; clics[2] = (b & BAS) != 0;
        if ((neufs & R1) != 0) evenement(-1, false, 0, 0, -120);
        if ((neufs & L1) != 0) evenement(-1, false, 0, 0, 120);
        // regard : zone de repos ronde, courbe douce (fin au centre, rapide au bout)
        float a = (vh - 127.5f) / 127.5f, c = (vv - 127.5f) / 127.5f, n = (float) Math.sqrt(a * a + c * c);
        if (n >= .14f) {
            float m = Math.min((n - .14f) / .81f, 1);
            m = (.3f * m + .7f * (float) Math.pow(m, courbe)) * sensibilite / n;
            resteX += a * m * 1600 * dt; resteY -= c * m * inverser * 1100 * dt;
        }
        int mx = (int) resteX, my = (int) resteY;
        resteX -= mx; resteY -= my;
        if (mx != 0 || my != 0) { dx += mx; dy += my; evenement(-1, false, mx, my, 0); }
    }

    private void enMenu(int b, int neufs, float gx, float gy, float ry, float dt, long ms) {
        float ax = x, ay = y;
        x += gx * Math.abs(gx) * w * .9f * dt; y -= gy * Math.abs(gy) * w * .9f * dt;
        // croix : d'une case d'inventaire à la fois, répété si on la garde enfoncée
        int croix = b & (HAUT | BAS | GAUCHE | DROITE);
        if ((neufs & croix) != 0) { croixDepuis = ms; croixSuite = ms + 350; }
        if (croix != 0 && ((neufs & croix) != 0 || ms >= croixSuite)) {
            if ((neufs & croix) == 0) croixSuite = ms + 110;
            if (voisin(croix)) croix = 0;
            int pas = 18 * Math.max(1, Math.min(w / 320, h / 240));
            if ((croix & HAUT) != 0) y += pas;
            if ((croix & BAS) != 0) y -= pas;
            if ((croix & GAUCHE) != 0) x -= pas;
            if ((croix & DROITE) != 0) x += pas;
        }
        x = Math.max(0, Math.min(w - 1, x)); y = Math.max(0, Math.min(h - 1, y));
        if ((int) x != (int) ax || (int) y != (int) ay) evenement(-1, false, 0, 0, 0);
        clics[0] = (b & (CROIX | TRIANGLE)) != 0;
        clics[1] = (b & CARRE) != 0;
        if ((neufs & CROIX) != 0) { champDemande = System.nanoTime() + 120000000L; champX = x; champY = h - 1 - y; }
        touches[MAJ] = (b & TRIANGLE) != 0;         // range un objet d'un coup
        touches[ESC] = (b & (ROND | OPTIONS)) != 0;
        int sens = (b & L1) != 0 || ry < -.3f ? 1 : (b & R1) != 0 || ry > .3f ? -1 : 0;
        if (sens != 0 && ms >= moletteSuite) { moletteSuite = ms + 90; evenement(-1, false, 0, 0, 120 * sens); }
    }

    /* ---- menus : la croix saute au bouton voisin (noms de la 1.8.9 : d'origine, puis avec Forge) ---- */
    private boolean sansBoutons;
    private Method mc;
    private Field vu, liste, large, bx, by, bl, bh, actif, visible;
    private Class<?> coffre;

    private static Field champ(Class<?> c, String a, String b) throws NoSuchFieldException {
        Field f;
        try { f = c.getDeclaredField(b); } catch (NoSuchFieldException e) { f = c.getDeclaredField(a); }
        f.setAccessible(true); return f;
    }
    private static Class<?> classe(String a, String b) throws ClassNotFoundException {
        ClassLoader l = Thread.currentThread().getContextClassLoader();
        try { return Class.forName(a, false, l); } catch (ClassNotFoundException e) { return Class.forName(b, false, l); }
    }
    /** Déplace le pointeur sur le bouton le plus proche dans cette direction. Faux : pas réguliers. */
    private boolean voisin(int croix) {
        if (sansBoutons) return false;
        try {
            if (mc == null) {
                Class<?> jeuC = classe("ave", "net.minecraft.client.Minecraft"), ecran = classe("axu", "net.minecraft.client.gui.GuiScreen"),
                    bouton = classe("avs", "net.minecraft.client.gui.GuiButton");
                coffre = classe("ayl", "net.minecraft.client.gui.inventory.GuiContainer");
                vu = champ(jeuC, "m", "field_71462_r"); liste = champ(ecran, "n", "field_146292_n"); large = champ(ecran, "l", "field_146294_l");
                bx = champ(bouton, "h", "field_146128_h"); by = champ(bouton, "i", "field_146129_i");
                bl = champ(bouton, "f", "field_146120_f"); bh = champ(bouton, "g", "field_146121_g");
                actif = champ(bouton, "l", "field_146124_l"); visible = champ(bouton, "m", "field_146125_m");
                try { mc = jeuC.getMethod("func_71410_x"); } catch (NoSuchMethodException e) { mc = jeuC.getMethod("A"); }
            }
            Object s = vu.get(mc.invoke(null));
            if (s == null || coffre.isInstance(s)) return false;       // dans un inventaire : de case en case
            int l = large.getInt(s);
            if (l <= 0) return false;
            float k = (float) w / l, px = x / k, py = (h - 1 - y) / k, mieux = Float.MAX_VALUE, nx = 0, ny = 0;
            for (Object o : (List<?>) liste.get(s)) {
                if (!visible.getBoolean(o) || !actif.getBoolean(o)) continue;
                float cx = bx.getInt(o) + bl.getInt(o) / 2f, cy = by.getInt(o) + bh.getInt(o) / 2f, ex = cx - px, ey = cy - py;
                float avance = (croix & HAUT) != 0 ? -ey : (croix & BAS) != 0 ? ey : (croix & GAUCHE) != 0 ? -ex : ex;
                float ecart = (croix & (HAUT | BAS)) != 0 ? Math.abs(ex) : Math.abs(ey);
                if (avance < 4 || ((croix & (GAUCHE | DROITE)) != 0 && ecart > 12)) continue;    // de côté : même rangée
                if (avance + ecart * 2 < mieux) { mieux = avance + ecart * 2; nx = cx; ny = cy; }
            }
            if (mieux == Float.MAX_VALUE) return false;
            x = nx * k; y = h - 1 - ny * k;
            return true;
        } catch (Throwable e) {
            sansBoutons = true; System.out.println("manette: boutons illisibles : " + e);
            return false;
        }
    }

    /* ---- vers les files d'événements de LWJGL ---- */
    private void evenement(int bouton, boolean etat, int ex, int ey, int roue) {
        molette += roue;
        ByteBuffer b = ByteBuffer.allocate(Mouse.EVENT_SIZE);
        b.put((byte) bouton).put((byte) (etat ? 1 : 0)).putInt(jeu ? ex : (int) x).putInt(jeu ? ey : (int) y)
            .putInt(roue).putLong(System.nanoTime()).flip();
        souris.putEvent(b);
    }
    private void touche(int code, boolean etat) { touche(code, etat, 0); }
    private void touche(int code, boolean etat, int car) {
        ByteBuffer b = ByteBuffer.allocate(18);
        b.putInt(code).put((byte) (etat ? 1 : 0)).putInt(car).putLong(System.nanoTime()).put((byte) 0).flip();
        clavier.putEvent(b);
    }

    /* ---- demandes de LWJGL ---- */
    void capture(boolean g) {
        if (g == jeu) return;
        // tout est relâché ; les boutons encore enfoncés ne comptent pas dans l'autre mode
        for (int i = 0; i < 256; i++) if (touches[i]) { touches[i] = false; touche(i, false); }
        for (int i = 0; i < 3; i++) if (clics[i]) { clics[i] = false; evenement(i, false, 0, 0, 0); }
        if (!g) { x = w / 2; y = h / 2; recentre = true; }
        System.arraycopy(tenues, 0, bloquees, 0, 259);
        jeu = g; bloques |= brut[0]; avant = 0; accroupi = course = false;
        champDemande = 0; attente.clear();
        if (g) { if (saisie) clavierOuvrir(false); chatDemande = 0; }
        dx = dy = 0; resteX = resteY = 0;
    }
    /** LWJGL voudrait remettre le pointeur où il était avant la partie : sans intérêt ici. */
    void place(int nx, int ny) { if (!jeu && !recentre) { x = nx; y = ny; } }
    void etatSouris(IntBuffer c, ByteBuffer b) {
        c.put(0, jeu ? dx : (int) x).put(1, jeu ? dy : (int) y).put(2, molette);
        dx = dy = molette = 0;
        for (int i = 0; i < 3 && i < b.capacity(); i++) b.put(i, (byte) (clics[i] ? 1 : 0));
    }
    void etatClavier(ByteBuffer b) { for (int i = 0; i < 256; i++) b.put(i, (byte) (touches[i] ? 1 : 0)); }
    void lireSouris(ByteBuffer b) { souris.copyEvents(b); }
    void lireClavier(ByteBuffer b) { clavier.copyEvents(b); }

    /**
     * Pour les essais : -Dps4.manette=FICHIER remplace la manette par un scénario.
     *   attendre MS | attendre jeu | attendre menu | viser X Y (pixels, depuis le haut)
     *   clavier CODE (code de touche LWJGL, F3 : 61)
     *   appui BOUTON[+BOUTON] [MS] | gauche X Y MS | droite X Y MS (sticks, -100 à 100) | dire MOT | fin (rend la manette)
     */
    private final class Scenario {
        private final List<String[]> pas = new ArrayList<String[]>();
        private int n, images, touche;
        private long debut = -1;
        Scenario(String f) {
            try {
                BufferedReader r = new BufferedReader(new FileReader(f));
                for (String l; (l = r.readLine()) != null; )
                    if (!(l = l.trim()).isEmpty() && l.charAt(0) != '#') pas.add(l.split("\\s+"));
                r.close();
            } catch (IOException e) { System.out.println("manette: scenario illisible : " + e); }
        }
        private int code(String s) {
            int c = 0;
            for (String m : s.split("\\+")) {
                try { c |= Manette.class.getDeclaredField(m.toUpperCase()).getInt(null); }
                catch (Exception e) { System.out.println("manette: bouton inconnu " + m); }
            }
            return c;
        }
        private int stick(String s) { return Math.max(0, Math.min(255, 128 + Integer.parseInt(s) * 128 / 100)); }
        boolean lire(long ms) {
            brut[0] = 0; brut[1] = brut[2] = brut[3] = brut[4] = 128;
            images++; touche = 0;
            while (n < pas.size()) {
                String[] p = pas.get(n);
                if (debut < 0) debut = ms;
                long ecoule = ms - debut;
                boolean fini = true;
                if (p[0].equals("attendre")) fini = p[1].equals("jeu") ? jeu : p[1].equals("menu") ? !jeu && images > 30 : ecoule >= Long.parseLong(p[1]);
                else if (p[0].equals("viser")) { x = Integer.parseInt(p[1]); y = h - 1 - Integer.parseInt(p[2]); evenement(-1, false, 0, 0, 0); }
                else if (p[0].equals("fin")) { scenario = null; return true; }
                else if (p[0].equals("dire")) System.out.println((Partage.joueur == 0 ? "manette: " : "manette 2: ") + p[1] + ", image " + images);
                else if (p[0].equals("clavier")) { fini = ecoule >= 200; if (ecoule < 100) touche = Integer.parseInt(p[1]); }
                else if (p[0].equals("appui")) {
                    int duree = p.length > 2 ? Integer.parseInt(p[2]) : 120;
                    if (ecoule < duree) brut[0] = code(p[1]);
                    fini = ecoule >= duree + 120;
                } else {
                    int i = p[0].equals("gauche") ? 1 : 3;
                    fini = ecoule >= Long.parseLong(p[3]);
                    if (!fini) { brut[i] = stick(p[1]); brut[i + 1] = stick(p[2]); }
                }
                if (!fini) break;
                n++; debut = -1;
            }
            return true;
        }
    }
}
