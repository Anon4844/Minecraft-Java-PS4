package java.util;

import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;

/**
 * PS4 : Architectury (dans la moitié des gros packs) refait, à chaque événement de chaque créature, toute la recherche de la méthode à appeler
 * (lookup, unreflect, bindTo, invokeWithArguments) : un quart du fil serveur dans Slimes Adventure. Au chargement de sa classe EventFactory,
 * ces quatre appels deviennent un seul, appeler(), qui garde la recherche déjà faite. Le fichier du mod n'est pas touché.
 */
public final class Ps4Appels {
    private Ps4Appels() { }

    public static Object appeler(Method m, Object cible, Object[] args) throws Throwable {
        if (!m.isAccessible()) m.setAccessible(true);
        try { return m.invoke(cible, args); }
        catch (InvocationTargetException e) { throw e.getCause() == null ? e : e.getCause(); }
    }

    /** La classe retouchée, ou null si elle n'a pas la forme attendue : elle reste alors telle quelle. */
    public static byte[] ps4(byte[] b, int off, int n) {
        try {
            int p = off + 10, nb = u2(b, off + 8), i, fin, code = -1;
            for (i = 1; i < nb; i++) switch (b[p]) {
                case 1: p += 3 + u2(b, p + 1); break;
                case 3: case 4: case 9: case 10: case 11: case 12: case 17: case 18: p += 5; break;
                case 5: case 6: p += 9; i++; break;
                case 7: case 8: case 16: case 19: case 20: p += 3; break;
                case 15: p += 4; break;
                default: return null;
            }
            fin = p;
            for (i = fin; i + 16 <= off + n; i++)      // invokestatic, aload_1, invokevirtual, aload_0, invokevirtual, aload_2, invokevirtual, areturn : seize octets, toute la méthode
                if (b[i] == (byte) 0xb8 && b[i + 3] == 0x2b && b[i + 4] == (byte) 0xb6 && b[i + 7] == 0x2a && b[i + 8] == (byte) 0xb6 && b[i + 11] == 0x2c && b[i + 12] == (byte) 0xb6 && b[i + 15] == (byte) 0xb0
                    && u2(b, i - 4) == 0 && u2(b, i - 2) == 16) { if (code >= 0) return null; code = i; }
            if (code < 0 || nb > 65000) return null;
            java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream(n + 200);
            java.io.DataOutputStream d = new java.io.DataOutputStream(o);
            d.write(b, off, 8); d.writeShort(nb + 6); d.write(b, off + 10, fin - off - 10);
            d.writeByte(1); d.writeUTF("java/util/Ps4Appels"); d.writeByte(7); d.writeShort(nb);                                    // nb, nb + 1
            d.writeByte(1); d.writeUTF("appeler"); d.writeByte(1); d.writeUTF("(Ljava/lang/reflect/Method;Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/Object;");
            d.writeByte(12); d.writeShort(nb + 2); d.writeShort(nb + 3); d.writeByte(10); d.writeShort(nb + 1); d.writeShort(nb + 4);      // nb + 4, nb + 5
            d.write(b, fin, code - 8 - fin); d.writeShort(Math.max(3, u2(b, code - 8))); d.write(b, code - 6, 6);
            for (i = 0; i < 9; i++) d.writeByte(0);
            d.write(new byte[] { 0x2b, 0x2a, 0x2c, (byte) 0xb8 }); d.writeShort(nb + 5); d.writeByte(0xb0);
            d.write(b, code + 16, off + n - code - 16);
            return o.toByteArray();
        } catch (Exception e) { return null; }
    }
    private static int u2(byte[] b, int i) { return (b[i] & 255) << 8 | b[i + 1] & 255; }
}
