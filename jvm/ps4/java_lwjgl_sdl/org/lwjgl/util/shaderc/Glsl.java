package org.lwjgl.util.shaderc;

import java.util.*;
import java.util.function.Function;
import java.util.regex.*;
import org.lwjgl.system.SharedLibrary;

/*
 * Ce que shaderc et SPIRV-Cross font pour le moteur GL du jeu, sans bibliotheque
 * native : le GLSL Vulkan des shaders du jeu est traite en texte (inclusions,
 * conditions), ses declarations sont relevees, et il ressort en GLSL 3.30 avec
 * les noms demandes. Le "SPIR-V" echange avec le jeu est un bloc a nous :
 * magie, version, etage, nombre de ressources, 4 mots par ressource (jeu,
 * liaison, emplacement, libre) que le jeu peut reecrire, longueur, texte.
 */
public final class Glsl {
    public static final int UBO = 1, ENTREE = 3, SORTIE = 4, SUBPASS = 5, IMAGE_ECHANTILLONNEE = 7;
    public static final int FLOTTANT = 13, ENTIER = 7, NON_SIGNE = 8, BOOLEEN = 2, STRUCTURE = 15, IMAGE = 16, ECHANTILLONNEE = 17;
    public static final int MAGIE = 0x07230203, ENTETE = 4;

    /** Une entree, une sortie ou un uniform declare par le shader. */
    public static final class Ressource {
        public int genre, base, taille = 1, dimension = Integer.MAX_VALUE, emplacement = -1, attachement = 0;
        public int[] tableaux = new int[0];
        public boolean plat;
        public String nom;
        int jetonBloc = -1, miseDebut = -1, miseFin = -1, jetonType = -1;
    }

    public static final class Unite {
        final List<String> jetons = new ArrayList<>();
        final List<Boolean> directive = new ArrayList<>();
        final Set<Integer> fixes = new HashSet<>();
        public final List<Ressource> ressources = new ArrayList<>();
    }

    private static final class Macro {
        final String corps;
        final boolean fonction;
        Macro(String corps, boolean fonction) { this.corps = corps; this.fonction = fonction; }
    }

    /** Traitement des directives : inclusions et parties inactives. */
    public static final class Preprocesseur {
        private final Map<String, Macro> macros = new HashMap<>();
        private final StringBuilder sortie = new StringBuilder();
        private final LinkedHashSet<String> extensions = new LinkedHashSet<>();
        private final Function<String, String> inclusion;

        public Preprocesseur(Map<String, String> options, Function<String, String> inclusion) {
            this.inclusion = inclusion;
            for (Map.Entry<String, String> e : options.entrySet()) {
                macros.put(e.getKey(), new Macro(e.getValue(), false));
                sortie.append("#define ").append(e.getKey()).append(' ').append(e.getValue()).append('\n');
            }
        }

        public String traiter(String source) {
            fichier(source, 0);
            StringBuilder s = new StringBuilder();
            for (String e : extensions) s.append(e).append('\n');
            return s.append(sortie).toString();
        }

        private static String sansCommentaires(String s) {
            s = s.replace("\r", "").replace("\\\n", "");
            StringBuilder r = new StringBuilder(s.length());
            int n = s.length();
            for (int i = 0; i < n; i++) {
                char c = s.charAt(i);
                if (c == '/' && i + 1 < n && s.charAt(i + 1) == '/') {
                    while (i + 1 < n && s.charAt(i + 1) != '\n') i++;
                } else if (c == '/' && i + 1 < n && s.charAt(i + 1) == '*') {
                    int f = s.indexOf("*/", i + 2);
                    if (f < 0) f = n - 2;
                    r.append(' ');
                    for (int j = i; j < f; j++) if (s.charAt(j) == '\n') r.append('\n');
                    i = f + 1;
                } else r.append(c);
            }
            return r.toString();
        }

        private static final Pattern DIRECTIVE = Pattern.compile("^\\s*#\\s*(\\w*)\\s*(.*?)\\s*$");
        private static final Pattern DEFINE = Pattern.compile("^([A-Za-z_]\\w*)(\\()?(.*)$");

        private void fichier(String source, int profondeur) {
            if (profondeur > 32) throw new IllegalStateException("inclusions trop profondes");
            /* par niveau : {actif, une branche deja prise, parent actif} */
            Deque<boolean[]> pile = new ArrayDeque<>();
            for (String ligne : sansCommentaires(source).split("\n", -1)) {
                boolean actif = pile.isEmpty() || pile.peek()[0];
                Matcher m = DIRECTIVE.matcher(ligne);
                if (!m.matches()) {
                    if (actif) sortie.append(ligne).append('\n');
                    continue;
                }
                String d = m.group(1), a = m.group(2);
                switch (d) {
                    case "if": case "ifdef": case "ifndef": {
                        boolean v = actif && (d.equals("if") ? vrai(a) : macros.containsKey(a) == d.equals("ifdef"));
                        pile.push(new boolean[] { v, v, actif });
                        break;
                    }
                    case "elif": {
                        boolean[] h = pile.element();
                        h[0] = h[2] && !h[1] && vrai(a);
                        h[1] |= h[0];
                        break;
                    }
                    case "else": {
                        boolean[] h = pile.element();
                        h[0] = h[2] && !h[1];
                        h[1] = true;
                        break;
                    }
                    case "endif": pile.pop(); break;
                    default:
                        if (!actif) break;
                        if (d.equals("include")) {
                            String nom = a.length() > 2 ? a.substring(1, a.length() - 1) : a;
                            fichier(inclusion.apply(nom), profondeur + 1);
                        } else if (d.equals("define")) {
                            Matcher q = DEFINE.matcher(a);
                            if (q.matches()) macros.put(q.group(1), new Macro(q.group(3).trim(), q.group(2) != null));
                            sortie.append(ligne).append('\n');
                        } else if (d.equals("undef")) {
                            macros.remove(a);
                            sortie.append(ligne).append('\n');
                        } else if (d.equals("extension")) {
                            if (!a.startsWith("GL_ARB_separate_shader_objects")) extensions.add("#extension " + a);
                        } else if (d.equals("error")) {
                            throw new IllegalStateException("#error " + a);
                        } else if (!d.equals("version") && !d.isEmpty()) {
                            sortie.append(ligne).append('\n');
                        }
                }
            }
        }

        private boolean vrai(String expression) {
            return new Calcul(expression, macros, 0).valeur() != 0;
        }

        int entier(String expression) {
            return (int) new Calcul(expression, macros, 0).valeur();
        }
    }

    /* Expression entiere de #if ou de taille de tableau. */
    private static final class Calcul {
        private static final Pattern J = Pattern.compile("[A-Za-z_]\\w*|\\d\\w*|\\|\\||&&|==|!=|<=|>=|<<|>>|\\S");
        private static final String[][] RANGS = { { "||" }, { "&&" }, { "|" }, { "^" }, { "&" }, { "==", "!=" },
                { "<", ">", "<=", ">=" }, { "<<", ">>" }, { "+", "-" }, { "*", "/", "%" } };
        private final List<String> j = new ArrayList<>();
        private final Map<String, Macro> macros;
        private final int profondeur;
        private int i;

        Calcul(String e, Map<String, Macro> macros, int profondeur) {
            this.macros = macros;
            this.profondeur = profondeur;
            Matcher m = J.matcher(e);
            while (m.find()) j.add(m.group());
        }

        long valeur() {
            long v = rang(0);
            if (i != j.size()) throw new IllegalStateException("expression non comprise : " + j);
            return v;
        }

        private long rang(int r) {
            if (r == RANGS.length) return unaire();
            long a = rang(r + 1);
            while (i < j.size() && Arrays.asList(RANGS[r]).contains(j.get(i))) {
                String o = j.get(i++);
                long b = rang(r + 1);
                switch (o) {
                    case "||": a = (a != 0 || b != 0) ? 1 : 0; break;
                    case "&&": a = (a != 0 && b != 0) ? 1 : 0; break;
                    case "|": a |= b; break;
                    case "^": a ^= b; break;
                    case "&": a &= b; break;
                    case "==": a = a == b ? 1 : 0; break;
                    case "!=": a = a != b ? 1 : 0; break;
                    case "<": a = a < b ? 1 : 0; break;
                    case ">": a = a > b ? 1 : 0; break;
                    case "<=": a = a <= b ? 1 : 0; break;
                    case ">=": a = a >= b ? 1 : 0; break;
                    case "<<": a <<= b; break;
                    case ">>": a >>= b; break;
                    case "+": a += b; break;
                    case "-": a -= b; break;
                    case "*": a *= b; break;
                    case "/": a = b == 0 ? 0 : a / b; break;
                    default: a = b == 0 ? 0 : a % b; break;
                }
            }
            return a;
        }

        private long unaire() {
            String t = j.get(i++);
            switch (t) {
                case "!": return unaire() == 0 ? 1 : 0;
                case "~": return ~unaire();
                case "-": return -unaire();
                case "+": return unaire();
                case "(": { long v = rang(0); i++; return v; }
                case "defined": {
                    boolean p = j.get(i).equals("(");
                    if (p) i++;
                    long v = macros.containsKey(j.get(i++)) ? 1 : 0;
                    if (p) i++;
                    return v;
                }
                default:
                    if (Character.isDigit(t.charAt(0))) return Long.decode(t.replaceAll("[uUlL]+$", ""));
                    Macro m = macros.get(t);
                    if (m == null) return 0;
                    if (m.fonction || profondeur > 16) throw new IllegalStateException("macro non comprise : " + t);
                    return m.corps.isEmpty() ? 0 : new Calcul(m.corps, macros, profondeur + 1).valeur();
            }
        }
    }

    private static final Pattern JETON = Pattern.compile("[A-Za-z_]\\w*|\\.?\\d[\\w.]*|[ \\t]+|\\n|.");

    private static boolean blanc(String s) {
        char c = s.charAt(0);
        return c == ' ' || c == '\t' || c == '\n';
    }

    /** Releve les declarations d'un texte deja passe par le preprocesseur. */
    public static Unite analyser(String texte) {
        Unite u = new Unite();
        /* les macros encore actives servent aux tailles de tableaux */
        Preprocesseur macros = new Preprocesseur(Collections.emptyMap(), n -> "");
        macros.traiter(texte);
        for (String ligne : texte.split("\n")) {
            boolean d = ligne.trim().startsWith("#");
            Matcher m = JETON.matcher(ligne);
            while (m.find()) { u.jetons.add(m.group()); u.directive.add(d); }
            u.jetons.add("\n");
            u.directive.add(d);
        }
        List<Integer> s = new ArrayList<>();
        for (int i = 0; i < u.jetons.size(); i++)
            if (!u.directive.get(i) && !blanc(u.jetons.get(i))) s.add(i);
        List<Integer> phrase = new ArrayList<>();
        for (int k = 0; k < s.size(); k++) {
            String t = u.jetons.get(s.get(k));
            if (t.equals(";")) {
                declaration(u, phrase, macros);
                phrase.clear();
            } else if (t.equals("{")) {
                int fin = fermeture(u, s, k, "{", "}");
                List<String> mots = new ArrayList<>();
                for (int i : phrase) mots.add(u.jetons.get(i));
                if (mots.contains("=") && !mots.contains("uniform") && !mots.contains("struct")) { for (; k <= fin; k++) phrase.add(s.get(k)); k = fin; continue; }
                int un = mots.indexOf("uniform");
                if (un >= 0 || mots.contains("struct"))
                    for (int i = s.get(k); i <= s.get(fin); i++) u.fixes.add(i);
                if (un >= 0) {
                    Ressource r = new Ressource();
                    r.genre = UBO;
                    r.base = STRUCTURE;
                    r.jetonBloc = phrase.get(un + 1);
                    r.nom = u.jetons.get(r.jetonBloc);
                    miseEnPage(u, phrase, r);
                    u.ressources.add(r);
                }
                if (un >= 0 || mots.contains("struct"))
                    while (fin + 1 < s.size() && !u.jetons.get(s.get(fin)).equals(";")) fin++;
                k = fin;
                phrase.clear();
            } else phrase.add(s.get(k));
        }
        int entree = 0, sortie = 0;
        for (Ressource r : u.ressources) {
            if (r.genre == ENTREE) { if (r.emplacement < 0) r.emplacement = entree; entree = r.emplacement + 1; }
            if (r.genre == SORTIE) { if (r.emplacement < 0) r.emplacement = sortie; sortie = r.emplacement + 1; }
        }
        return u;
    }

    private static int fermeture(Unite u, List<Integer> s, int k, String ouvre, String ferme) {
        int n = 0;
        for (; k < s.size(); k++) {
            String t = u.jetons.get(s.get(k));
            if (t.equals(ouvre)) n++;
            else if (t.equals(ferme) && --n == 0) return k;
        }
        throw new IllegalStateException("accolades non fermees");
    }

    /* layout(...) en tete de phrase : note ses bornes et ses valeurs, rend la suite. */
    private static int miseEnPage(Unite u, List<Integer> p, Ressource r) {
        if (p.isEmpty() || !u.jetons.get(p.get(0)).equals("layout")) return 0;
        int fin = fermeture(u, p, 1, "(", ")");
        r.miseDebut = p.get(0);
        r.miseFin = p.get(fin);
        for (int k = 2; k + 2 < fin; k++) {
            String t = u.jetons.get(p.get(k));
            if (!u.jetons.get(p.get(k + 1)).equals("=")) continue;
            if (t.equals("location")) r.emplacement = Integer.parseInt(u.jetons.get(p.get(k + 2)));
            if (t.equals("input_attachment_index")) r.attachement = Integer.parseInt(u.jetons.get(p.get(k + 2)));
        }
        return fin + 1;
    }

    private static final Pattern VECTEUR = Pattern.compile("([iub]?)vec([234])");
    private static final Pattern OPAQUE = Pattern.compile("([iu]?)(sampler|subpassInput)(\\w*)");

    private static void declaration(Unite u, List<Integer> p, Preprocesseur macros) {
        Ressource mise = new Ressource();
        int k = miseEnPage(u, p, mise);
        String sens = null;
        boolean plat = false;
        for (; k < p.size(); k++) {
            String t = u.jetons.get(p.get(k));
            if (t.equals("flat")) plat = true;
            else if (t.equals("in") || t.equals("out") || t.equals("uniform")) sens = t;
            else if (!(t.equals("smooth") || t.equals("noperspective") || t.equals("centroid") || t.equals("invariant")
                    || t.equals("highp") || t.equals("mediump") || t.equals("lowp"))) break;
        }
        if (sens == null || k + 1 >= p.size()) return;
        int jetonType = p.get(k++);
        String type = u.jetons.get(jetonType);
        while (k < p.size()) {
            Ressource r = new Ressource();
            r.nom = u.jetons.get(p.get(k++));
            r.plat = plat;
            r.emplacement = mise.emplacement;
            r.attachement = mise.attachement;
            r.miseDebut = mise.miseDebut;
            r.miseFin = mise.miseFin;
            r.jetonType = jetonType;
            if (k < p.size() && u.jetons.get(p.get(k)).equals("[")) {
                int fin = fermeture(u, p, k, "[", "]");
                StringBuilder e = new StringBuilder();
                for (int i = k + 1; i < fin; i++) e.append(u.jetons.get(p.get(i))).append(' ');
                r.tableaux = new int[] { macros.entier(e.toString()) };
                k = fin + 1;
            }
            Matcher v = VECTEUR.matcher(type), o = OPAQUE.matcher(type);
            if (o.matches()) {
                boolean passe = o.group(2).equals("subpassInput");
                r.genre = passe ? SUBPASS : IMAGE_ECHANTILLONNEE;
                r.base = passe ? IMAGE : ECHANTILLONNEE;
                String d = o.group(3);
                r.dimension = passe ? 6 : d.startsWith("Buffer") ? 5 : d.startsWith("Cube") ? 3
                        : d.startsWith("3D") ? 2 : d.startsWith("1D") ? 0 : 1;
            } else {
                r.genre = sens.equals("in") ? ENTREE : sens.equals("out") ? SORTIE : UBO;
                char c = type.charAt(0);
                if (v.matches()) {
                    r.taille = Integer.parseInt(v.group(2));
                    c = v.group(1).isEmpty() ? 'f' : v.group(1).charAt(0);
                } else if (type.startsWith("mat")) {
                    r.taille = type.charAt(type.length() - 1) - '0';
                    c = 'f';
                }
                r.base = c == 'i' ? ENTIER : c == 'u' ? NON_SIGNE : c == 'b' ? BOOLEEN : FLOTTANT;
            }
            u.ressources.add(r);
            if (k < p.size() && u.jetons.get(p.get(k)).equals(",")) k++;
            else break;
        }
    }

    /**
     * GLSL 3.30 d'une unite. noms : nouveau nom par ressource (ou null) ;
     * pour un bloc uniform, c'est celui du bloc.
     */
    public static String ecrire(Unite u, boolean sommets, String[] noms) {
        List<String> j = new ArrayList<>(u.jetons);
        Map<String, String> renommes = new HashMap<>();
        renommes.put("gl_VertexIndex", "gl_VertexID");
        renommes.put("gl_InstanceIndex", "gl_InstanceID");
        renommes.put("subpassLoad", "texelFetch");
        for (int i = 0; i < u.ressources.size(); i++) {
            Ressource r = u.ressources.get(i);
            if (noms[i] != null && r.genre != UBO) renommes.put(r.nom, noms[i]);
        }
        String avant = "";
        boolean mise = false;
        for (int i = 0; i < j.size(); i++) {
            String t = j.get(i);
            if (blanc(t)) continue;
            /* mots reserves du GLSL 3.30 que les shaders du jeu prennent pour des noms */
            if (t.equals("layout")) mise = true;
            else if (t.equals(")")) mise = false;
            else if (t.equals("packed") && !mise) j.set(i, "packed_");
            String n = renommes.get(t);
            if (n != null && !avant.equals(".") && !u.fixes.contains(i)) j.set(i, n);
            if (t.equals("subpassLoad")) {
                int k = i + 1, p = 0;
                for (; k < j.size(); k++) {
                    if (j.get(k).equals("(")) p++;
                    else if (j.get(k).equals(")") && --p == 0) break;
                }
                j.set(k, ", ivec2(gl_FragCoord.xy), 0)");
            }
            avant = t;
        }
        for (int i = 0; i < u.ressources.size(); i++) {
            Ressource r = u.ressources.get(i);
            if (r.genre == UBO && r.jetonBloc >= 0 && noms[i] != null) j.set(r.jetonBloc, noms[i]);
            if (r.genre == SUBPASS) j.set(r.jetonType, u.jetons.get(r.jetonType).replace("subpassInput", "sampler2D"));
            /* GLSL 3.30 ne place que les entrees des sommets et les sorties des fragments */
            boolean retirer = r.genre == SUBPASS || (r.genre == ENTREE && !sommets) || (r.genre == SORTIE && sommets);
            if (retirer && r.miseDebut >= 0)
                for (int k = r.miseDebut; k <= r.miseFin; k++) j.set(k, "");
        }
        StringBuilder s = new StringBuilder("#version 330\n");
        for (String t : j) s.append(t);
        return s.toString();
    }

    /** Bibliotheque factice : le jeu verifie seulement qu'elle se charge. */
    public static SharedLibrary bibliotheque(String nom) {
        return (SharedLibrary) java.lang.reflect.Proxy.newProxyInstance(Glsl.class.getClassLoader(),
                new Class<?>[] { SharedLibrary.class }, (p, methode, a) -> {
                    Class<?> t = methode.getReturnType();
                    if (t == String.class) return nom;
                    if (t == long.class) return 1L;
                    if (t == int.class) return System.identityHashCode(p);
                    if (t == boolean.class) return a != null && a[0] == p;
                    return null;
                });
    }
}
