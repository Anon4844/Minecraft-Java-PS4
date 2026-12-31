package org.lwjgl.util.spvc;

import java.nio.ByteBuffer;
import java.nio.IntBuffer;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicLong;
import org.lwjgl.PointerBuffer;
import org.lwjgl.system.MemoryUtil;
import org.lwjgl.system.SharedLibrary;
import org.lwjgl.util.shaderc.Glsl;

/* Les fonctions de SPIRV-Cross que le jeu appelle, sur le bloc ecrit par notre Shaderc. */
public final class Spvc {
    private static final int ID = 100, BLOC = 10000, TYPE = 20000;

    private static final class Contexte {
        final List<Long> poignees = new ArrayList<>();
        final List<ByteBuffer> memoires = new ArrayList<>();
    }

    private static final class Compilateur {
        Contexte contexte;
        int[] mots;
        boolean sommets;
        Glsl.Unite unite;
        String[] noms;
    }

    private static final AtomicLong suivant = new AtomicLong(1);
    private static final Map<Long, Object> objets = new ConcurrentHashMap<>();
    private static final SharedLibrary BIBLIOTHEQUE = Glsl.bibliotheque("spvc-ps4");

    public static SharedLibrary getLibrary() { return BIBLIOTHEQUE; }

    private static long ajouter(Contexte c, Object o) {
        long n = suivant.getAndIncrement();
        objets.put(n, o);
        if (c != null) c.poignees.add(n);
        return n;
    }

    private static Compilateur compilateur(long n) { return (Compilateur) objets.get(n); }

    public static int spvc_context_create(PointerBuffer sortie) {
        sortie.put(sortie.position(), ajouter(null, new Contexte()));
        return 0;
    }

    public static void spvc_context_destroy(long n) {
        Contexte c = (Contexte) objets.remove(n);
        if (c == null) return;
        for (long p : c.poignees) objets.remove(p);
        for (ByteBuffer m : c.memoires) MemoryUtil.memFree(m);
    }

    public static int spvc_context_parse_spirv(long contexte, IntBuffer spirv, long nombre, PointerBuffer sortie) {
        int[] mots = new int[(int) nombre];
        for (int i = 0; i < mots.length; i++) mots[i] = spirv.get(spirv.position() + i);
        if (mots.length < Glsl.ENTETE + 1 || mots[0] != Glsl.MAGIE) return -1;
        sortie.put(sortie.position(), ajouter((Contexte) objets.get(contexte), mots));
        return 0;
    }

    public static int spvc_context_create_compiler(long contexte, int moteur, long ir, int prise, PointerBuffer sortie) {
        Compilateur c = new Compilateur();
        c.contexte = (Contexte) objets.get(contexte);
        c.mots = (int[]) objets.get(ir);
        c.sommets = c.mots[2] == 0;
        int debut = Glsl.ENTETE + 4 * c.mots[3];
        ByteBuffer t = ByteBuffer.allocate(c.mots[debut] + 3 & ~3).order(java.nio.ByteOrder.nativeOrder());
        for (int i = debut + 1; t.hasRemaining(); i++) t.putInt(c.mots[i]);
        c.unite = Glsl.analyser(new String(t.array(), 0, c.mots[debut], StandardCharsets.UTF_8));
        c.noms = new String[c.unite.ressources.size()];
        sortie.put(sortie.position(), ajouter(c.contexte, c));
        return 0;
    }

    public static int spvc_compiler_set_entry_point(long c, CharSequence nom, int modele) { return 0; }

    public static int spvc_compiler_create_compiler_options(long c, PointerBuffer sortie) {
        sortie.put(sortie.position(), 1);
        return 0;
    }

    public static int spvc_compiler_options_set_bool(long o, int option, boolean valeur) { return 0; }
    public static int spvc_compiler_options_set_uint(long o, int option, int valeur) { return 0; }
    public static int spvc_compiler_install_compiler_options(long c, long o) { return 0; }

    public static int spvc_compiler_create_shader_resources(long c, PointerBuffer sortie) {
        sortie.put(sortie.position(), c);
        return 0;
    }

    public static int spvc_resources_get_resource_list_for_type(long r, int genre, PointerBuffer liste, PointerBuffer nombre) {
        Compilateur c = compilateur(r);
        List<Integer> l = new ArrayList<>();
        for (int i = 0; i < c.unite.ressources.size(); i++)
            if (c.unite.ressources.get(i).genre == genre) l.add(i);
        ByteBuffer m = MemoryUtil.memCalloc(Math.max(1, l.size()) * SpvcReflectedResource.TAILLE);
        c.contexte.memoires.add(m);
        for (int k = 0; k < l.size(); k++) {
            int i = l.get(k), p = k * SpvcReflectedResource.TAILLE;
            ByteBuffer nom = MemoryUtil.memUTF8(c.unite.ressources.get(i).nom);
            c.contexte.memoires.add(nom);
            m.putInt(p, ID + i).putInt(p + 4, BLOC + i).putInt(p + 8, TYPE + i);
            m.putLong(p + 16, MemoryUtil.memAddress(nom));
        }
        liste.put(liste.position(), MemoryUtil.memAddress(m));
        nombre.put(nombre.position(), l.size());
        return 0;
    }

    /* Mot du bloc qui porte la decoration, ou -1. */
    private static int place(Compilateur c, int id, int decoration) {
        int i = id - ID;
        if (i < 0 || i >= c.noms.length) return -1;
        int rang = decoration == 34 ? 0 : decoration == 33 ? 1 : decoration == 30 ? 2 : -1;
        return rang < 0 ? -1 : Glsl.ENTETE + 4 * i + rang;
    }

    public static boolean spvc_compiler_get_binary_offset_for_decoration(long c, int id, int decoration, IntBuffer sortie) {
        int p = place(compilateur(c), id, decoration);
        if (p < 0) return false;
        sortie.put(sortie.position(), p);
        return true;
    }

    public static int spvc_compiler_get_decoration(long n, int id, int decoration) {
        Compilateur c = compilateur(n);
        int p = place(c, id, decoration);
        if (p >= 0) return c.mots[p];
        Glsl.Ressource r = c.unite.ressources.get(id - ID);
        return decoration == 14 ? (r.plat ? 1 : 0) : decoration == 43 ? r.attachement : 0;
    }

    public static String spvc_compiler_get_name(long n, int id) {
        Compilateur c = compilateur(n);
        boolean bloc = id >= BLOC;
        int i = id - (bloc ? BLOC : ID);
        return c.noms[i] != null ? c.noms[i] : c.unite.ressources.get(i).nom;
    }

    public static void spvc_compiler_set_name(long n, int id, CharSequence nom) {
        Compilateur c = compilateur(n);
        boolean bloc = id >= BLOC;
        int i = id - (bloc ? BLOC : ID);
        /* un bloc uniform n'a pas d'instance : seul le nom du bloc compte */
        if (bloc == (c.unite.ressources.get(i).genre == Glsl.UBO)) c.noms[i] = nom.toString();
    }

    public static long spvc_compiler_get_type_handle(long n, int type) {
        Compilateur c = compilateur(n);
        return ajouter(c.contexte, c.unite.ressources.get(type - TYPE));
    }

    private static Glsl.Ressource type(long t) { return (Glsl.Ressource) objets.get(t); }

    public static int spvc_type_get_basetype(long t) { return type(t).base; }
    public static int spvc_type_get_vector_size(long t) { return type(t).taille; }
    public static int spvc_type_get_image_dimension(long t) { return type(t).dimension; }
    public static int spvc_type_get_num_array_dimensions(long t) { return type(t).tableaux.length; }
    public static int spvc_type_get_array_dimension(long t, int i) { return type(t).tableaux[i]; }

    public static int spvc_compiler_get_declared_struct_size(long c, long t, PointerBuffer sortie) {
        sortie.put(sortie.position(), 0);
        return 0;
    }

    public static int spvc_compiler_compile(long n, PointerBuffer sortie) {
        Compilateur c = compilateur(n);
        ByteBuffer t = MemoryUtil.memUTF8(Glsl.ecrire(c.unite, c.sommets, c.noms));
        c.contexte.memoires.add(t);
        sortie.put(sortie.position(), MemoryUtil.memAddress(t));
        return 0;
    }
}
