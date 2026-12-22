/* Objets, champs d'instance et statiques, liste chaînée. */
public class Obj {
    static int created;
    static final int LIMIT = 70000;
    static final String TITLE = "obj";
    static Obj last;

    private int value;
    private boolean flag;
    String name;
    int[] data;
    Obj next;

    static {
        created = 100;
    }

    Obj(int value, Obj next) {
        this.value = value;
        this.next = next;
        created++;
        last = this;
    }

    Obj(int value) {
        this(value, null);
        name = "n" + value;
        data = new int[] {value, value * 2};
    }

    private int secret() {
        return value * 3;
    }

    int next() {
        return value++;
    }

    Obj add(int n) {
        value += n;
        flag = !flag;
        return this;
    }

    int sum() {
        return next == null ? value : value + next.sum();
    }

    public static void main(String[] args) {
        Obj a = new Obj(3);
        Obj b = new Obj(10);
        System.out.println(a.name + " " + b.name + " " + a.data[1] + " " + b.data[1]);
        System.out.println(a.secret() + " " + b.secret());
        System.out.println(a.next() + " " + a.value + " " + b.value);
        a.add(5).add(6).add(7);
        System.out.println(a.value + " " + a.flag + " " + b.flag);
        System.out.println(created + " " + LIMIT + " " + TITLE);

        Obj list = null;
        for (int i = 1; i <= 50; i++) {
            list = new Obj(i, list);
        }
        System.out.println(list.sum());
        System.out.println(list.name);
        System.out.println(last == list);
        System.out.println(a == b);
        System.out.println(created);
    }
}
