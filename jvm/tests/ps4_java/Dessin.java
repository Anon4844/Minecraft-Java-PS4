import java.awt.*;
import java.awt.geom.*;
import java.awt.image.BufferedImage;
import java.io.*;

/** Dessin Java2D dans une image, et chemins relatifs au dossier user.dir. */
public class Dessin {
    static int rates;
    static void v(String quoi, int lu, int attendu) {
        if (lu != attendu) { rates++; System.out.println("ECHEC " + quoi + " : " + Integer.toHexString(lu) + " au lieu de " + Integer.toHexString(attendu)); }
    }
    public static void main(String[] a) throws Exception {
        BufferedImage i = new BufferedImage(64, 64, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g = i.createGraphics();
        g.setBackground(Color.WHITE); g.clearRect(0, 0, 64, 64); v("fond", i.getRGB(5, 5), 0xffffffff);
        g.setColor(Color.RED); g.fillRect(0, 0, 16, 16); v("rectangle", i.getRGB(8, 8), 0xffff0000);
        g.setColor(new Color(0, 0, 0, 128)); g.fillRect(0, 0, 8, 8); v("transparence", i.getRGB(4, 4), 0xff7f0000);
        BufferedImage p = new BufferedImage(2, 2, BufferedImage.TYPE_INT_ARGB);
        p.setRGB(0, 0, 0xff00ff00); p.setRGB(1, 1, 0xff0000ff);
        g.drawImage(p, 20, 20, 16, 16, null); v("agrandi vert", i.getRGB(22, 22), 0xff00ff00); v("agrandi bleu", i.getRGB(33, 33), 0xff0000ff); v("agrandi vide", i.getRGB(33, 22), 0xffffffff);
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        g.setColor(Color.BLUE); g.fill(new Ellipse2D.Float(40, 40, 20, 20)); v("disque", i.getRGB(50, 50), 0xff0000ff);
        g.rotate(Math.PI / 2, 32, 32); g.drawImage(p, 0, 0, null); v("rotation", i.getRGB(63, 0), 0xff00ff00);
        g.dispose();
        new File("logs/x").mkdirs();
        FileWriter w = new FileWriter("logs/x/essai.txt"); w.write("bonjour"); w.close();
        File f = new File(System.getProperty("user.dir"), "logs/x/essai.txt");
        v("chemin relatif", (int) f.length(), 7);
        RandomAccessFile r = new RandomAccessFile("logs/essai2.txt", "rw"); r.write(1); r.close();
        if (!new File("logs/essai2.txt").renameTo(new File("logs/essai3.txt"))) v("renommer", 0, 1);
        v("liste", new File("logs").list().length, 2);
        v("nio", java.nio.file.Files.readAllBytes(java.nio.file.Paths.get("logs/x/essai.txt")).length, 7);
        if (!f.getCanonicalPath().equals(new File("logs/x/essai.txt").getCanonicalPath())) v("canonique", 0, 1);
        if (!new File("logs/essai3.txt").delete() || new File("logs/essai3.txt").exists()) v("supprimer", 0, 1);
        System.out.println(rates == 0 ? "dessin : ok" : "dessin : " + rates + " echecs");
    }
}
