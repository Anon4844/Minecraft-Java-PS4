import org.lwjgl.glfw.GLFW;
import org.lwjgl.opengl.GL;
import org.lwjgl.opengl.GL11;

/** Essai de la couche GLFW sans Minecraft : un « menu » qui écrit ce qu'on tape, puis une « partie ». */
public class Glfw {
    static String texte = "";
    static boolean jeu;
    static long f;
    public static void main(String[] a) {
        GLFW.glfwInit();
        f = GLFW.glfwCreateWindow(1280, 720, "essai", 0, 0);
        GLFW.glfwMakeContextCurrent(f);
        GL.createCapabilities();
        GLFW.glfwSetCharModsCallback(f, (w, c, m) -> { texte += (char) c; System.out.println("manette-essai: car " + c + " -> " + texte); });
        GLFW.glfwSetKeyCallback(f, (w, k, sc, etat, m) -> {
            System.out.println("manette-essai: touche " + k + " " + etat + (jeu ? " (jeu)" : " (menu)"));
            if (etat == 1 && jeu && k == 'T') mode(false);              // la discussion s'ouvre
            else if (etat == 1 && !jeu && k == GLFW.GLFW_KEY_ENTER) mode(true);
        });
        long debut = System.currentTimeMillis();
        while (System.currentTimeMillis() - debut < 45000) {
            GL11.glClearColor(jeu ? .1f : .2f, jeu ? .4f : .2f, jeu ? .2f : .35f, 1);
            GL11.glClear(GL11.GL_COLOR_BUFFER_BIT);
            GLFW.glfwSwapBuffers(f);
            GLFW.glfwPollEvents();
        }
        System.out.println("manette-essai: fin, texte = " + texte);
        System.exit(0);
    }
    static void mode(boolean g) { jeu = g; GLFW.glfwSetInputMode(f, GLFW.GLFW_CURSOR, g ? GLFW.GLFW_CURSOR_DISABLED : GLFW.GLFW_CURSOR_NORMAL); }
}
