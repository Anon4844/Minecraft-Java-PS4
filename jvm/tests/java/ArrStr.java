public class ArrStr {
    private final int[] values = {1, 2, 3};
    private String name = "arr";

    static String join(String[] parts) {
        StringBuilder sb = new StringBuilder();
        for (String p : parts) {
            sb.append(p).append(';');
        }
        return sb.toString();
    }

    int first() {
        return values[0];
    }

    public static void main(String[] args) {
        String[] parts = {"a", "b"};
        System.out.println(join(parts) + new ArrStr().first());
    }
}
