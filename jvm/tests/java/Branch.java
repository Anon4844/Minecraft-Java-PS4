/* Branchements, comparaisons, boucles et arithmétique entière. */
public class Branch {
    static int fib(int n) {
        return n < 2 ? n : fib(n - 1) + fib(n - 2);
    }

    static int gcd(int a, int b) {
        while (b != 0) {
            int t = a % b;
            a = b;
            b = t;
        }
        return a;
    }

    static void compare(int a, int b) {
        System.out.println((a == b) + " " + (a != b) + " " + (a < b) + " "
                + (a >= b) + " " + (a > b) + " " + (a <= b));
    }

    static void sign(int a) {
        if (a == 0) System.out.println("zero");
        if (a != 0) System.out.println("non nul");
        if (a < 0) System.out.println("negatif");
        if (a >= 0) System.out.println("positif ou nul");
        if (a > 0) System.out.println("positif");
        if (a <= 0) System.out.println("negatif ou nul");
    }

    static void refs(String a, String b) {
        System.out.println(a == null);
        System.out.println(a != null);
        System.out.println(a == b);
        System.out.println(a != b);
    }

    public static void main(String[] args) {
        compare(1, 2);
        compare(2, 1);
        compare(-3, -3);
        compare(Integer.MIN_VALUE, Integer.MAX_VALUE);
        sign(-5);
        sign(0);
        sign(5);
        refs(null, null);
        refs("x", "x");
        refs("x", "y");
        refs("x", null);
        System.out.println(fib(15));
        System.out.println(gcd(1071, 462));

        int total = 0;
        for (int i = 10; i > -10; i -= 3) {
            if (i == 4) continue;
            if (i < -6) break;
            total += i;
        }
        total += 1000;
        total -= 30000;
        System.out.println(total);

        int n = 0;
        do {
            n++;
        } while (n < 100000);
        System.out.println(n);

        int min = Integer.MIN_VALUE, m1 = -1;
        System.out.println(min / m1);
        System.out.println(min % m1);
        System.out.println(-min);
        System.out.println(-7 / (n - 99998));
        System.out.println(-7 % (n - 99998));
        System.out.println((min >> 4) + " " + (min >>> 4) + " " + (m1 << 33));
        System.out.println((n & 255) + " " + (n | 255) + " " + (n ^ m1));
        System.out.println(n > 5 && total < 0 || n == 0);
    }
}
