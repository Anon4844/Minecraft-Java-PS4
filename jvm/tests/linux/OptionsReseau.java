import java.net.*; import java.util.*;
/** Options de prises que les bibliothèques des mods (Apache HttpClient, Netty) demandent : aucune ne doit lever d'erreur. */
public class OptionsReseau {
    interface O { void faire(Socket s) throws Exception; }
    static int echecs;
    static void essai(String n, O o) throws Exception {
        for (int m = 0; m < 2; m++) { ServerSocket e = new ServerSocket(0, 5, InetAddress.getByName("127.0.0.1")); Socket s = new Socket();
            if (m == 1) s.connect(e.getLocalSocketAddress());
            try { o.faire(s); if (m == 0) s.connect(e.getLocalSocketAddress()); System.out.println("OPTION " + n + (m == 1 ? " (connectee)" : "") + " : bon"); }
            catch (Exception x) { echecs++; System.out.println("OPTION " + n + (m == 1 ? " (connectee)" : "") + " : ECHEC " + x); } s.close(); e.close(); }
    }
    public static void main(String[] a) throws Exception {
        essai("reuse faux", s -> s.setReuseAddress(false)); essai("reuse vrai", s -> s.setReuseAddress(true)); essai("lire reuse", s -> s.getReuseAddress());
        essai("nodelay", s -> s.setTcpNoDelay(true)); essai("keepalive", s -> s.setKeepAlive(true)); essai("linger", s -> { s.setSoLinger(true, 2); s.getSoLinger(); }); essai("sans linger", s -> s.setSoLinger(false, 0));
        essai("envoi", s -> { s.setSendBufferSize(65536); s.getSendBufferSize(); }); essai("reception", s -> { s.setReceiveBufferSize(65536); s.getReceiveBufferSize(); }); essai("trafic", s -> { s.setTrafficClass(0x18); s.getTrafficClass(); }); essai("urgent", s -> s.setOOBInline(true)); essai("delai", s -> s.setSoTimeout(5000));
        for (String n : new String[] { "diffusion", "reuse", "trafic", "tampons", "multidiffusion" }) try { DatagramSocket d = n.equals("multidiffusion") ? new MulticastSocket(0) : new DatagramSocket();
            switch (n) { case "diffusion": d.setBroadcast(true); break; case "reuse": d.setReuseAddress(false); d.setReuseAddress(true); break; case "trafic": d.setTrafficClass(8); break; case "tampons": d.setSendBufferSize(65536); d.setReceiveBufferSize(65536); break; default: ((MulticastSocket) d).setTimeToLive(3); }
            d.close(); System.out.println("OPTION udp " + n + " : bon"); } catch (Exception x) { echecs++; System.out.println("OPTION udp " + n + " : ECHEC " + x); }
        System.out.println(echecs == 0 ? "NATIFS OK" : "NATIFS " + 1 + " echec, options " + echecs); System.exit(0);
    }
}
