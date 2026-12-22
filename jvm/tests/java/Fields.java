public class Fields {
    static int counter = 7;
    int x;
    private String label;
    static final String NAME = "fields";

    public Fields(int x) {
        this.x = x;
        this.label = "f" + x;
    }

    int getX() {
        return x;
    }

    static void bump() {
        counter++;
    }

    public static void main(String[] args) {
        Fields f = new Fields(3);
        bump();
        System.out.println(f.getX() + counter + NAME + f.label);
    }
}
