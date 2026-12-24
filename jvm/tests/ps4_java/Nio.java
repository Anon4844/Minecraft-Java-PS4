import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.file.*;
import static java.nio.file.StandardOpenOption.*;

/** java.nio.file : création, troncature, ajout et erreurs (constantes de Linux traduites pour la PS4). */
public class Nio {
    static int fautes;
    static void v(String quoi, boolean ok) { if (!ok) fautes++; System.out.println((ok ? "ok    " : "FAUTE ") + quoi); }
    static String lire(Path p) throws Exception { return new String(Files.readAllBytes(p), "UTF-8"); }
    interface Acte { void faire() throws Exception; }
    static void erreur(String quoi, Class<?> c, Acte a) {
        try { a.faire(); v(quoi + " : aucune erreur", false); } catch (Exception e) { v(quoi + " : " + e.getClass().getSimpleName(), c.isInstance(e)); }
    }
    public static void main(String[] a) throws Exception {
        final Path d = Paths.get("/data/nio"), f = d.resolve("f.txt"), g = d.resolve("g.txt"), s = d.resolve("a/b/c");
        if (Files.exists(d)) for (Object p : Files.walk(d).sorted(java.util.Comparator.reverseOrder()).toArray()) Files.delete((Path) p);
        Files.createDirectories(s);
        Files.createFile(f); v("creer", Files.size(f) == 0);
        erreur("creer un fichier present", FileAlreadyExistsException.class, () -> Files.createFile(f));
        Files.write(f, "abcdef".getBytes()); v("ecrire", lire(f).equals("abcdef"));
        Files.write(f, "xy".getBytes()); v("remplacer (" + lire(f) + ")", lire(f).equals("xy"));
        Files.write(f, "123".getBytes(), APPEND); v("ajouter (" + lire(f) + ")", lire(f).equals("xy123"));
        erreur("CREATE_NEW sur un fichier present", FileAlreadyExistsException.class, () -> Files.write(f, new byte[1], CREATE_NEW));
        erreur("lire un absent", NoSuchFileException.class, () -> Files.readAllBytes(g));
        erreur("supprimer un dossier plein", DirectoryNotEmptyException.class, () -> Files.delete(d));
        erreur("supprimer un absent", NoSuchFileException.class, () -> Files.delete(g));
        Files.copy(f, g); erreur("copier sur un present", FileAlreadyExistsException.class, () -> Files.copy(f, g));
        Files.write(g, "remplace".getBytes()); Files.copy(f, g, StandardCopyOption.REPLACE_EXISTING); v("copier en remplacant", lire(g).equals("xy123"));
        Files.move(g, f, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE); v("deplacer", lire(f).equals("xy123") && !Files.exists(g));
        try (FileChannel c = FileChannel.open(f, READ, WRITE)) { c.write(ByteBuffer.wrap("Z".getBytes()), 1); c.truncate(3); c.force(true); }
        v("canal", lire(f).equals("xZ1"));
        Path t = Files.createTempFile(d, "t", ".tmp"); v("fichier temporaire", Files.exists(t));
        v("parcourir", Files.walk(d).count() == 6);
        System.out.println(fautes == 0 ? "nio : ok" : "nio : ECHEC " + fautes);
    }
}
