/* Tableaux d'entiers. */
public class Arr {
    static int[] shared = {5, -2, 9, 0, 7, -8};

    static void sort(int[] a) {
        for (int i = 0; i < a.length; i++) {
            for (int j = i + 1; j < a.length; j++) {
                if (a[j] < a[i]) {
                    int t = a[i];
                    a[i] = a[j];
                    a[j] = t;
                }
            }
        }
    }

    static String show(int[] a) {
        StringBuilder sb = new StringBuilder();
        for (int v : a) {
            sb.append(v).append(" ");
        }
        return sb.toString();
    }

    static int[] squares(int n) {
        int[] r = new int[n];
        for (int i = 0; i < n; i++) r[i] = i * i;
        return r;
    }

    public static void main(String[] args) {
        System.out.println(show(new int[4]));
        System.out.println(show(squares(8)));
        System.out.println(new int[0].length);
        sort(shared);
        System.out.println(show(shared));

        int[] a = squares(5);
        int[] alias = a;
        alias[2] += 100;
        a[3]++;
        int old = a[4]--;
        int chained = a[0] = a[1] = 42;
        System.out.println(show(a) + old + " " + chained);
        System.out.println(a == alias);
        System.out.println(a == squares(5));

        /* crible d'Ératosthène */
        int[] composite = new int[1000];
        int count = 0;
        for (int i = 2; i < composite.length; i++) {
            if (composite[i] != 0) continue;
            count++;
            for (int j = i + i; j < composite.length; j += i) composite[j] = 1;
        }
        System.out.println(count);
    }
}
