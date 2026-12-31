package ps4;

/** Dessin dans une image, sans police : tout passe à Java2D, sauf le texte, qui n'est pas tracé (Minecraft 1.0 à 1.5 en écrit dans sa texture d'erreur). */
final class Dessin extends java.awt.Graphics2D {
    private final java.awt.Graphics2D g;
    Dessin(java.awt.Graphics2D g) { this.g = g; }
    public java.awt.Graphics create() { return new Dessin((java.awt.Graphics2D) g.create()); }
    public java.awt.FontMetrics getFontMetrics(java.awt.Font f) { return new Mesures(f); }
    private static final class Mesures extends java.awt.FontMetrics {
        Mesures(java.awt.Font f) { super(f); }
        public int getAscent() { return font.getSize(); }
        public int charWidth(char c) { return font.getSize() * 3 / 5; }
        public int charWidth(int c) { return font.getSize() * 3 / 5; }
        public int charsWidth(char[] d, int o, int n) { return n * charWidth('a'); }
        public int stringWidth(String s) { return s.length() * charWidth('a'); }
    }
    public boolean drawImage(java.awt.Image a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, java.awt.Color a9, java.awt.image.ImageObserver a10) { return g.drawImage(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
    public boolean drawImage(java.awt.Image a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, java.awt.image.ImageObserver a9) { return g.drawImage(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
    public boolean drawImage(java.awt.Image a0, int a1, int a2, int a3, int a4, java.awt.Color a5, java.awt.image.ImageObserver a6) { return g.drawImage(a0, a1, a2, a3, a4, a5, a6); }
    public boolean drawImage(java.awt.Image a0, int a1, int a2, int a3, int a4, java.awt.image.ImageObserver a5) { return g.drawImage(a0, a1, a2, a3, a4, a5); }
    public boolean drawImage(java.awt.Image a0, int a1, int a2, java.awt.Color a3, java.awt.image.ImageObserver a4) { return g.drawImage(a0, a1, a2, a3, a4); }
    public boolean drawImage(java.awt.Image a0, int a1, int a2, java.awt.image.ImageObserver a3) { return g.drawImage(a0, a1, a2, a3); }
    public boolean drawImage(java.awt.Image a0, java.awt.geom.AffineTransform a1, java.awt.image.ImageObserver a2) { return g.drawImage(a0, a1, a2); }
    public boolean hit(java.awt.Rectangle a0, java.awt.Shape a1, boolean a2) { return g.hit(a0, a1, a2); }
    public java.awt.Color getBackground() { return g.getBackground(); }
    public java.awt.Color getColor() { return g.getColor(); }
    public java.awt.Composite getComposite() { return g.getComposite(); }
    public java.awt.font.FontRenderContext getFontRenderContext() { return g.getFontRenderContext(); }
    public java.awt.Font getFont() { return g.getFont(); }
    public java.awt.geom.AffineTransform getTransform() { return g.getTransform(); }
    public java.awt.GraphicsConfiguration getDeviceConfiguration() { return g.getDeviceConfiguration(); }
    public java.awt.Paint getPaint() { return g.getPaint(); }
    public java.awt.Rectangle getClipBounds() { return g.getClipBounds(); }
    public java.awt.RenderingHints getRenderingHints() { return g.getRenderingHints(); }
    public java.awt.Shape getClip() { return g.getClip(); }
    public java.awt.Stroke getStroke() { return g.getStroke(); }
    public java.lang.Object getRenderingHint(java.awt.RenderingHints.Key a0) { return g.getRenderingHint(a0); }
    public void addRenderingHints(java.util.Map<?, ?> a0) { g.addRenderingHints(a0); }
    public void clearRect(int a0, int a1, int a2, int a3) { g.clearRect(a0, a1, a2, a3); }
    public void clip(java.awt.Shape a0) { g.clip(a0); }
    public void clipRect(int a0, int a1, int a2, int a3) { g.clipRect(a0, a1, a2, a3); }
    public void copyArea(int a0, int a1, int a2, int a3, int a4, int a5) { g.copyArea(a0, a1, a2, a3, a4, a5); }
    public void dispose() { g.dispose(); }
    public void drawArc(int a0, int a1, int a2, int a3, int a4, int a5) { g.drawArc(a0, a1, a2, a3, a4, a5); }
    public void drawGlyphVector(java.awt.font.GlyphVector a0, float a1, float a2) {  }
    public void drawImage(java.awt.image.BufferedImage a0, java.awt.image.BufferedImageOp a1, int a2, int a3) { g.drawImage(a0, a1, a2, a3); }
    public void draw(java.awt.Shape a0) { g.draw(a0); }
    public void drawLine(int a0, int a1, int a2, int a3) { g.drawLine(a0, a1, a2, a3); }
    public void drawOval(int a0, int a1, int a2, int a3) { g.drawOval(a0, a1, a2, a3); }
    public void drawPolygon(int[] a0, int[] a1, int a2) { g.drawPolygon(a0, a1, a2); }
    public void drawPolyline(int[] a0, int[] a1, int a2) { g.drawPolyline(a0, a1, a2); }
    public void drawRenderableImage(java.awt.image.renderable.RenderableImage a0, java.awt.geom.AffineTransform a1) { g.drawRenderableImage(a0, a1); }
    public void drawRenderedImage(java.awt.image.RenderedImage a0, java.awt.geom.AffineTransform a1) { g.drawRenderedImage(a0, a1); }
    public void drawRoundRect(int a0, int a1, int a2, int a3, int a4, int a5) { g.drawRoundRect(a0, a1, a2, a3, a4, a5); }
    public void drawString(java.lang.String a0, float a1, float a2) {  }
    public void drawString(java.lang.String a0, int a1, int a2) {  }
    public void drawString(java.text.AttributedCharacterIterator a0, float a1, float a2) {  }
    public void drawString(java.text.AttributedCharacterIterator a0, int a1, int a2) {  }
    public void fillArc(int a0, int a1, int a2, int a3, int a4, int a5) { g.fillArc(a0, a1, a2, a3, a4, a5); }
    public void fill(java.awt.Shape a0) { g.fill(a0); }
    public void fillOval(int a0, int a1, int a2, int a3) { g.fillOval(a0, a1, a2, a3); }
    public void fillPolygon(int[] a0, int[] a1, int a2) { g.fillPolygon(a0, a1, a2); }
    public void fillRect(int a0, int a1, int a2, int a3) { g.fillRect(a0, a1, a2, a3); }
    public void fillRoundRect(int a0, int a1, int a2, int a3, int a4, int a5) { g.fillRoundRect(a0, a1, a2, a3, a4, a5); }
    public void rotate(double a0) { g.rotate(a0); }
    public void rotate(double a0, double a1, double a2) { g.rotate(a0, a1, a2); }
    public void scale(double a0, double a1) { g.scale(a0, a1); }
    public void setBackground(java.awt.Color a0) { g.setBackground(a0); }
    public void setClip(int a0, int a1, int a2, int a3) { g.setClip(a0, a1, a2, a3); }
    public void setClip(java.awt.Shape a0) { g.setClip(a0); }
    public void setColor(java.awt.Color a0) { g.setColor(a0); }
    public void setComposite(java.awt.Composite a0) { g.setComposite(a0); }
    public void setFont(java.awt.Font a0) { g.setFont(a0); }
    public void setPaint(java.awt.Paint a0) { g.setPaint(a0); }
    public void setPaintMode() { g.setPaintMode(); }
    public void setRenderingHint(java.awt.RenderingHints.Key a0, java.lang.Object a1) { g.setRenderingHint(a0, a1); }
    public void setRenderingHints(java.util.Map<?, ?> a0) { g.setRenderingHints(a0); }
    public void setStroke(java.awt.Stroke a0) { g.setStroke(a0); }
    public void setTransform(java.awt.geom.AffineTransform a0) { g.setTransform(a0); }
    public void setXORMode(java.awt.Color a0) { g.setXORMode(a0); }
    public void shear(double a0, double a1) { g.shear(a0, a1); }
    public void transform(java.awt.geom.AffineTransform a0) { g.transform(a0); }
    public void translate(double a0, double a1) { g.translate(a0, a1); }
    public void translate(int a0, int a1) { g.translate(a0, a1); }
}
