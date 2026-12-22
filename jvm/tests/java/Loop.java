public class Loop {
    static int sumTo(int n) {
        int total = 0;
        for (int i = 1; i <= n; i++) {
            total += i;
        }
        return total;
    }

    public static void main(String[] args) {
        int acc = 0;
        for (int i = 0; i < 10; i++) {
            if (i % 2 == 0) {
                acc += i;
            }
        }
        System.out.println(sumTo(acc));
    }
}
