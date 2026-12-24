import java.io.*;
import java.util.Arrays;
public class Fichiers {
    public static void main(String[] a) throws Exception {
        for (String p : new String[] {"/app0", "/app0/classes", "/app0/classes/Bonjour.class", "/app0/absent"}) {
            File f = new File(p);
            System.out.println(p + " existe=" + f.exists() + " dossier=" + f.isDirectory()
                + " fichier=" + f.isFile() + " taille=" + (f.isFile() ? f.length() : -1) + " canonique=" + f.getCanonicalPath());
        }
        System.out.println(Arrays.toString(new File("/app0/classes").list() == null ? null : new File("/app0/classes").list().length > 0 ? new String[]{"liste ok"} : new String[0]));
        System.out.println("url " + new File("/app0/classes").toURI());
    }
}
