package ps4;

import java.io.IOException;
import java.lang.reflect.Field;
import java.net.URI;
import java.nio.file.*;
import java.nio.file.spi.FileSystemProvider;
import java.util.*;

/**
 * Java 8, écran partagé : Minecraft et Forge ouvrent leurs jars comme des dossiers, et Java refuse d'ouvrir deux fois le même. Le second jeu restait sans
 * recettes (1.12.2) ou ne démarrait pas (Forge 1.16.5). Chaque joueur a ici son registre, reconnu au groupe de fils « Joueur 2 ».
 */
public class ZipADeux extends com.sun.nio.zipfs.ZipFileSystemProvider {
    static final String GROUPE = "Joueur 2";
    private final Map<Path, FileSystem> second = new HashMap<>();

    static void installer() {
        try {
            List<FileSystemProvider> l = new ArrayList<>();
            for (FileSystemProvider p : FileSystemProvider.installedProviders()) l.add(p.getScheme().equals("jar") ? new ZipADeux() : p);
            Field c = FileSystemProvider.class.getDeclaredField("installedProviders");
            c.setAccessible(true); c.set(null, Collections.unmodifiableList(l));
        } catch (Throwable t) { System.out.println("duo: un zip par joueur, impossible : " + t); }
    }
    static boolean deux() {
        for (ThreadGroup g = Thread.currentThread().getThreadGroup(); g != null; g = g.getParent()) if (g.getName().equals(GROUPE)) return true;
        return false;
    }
    private FileSystem sien(URI u) {
        if (!deux()) return null;
        synchronized (second) { Path p = uriToPath(u).toAbsolutePath().normalize(); FileSystem f = second.get(p); if (f != null && !f.isOpen()) { second.remove(p); f = null; } return f; }
    }
    @Override public FileSystem newFileSystem(URI u, Map<String, ?> m) throws IOException {
        if (!deux()) return super.newFileSystem(u, m);
        synchronized (second) {
            if (sien(u) != null) throw new FileSystemAlreadyExistsException();
            Path p = uriToPath(u); FileSystem f = newFileSystem(p, m); second.put(p.toAbsolutePath().normalize(), f); return f;
        }
    }
    @Override public FileSystem getFileSystem(URI u) { FileSystem f = sien(u); return f != null ? f : super.getFileSystem(u); }
    @Override public Path getPath(URI u) {
        FileSystem f = sien(u); String s = u.getSchemeSpecificPart(); int i = s.indexOf("!/");
        return f != null && i >= 0 ? f.getPath(s.substring(i + 1)) : super.getPath(u);
    }
}
