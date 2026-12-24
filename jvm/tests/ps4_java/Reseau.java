import java.io.*;
import java.net.*;
import java.nio.ByteBuffer;
import java.nio.channels.*;

/** Sélecteur de java.nio, réveil depuis un autre thread, sockets locales. */
public class Reseau {
    public static void main(String[] a) throws Exception {
        final Selector s = Selector.open();
        System.out.println("selectNow " + s.selectNow());
        long t = System.nanoTime();
        s.select(200);
        long ms = (System.nanoTime() - t) / 1000000;
        System.out.println("attente 200 ms correcte : " + (ms >= 190 && ms < 400));
        for (int i = 0; i < 20; i++) {
            Thread r = new Thread() { public void run() { try { sleep(10); } catch (InterruptedException e) {} s.wakeup(); } };
            r.start(); t = System.nanoTime(); s.select(3000); r.join();
            if ((System.nanoTime() - t) / 1000000 > 1000) { System.out.println("reveil rate"); break; }
        }
        System.out.println("reveils finis");

        ServerSocketChannel ss = ServerSocketChannel.open();
        ss.socket().bind(new InetSocketAddress("127.0.0.1", 0));
        ss.configureBlocking(false);
        ss.register(s, SelectionKey.OP_ACCEPT);
        final int port = ss.socket().getLocalPort();
        Thread client = new Thread() { public void run() {
            try {
                Socket c = new Socket("127.0.0.1", port);
                c.getOutputStream().write("bonjour".getBytes("US-ASCII"));
                byte[] b = new byte[7];
                new DataInputStream(c.getInputStream()).readFully(b);
                System.out.println("client recoit " + new String(b, "US-ASCII"));
                c.close();
            } catch (IOException e) { e.printStackTrace(); }
        } };
        client.start();
        int recus = 0;
        ByteBuffer b = ByteBuffer.allocateDirect(64);
        for (int tour = 0; tour < 50 && recus < 7; tour++) {
            s.select(500);
            for (SelectionKey k : s.selectedKeys()) {
                if (k.isAcceptable()) {
                    SocketChannel c = ss.accept();
                    if (c != null) { c.configureBlocking(false); c.register(s, SelectionKey.OP_READ); }
                } else if (k.isReadable()) {
                    int n = ((SocketChannel) k.channel()).read(b);
                    if (n > 0) recus += n;
                    if (recus == 7) { b.flip(); ((SocketChannel) k.channel()).write(b); }
                }
            }
            s.selectedKeys().clear();
        }
        client.join(3000);
        System.out.println("serveur recoit " + recus);
    }
}
