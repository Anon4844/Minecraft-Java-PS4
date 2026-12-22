public class LongDouble {
    static final long BIG = 1234567890123L;
    static final double PI_ISH = 3.14159;

    static long twice(long v) {
        return v * 2L;
    }

    static double half(double d) {
        return d / 2.0;
    }

    public static void main(String[] args) {
        long a = BIG;
        double b = PI_ISH;
        System.out.println(twice(a) + " " + half(b));
    }
}
