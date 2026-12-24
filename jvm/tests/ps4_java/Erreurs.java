/* Erreurs que la VM détecte par une faute du processeur : le code compilé ne teste
 * rien à l'avance. Chaque cas est répété pour passer par l'interpréteur, C1 puis C2. */
public class Erreurs {
    static class P { int[] pad = new int[4]; int v; P suivant; }
    static int lire(P p) { return p.v; }
    static int diviser(int a, int b) { return a / b; }
    static long divl(long a, long b) { return a % b; }
    static int prof;
    static void descendre() { prof++; descendre(); }
    public static void main(String[] a) {
        P p = new P(); p.v = 3; int s = 0;
        for (int i = 0; i < 200000; i++) { s += lire(p) + diviser(i, 3) + (int) divl(i, 7); }
        int nul = 0, zero = 0, zerol = 0, pile = 0;
        for (int i = 0; i < 20000; i++) {
            try { lire(i % 2 == 0 ? null : p); } catch (NullPointerException e) { nul++; }
            try { diviser(i, i % 2); } catch (ArithmeticException e) { zero++; }
            try { divl(i, i % 2); } catch (ArithmeticException e) { zerol++; }
        }
        for (int i = 0; i < 20; i++) { prof = 0; try { descendre(); } catch (StackOverflowError e) { if (prof > 1000) pile++; } }
        System.out.println("nul " + nul + " zero " + zero + " " + zerol + " pile " + pile);
        System.out.println(nul == 10000 && zero == 10000 && zerol == 10000 && pile == 20 ? "erreurs : ok" : "erreurs : ECHEC");
    }
}
