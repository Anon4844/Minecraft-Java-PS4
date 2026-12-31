package org.lwjgl.util.shaderc;

import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicLong;
import org.lwjgl.system.MemoryUtil;
import org.lwjgl.system.SharedLibrary;

public final class Shaderc {
    private static final class Options {
        final Map<String, String> macros = new LinkedHashMap<>();
        ShadercIncludeResolveI inclure;
        ShadercIncludeResultReleaseI rendre;
        long donnees;
    }

    private static final class Resultat {
        int etat;
        String erreur = "";
        ByteBuffer octets;
    }

    private static final AtomicLong suivant = new AtomicLong(1);
    private static final Map<Long, Options> options = new ConcurrentHashMap<>();
    private static final Map<Long, Resultat> resultats = new ConcurrentHashMap<>();
    private static final SharedLibrary BIBLIOTHEQUE = Glsl.bibliotheque("shaderc-ps4");

    public static SharedLibrary getLibrary() { return BIBLIOTHEQUE; }

    public static long shaderc_compiler_initialize() { return suivant.getAndIncrement(); }

    public static void shaderc_compiler_release(long compilateur) {}

    public static long shaderc_compile_options_initialize() {
        long n = suivant.getAndIncrement();
        options.put(n, new Options());
        return n;
    }

    public static void shaderc_compile_options_release(long o) { options.remove(o); }

    public static void shaderc_compile_options_set_target_env(long o, int cible, int version) {}
    public static void shaderc_compile_options_set_auto_bind_uniforms(long o, boolean oui) {}
    public static void shaderc_compile_options_set_preserve_bindings(long o, boolean oui) {}
    public static void shaderc_compile_options_set_generate_debug_info(long o) {}
    public static void shaderc_compile_options_set_optimization_level(long o, int niveau) {}

    public static void shaderc_compile_options_add_macro_definition(long o, CharSequence nom, CharSequence valeur) {
        options.get(o).macros.put(nom.toString(), valeur == null ? "" : valeur.toString());
    }

    public static void shaderc_compile_options_set_include_callbacks(long o, ShadercIncludeResolveI inclure,
            ShadercIncludeResultReleaseI rendre, long donnees) {
        Options x = options.get(o);
        x.inclure = inclure;
        x.rendre = rendre;
        x.donnees = donnees;
    }

    public static long shaderc_compile_into_spv(long compilateur, ByteBuffer source, int genre, ByteBuffer fichier,
            ByteBuffer entree, long o) {
        Options x = options.get(o);
        Resultat r = new Resultat();
        try {
            byte[] b = new byte[source.remaining()];
            source.duplicate().get(b);
            String texte = new Glsl.Preprocesseur(x.macros, n -> inclus(x, n)).traiter(new String(b, StandardCharsets.UTF_8));
            r.octets = bloc(texte, genre);
        } catch (RuntimeException e) {
            r.etat = 2;
            r.erreur = String.valueOf(e.getMessage());
        }
        long n = suivant.getAndIncrement();
        resultats.put(n, r);
        return n;
    }

    private static String inclus(Options x, String nom) {
        if (x.inclure == null) throw new IllegalStateException("pas d'inclusion possible : " + nom);
        ByteBuffer demande = MemoryUtil.memUTF8(nom);
        ByteBuffer demandeur = MemoryUtil.memUTF8("");
        try {
            long r = x.inclure.invoke(x.donnees, MemoryUtil.memAddress(demande), 1, MemoryUtil.memAddress(demandeur), 1);
            long longueurNom = MemoryUtil.memGetAddress(r + ShadercIncludeResult.SOURCE_NAME + 8);
            long longueur = MemoryUtil.memGetAddress(r + ShadercIncludeResult.CONTENT + 8);
            String contenu = MemoryUtil.memUTF8(MemoryUtil.memGetAddress(r + ShadercIncludeResult.CONTENT), (int) longueur);
            if (x.rendre != null) x.rendre.invoke(x.donnees, r);
            if (longueurNom == 0) throw new IllegalStateException(nom + " : " + contenu);
            return contenu;
        } finally {
            MemoryUtil.memFree(demande);
            MemoryUtil.memFree(demandeur);
        }
    }

    private static ByteBuffer bloc(String texte, int genre) {
        List<Glsl.Ressource> ressources = Glsl.analyser(texte).ressources;
        int n = ressources.size();
        byte[] t = texte.getBytes(StandardCharsets.UTF_8);
        int mots = Glsl.ENTETE + 4 * n + 1;
        ByteBuffer b = MemoryUtil.memCalloc(mots * 4 + (t.length + 3 & ~3));
        b.putInt(0, Glsl.MAGIE).putInt(4, 0x00010600).putInt(8, genre).putInt(12, n);
        for (int i = 0; i < n; i++) {
            int p = (Glsl.ENTETE + 4 * i) * 4;
            b.putInt(p + 4, i).putInt(p + 8, Math.max(0, ressources.get(i).emplacement));
        }
        b.putInt((mots - 1) * 4, t.length);
        for (int i = 0; i < t.length; i++) b.put(mots * 4 + i, t[i]);
        return b;
    }

    public static int shaderc_result_get_compilation_status(long r) { return resultats.get(r).etat; }

    public static String shaderc_result_get_error_message(long r) { return resultats.get(r).erreur; }

    public static ByteBuffer shaderc_result_get_bytes(long r) { return resultats.get(r).octets; }

    public static void shaderc_result_release(long r) {
        Resultat x = resultats.remove(r);
        if (x != null && x.octets != null) MemoryUtil.memFree(x.octets);
    }
}
