package ps4;

import java.awt.*;
import java.awt.image.BufferedImage;
import java.util.Locale;

/** « Écran » de Java (java.awt.graphicsenv) : sert seulement à dessiner dans des images.
 *  Pas de texte : aucune police n'est fournie (voir Dessin). */
public final class Ecran extends GraphicsEnvironment {
    public GraphicsDevice[] getScreenDevices() { throw new HeadlessException(); }
    public GraphicsDevice getDefaultScreenDevice() { throw new HeadlessException(); }
    public Graphics2D createGraphics(BufferedImage image) {
        if (image == null) throw new NullPointerException("BufferedImage cannot be null");
        return new Dessin(new sun.java2d.SunGraphics2D(sun.java2d.SurfaceData.getPrimarySurfaceData(image), Color.WHITE, Color.BLACK, null));
    }
    public Font[] getAllFonts() { return new Font[0]; }
    public String[] getAvailableFontFamilyNames() { return new String[0]; }
    public String[] getAvailableFontFamilyNames(Locale l) { return new String[0]; }
}
