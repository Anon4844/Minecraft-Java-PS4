import java.util.ArrayList;

/* java/util/ArrayList : ajout, lecture, somme (boxing Integer). */
public class Jdk1 {
    public static void main(String[] args) {
        ArrayList<Integer> list = new ArrayList<Integer>();
        /* 20 éléments : force un agrandissement (capacité par défaut 10). */
        for (int i = 1; i <= 20; i++) {
            list.add(i);
        }
        int sum = 0;
        for (int i = 0; i < list.size(); i++) {
            sum += list.get(i);
        }
        System.out.println(list.size());
        System.out.println(sum);
    }
}
