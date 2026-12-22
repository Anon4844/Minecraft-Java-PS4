/* Exceptions levées par la VM ou par le programme, attrapées ou relancées. */
public class Exc {
    int x;

    static int div(int a, int b) {
        return a / b;
    }

    static int safe(int a, int b) {
        try {
            return div(a, b);
        } catch (ArithmeticException e) {
            System.out.println("attrapee : " + e.getMessage());
            return -1;
        } finally {
            System.out.println("finally");
        }
    }

    static void check(int n) {
        if (n > 2) throw new ArithmeticException("trop grand : " + n);
        System.out.println(n);
    }

    static void index(int[] a, int i) {
        try {
            a[i] = 1;
            System.out.println("ok");
        } catch (ArithmeticException e) {
            System.out.println("mauvais gestionnaire");
        } catch (IndexOutOfBoundsException e) {
            System.out.println(e.getMessage());
        } catch (RuntimeException e) {
            System.out.println("autre exception");
        }
    }

    public static void main(String[] args) {
        System.out.println(safe(7, 2));
        System.out.println(safe(7, 0));
        try {
            System.out.println(5 % (safe(1, 1) - 1));
        } catch (Exception e) {
            System.out.println(e.getMessage());
        }
        try {
            for (int i = 0; i < 10; i++) check(i);
        } catch (ArithmeticException e) {
            System.out.println(e.getMessage());
        }
        int[] a = new int[3];
        index(a, 2);
        index(a, 3);
        index(a, -1);
        index(null, 0);
        try {
            a = new int[-4];
        } catch (NegativeArraySizeException e) {
            System.out.println(e.getMessage());
        }
        try {
            Exc o = null;
            o.x = 4;
        } catch (NullPointerException e) {
            System.out.println("null");
        }
        System.out.println(a.length);
    }
}
