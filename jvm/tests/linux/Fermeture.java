import java.net.*; import java.nio.*; import java.nio.channels.*; import java.util.concurrent.*;
/** Fermer une connexion qu'un autre fil écoute (Simple Voice Chat en quittant un monde) : pas d'erreur, et le fil qui écoute s'en va. */
public class Fermeture {
    interface Ecoute { void faire() throws Exception; }
    static boolean tout = true;
    static void essai(String nom, Ecoute ecoute, AutoCloseable c) {
        CountDownLatch fini = new CountDownLatch(1); String e = "";
        Thread t = new Thread(() -> { try { ecoute.faire(); } catch (Throwable x) { } fini.countDown(); }); t.setDaemon(true); t.start();
        long d = System.nanoTime(); boolean ok;
        try { Thread.sleep(300); d = System.nanoTime(); CompletableFuture<String> f = CompletableFuture.supplyAsync(() -> { try { c.close(); return ""; } catch (Throwable x) { return " " + x; } });
            e = f.get(4, TimeUnit.SECONDS); ok = e.isEmpty() && fini.await(3, TimeUnit.SECONDS); } catch (Throwable x) { e = " " + x; ok = false; }
        tout &= ok; System.out.println("FERMETURE " + nom + " : " + (ok ? "bon" : "ECHEC") + " (" + (System.nanoTime() - d) / 1000000 + " ms)" + e);
    }
    public static void main(String[] a) throws Exception {
        DatagramSocket u = new DatagramSocket(); essai("udp", () -> { for (;;) u.receive(new DatagramPacket(new byte[99], 99)); }, u);
        DatagramSocket v = new DatagramSocket(); v.setSoTimeout(60000); essai("udp avec delai", () -> { for (;;) v.receive(new DatagramPacket(new byte[99], 99)); }, v);
        DatagramChannel w = DatagramChannel.open().bind(null); essai("canal udp", () -> { for (;;) w.receive(ByteBuffer.allocate(99)); }, w);
        ServerSocket s = new ServerSocket(0, 5, InetAddress.getByName("127.0.0.1")); Socket c = new Socket("127.0.0.1", s.getLocalPort()), d = s.accept();
        essai("tcp", () -> c.getInputStream().read(), c); d.close(); essai("attente tcp", () -> s.accept(), s);
        DatagramSocket apres = new DatagramSocket(0), vers = new DatagramSocket(); apres.setSoTimeout(2000); vers.send(new DatagramPacket(new byte[] { 7 }, 1, InetAddress.getByName("127.0.0.1"), apres.getLocalPort()));
        DatagramPacket p = new DatagramPacket(new byte[9], 9); apres.receive(p); tout &= p.getLength() == 1 && p.getData()[0] == 7; apres.close(); vers.close();
        System.out.println(tout ? "NATIFS OK" : "NATIFS 1 echec"); System.exit(0);
    }
}
