/* java/lang/String : length, charAt, substring. */
public class Jdk2 {
    public static void main(String[] args) {
        String s = "Minecraft PS4";
        System.out.println(s.length());
        /* println(int) : le code du caractère, sans surcharge char. */
        int first = s.charAt(0);
        System.out.println(first);
        System.out.println(s.substring(0, 9));
        System.out.println(s.substring(10));
        int sum = 0;
        for (int i = 0; i < s.length(); i++) {
            sum += s.charAt(i);
        }
        System.out.println(sum);
    }
}
