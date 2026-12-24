import java.util.*;
/* Gros blocs : créés, rendus, réutilisés ; toujours remplis de zéros au départ. */
public class Memoire {
    public static void main(String[] a) {
        List<int[]> l = new ArrayList<int[]>();
        for (int i = 0; i < 300; i++) l.add(new int[262144]);      /* 300 Mo gardés ensemble */
        for (int i = 0; i < 300; i++) l.get(i)[i] = i;
        int faux = 0;
        for (int i = 0; i < 300; i++) if (l.get(i)[i] != i) faux++;
        l = null;
        for (int i = 0; i < 1500; i++) {
            java.nio.ByteBuffer b = java.nio.ByteBuffer.allocateDirect(4 << 20);
            for (int j = 0; j < b.capacity(); j += 65536) if (b.get(j) != 0) faux++;
            for (int j = 0; j < b.capacity(); j += 65536) b.put(j, (byte) 1);
            ((sun.nio.ch.DirectBuffer) b).cleaner().clean();
        }
        System.out.println("memoire : fautes " + faux);
    }
}
