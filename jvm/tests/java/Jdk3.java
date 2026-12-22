/* java/lang/Integer.parseInt, y compris le cas d'erreur. */
public class Jdk3 {
    public static void main(String[] args) {
        int a = Integer.parseInt("1234");
        int b = Integer.parseInt("-234");
        System.out.println(a + b);
        System.out.println(Integer.parseInt("2147483647"));
        try {
            Integer.parseInt("abc");
            System.out.println("pas d'exception");
        } catch (RuntimeException e) {
            System.out.println("exception attrapee");
        }
    }
}
