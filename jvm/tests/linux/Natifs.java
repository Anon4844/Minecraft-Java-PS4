import java.io.*; import java.lang.reflect.*; import java.net.*; import java.nio.file.*; import java.util.*;
/** Fait travailler les bibliothèques Linux des mods : Natifs DOSSIER_DES_JARS DOSSIER_DE_TRAVAIL */
public class Natifs {
    interface Essai { String faire() throws Throwable; }
    static int rates; static String jars, travail, seul = "";
    static void essai(String nom, Essai e) {
        if(!nom.contains(seul)) return;
        long t = System.nanoTime();
        try { System.out.println("NATIF " + nom + " : bon, " + e.faire() + " (" + (System.nanoTime() - t) / 1000000 + " ms)"); }
        catch(Throwable x) { rates++; while(x.getCause() != null) x = x.getCause(); System.out.println("NATIF " + nom + " : RATE " + x); x.printStackTrace(System.out); }
        System.out.flush();
    }
    static ClassLoader jar(String n) throws Exception { return new URLClassLoader(new URL[] { new File(jars, n).toURI().toURL() }); }
    static String sortir(String jar, String nom) throws Exception {
        Path p = Paths.get(travail, nom.substring(nom.lastIndexOf('/') + 1));
        try(InputStream i = jar(jar).getResourceAsStream(nom)) { Files.copy(i, p, StandardCopyOption.REPLACE_EXISTING); }
        return p.toString();
    }
    static Object appel(Class<?> c, Object o, String n, Object... a) throws Throwable {
        for(Method m : c.getMethods()) if(m.getName().equals(n) && m.getParameterCount() == a.length) try { m.setAccessible(true); return m.invoke(o, a); } catch(IllegalArgumentException e) { }
        throw new NoSuchMethodException(c + "." + n);
    }
    public static void main(String[] a) throws Throwable {
        jars = a[0]; travail = a[1]; if(a.length > 2) seul = a[2]; new File(travail).mkdirs(); System.setProperty("java.io.tmpdir", travail);
        byte[] d = new byte[3000000]; Random r = new Random(5); for(int i = 0; i < d.length; i++) d[i] = (byte)(r.nextInt(6) * r.nextInt(3));
        ClassLoader dh = jar("dh.jar");
        essai("zstd", () -> { Class<?> z = dh.loadClass("dhcomgithubluben.zstd.Zstd"); byte[] c = (byte[])z.getMethod("compress", byte[].class).invoke(null, (Object)d);
            byte[] e = (byte[])z.getMethod("decompress", byte[].class, int.class).invoke(null, c, d.length); if(!Arrays.equals(d, e)) throw new Exception("donnees differentes"); return d.length + " -> " + c.length; });
        essai("lz4", () -> { Class<?> f = dh.loadClass("DistantHorizons.libraries.jpountz.lz4.LZ4Factory"); Object n = f.getMethod("fastestInstance").invoke(null);
            Object co = f.getMethod("fastCompressor").invoke(n), de = f.getMethod("fastDecompressor").invoke(n);
            byte[] c = (byte[])appel(dh.loadClass("DistantHorizons.libraries.jpountz.lz4.LZ4Compressor"), co, "compress", (Object)d);
            byte[] e = (byte[])appel(dh.loadClass("DistantHorizons.libraries.jpountz.lz4.LZ4FastDecompressor"), de, "decompress", c, d.length); if(!Arrays.equals(d, e)) throw new Exception("donnees differentes"); return d.length + " -> " + c.length; });
        essai("sqlite", () -> { File f = new File(travail, "essai.sqlite"); f.delete();
            java.sql.Driver p = (java.sql.Driver)dh.loadClass("dh_sqlite.JDBC").getDeclaredConstructor().newInstance();
            for(int tour = 0; tour < 2; tour++) try(java.sql.Connection c = p.connect("jdbc:dh_sqlite:" + f, new Properties()); java.sql.Statement s = c.createStatement()) {
                if(tour == 0) { s.execute("PRAGMA journal_mode=WAL"); s.execute("CREATE TABLE t(a INTEGER PRIMARY KEY, b BLOB)"); c.setAutoCommit(false);
                    try(java.sql.PreparedStatement q = c.prepareStatement("INSERT INTO t VALUES(?,?)")) { for(int i = 0; i < 2000; i++) { q.setInt(1, i); q.setBytes(2, Arrays.copyOf(d, 500)); q.addBatch(); } q.executeBatch(); } c.commit(); }
                else { java.sql.ResultSet q = s.executeQuery("SELECT count(*), sum(length(b)) FROM t"); q.next(); if(q.getInt(1) != 2000 || q.getInt(2) != 1000000) throw new Exception("relu " + q.getInt(1) + " " + q.getInt(2)); }
            }
            java.sql.Connection[] k = new java.sql.Connection[3];      // comme Distant Horizons : plusieurs bases à la fois, journal ordinaire, tables changées une fois la base créée
            for(int i = 0; i < 3; i++) { File h = new File(travail, "base" + i + ".sqlite"); h.delete(); k[i] = p.connect("jdbc:dh_sqlite:" + h, new Properties()); }
            for(int i = 0; i < 3; i++) try(java.sql.Statement s = k[i].createStatement()) { s.execute("CREATE TABLE a" + i + "(x INTEGER)"); s.execute("CREATE TABLE b(x INTEGER)"); s.execute("INSERT INTO a" + i + " VALUES(" + i + ")"); }
            for(int i = 0; i < 3; i++) try(java.sql.Statement s = k[i].createStatement()) { java.sql.ResultSet q = s.executeQuery("SELECT x FROM a" + i); q.next(); if(q.getInt(1) != i) throw new Exception("bases melangees"); }
            for(java.sql.Connection c : k) c.close();
            return "2000 lignes ecrites et relues, trois bases a la fois"; });
        String[][] im = { { "axiom.jar", "imgui.ImGui", "imgui.library.path" }, { "flashback.jar", "imgui.moulberry90.ImGui", "imgui.library.path" } };
        for(String[] i : im) essai(i[0] + " " + i[1], () -> { ClassLoader c = jar(i[0]); System.setProperty(i[2], travail);
            if(i[0].startsWith("ax")) sortir(i[0], "io/imgui/java/native-bin/libimgui-java64.so"); else sortir(i[0], "com/moulberry/imgui-natives/libimgui-moulberry90-java64.so");
            Class<?> g = c.loadClass(i[1]); appel(g, null, "createContext"); Object io = appel(g, null, "getIO"); appel(io.getClass(), io, "setDisplaySize", 800f, 600f);
            Object po = appel(io.getClass(), io, "getFonts"); try { appel(po.getClass(), po, "addFontDefault"); } catch(NoSuchMethodException e) { } try { appel(po.getClass(), po, "build"); } catch(NoSuchMethodException e) { }
            int points = 0; for(int k = 0; k < 3; k++) { appel(g, null, "newFrame"); appel(g, null, "begin", "Bonjour"); appel(g, null, "text", "PlayStation 4"); appel(g, null, "end"); appel(g, null, "render"); Object dd = appel(g, null, "getDrawData"); points = (Integer)appel(dd.getClass(), dd, "getTotalVtxCount"); }
            if(points == 0) throw new Exception("rien de dessine"); return points + " points dessines"; });
        essai("caxton", () -> { System.load(new File(jars, "caxton.so").getAbsolutePath()); return "chargee"; });
        essai("physique", () -> { ClassLoader c = jar("physique.jar"); System.setProperty("physx.nativeLibLocation", sortir("physique.jar", "de/fabmax/physxjni/linux/libPhysXJniBindings_64.so"));
            Class<?> t = c.loadClass("physx.PxTopLevelFunctions"); int v = (Integer)appel(t, null, "getPHYSICS_VERSION");
            Object al = c.loadClass("physx.common.PxDefaultAllocator").getDeclaredConstructor().newInstance(), er = c.loadClass("physx.common.PxDefaultErrorCallback").getDeclaredConstructor().newInstance();
            Object fo = appel(t, null, "CreateFoundation", v, al, er); if(fo == null) throw new Exception("pas de fondation");
            Object sc = c.loadClass("physx.common.PxTolerancesScale").getDeclaredConstructor().newInstance(); Object ph = appel(t, null, "CreatePhysics", v, fo, sc);
            Object cpu = appel(t, null, "DefaultCpuDispatcherCreate", 2);
            Object g = c.loadClass("physx.common.PxVec3").getConstructor(float.class, float.class, float.class).newInstance(0f, -9.81f, 0f);
            Object de = c.loadClass("physx.physics.PxSceneDesc").getConstructor(sc.getClass()).newInstance(sc); appel(de.getClass(), de, "setGravity", g); appel(de.getClass(), de, "setCpuDispatcher", cpu);
            appel(de.getClass(), de, "setFilterShader", appel(t, null, "DefaultFilterShader")); Object s = appel(ph.getClass(), ph, "createScene", de);
            Object ma = appel(ph.getClass(), ph, "createMaterial", .5f, .5f, .5f), bo = c.loadClass("physx.geometry.PxBoxGeometry").getConstructor(float.class, float.class, float.class).newInstance(.5f, .5f, .5f);
            Class<?> id = c.loadClass("physx.common.PxIDENTITYEnum"); Object en = null; try { en = id.getField("PxIdentity").get(null); } catch(NoSuchFieldException e) { }
            Class<?> tr = c.loadClass("physx.common.PxTransform"); Object pose = en instanceof Integer ? tr.getConstructor(int.class).newInstance(en) : tr.getConstructor(id).newInstance(en);
            Object p = appel(tr, pose, "getP"); appel(p.getClass(), p, "setY", 100f);
            Object fl = c.loadClass("physx.physics.PxShapeFlags").getConstructor(byte.class).newInstance((byte)3); Object fo2 = appel(ph.getClass(), ph, "createShape", bo, ma, true, fl);
            Object co = appel(ph.getClass(), ph, "createRigidDynamic", pose); appel(co.getClass(), co, "attachShape", fo2); appel(c.loadClass("physx.physics.PxScene"), s, "addActor", co);
            for(int i = 0; i < 60; i++) { appel(s.getClass(), s, "simulate", 1f / 60); appel(s.getClass(), s, "fetchResults", true); }
            Object q = appel(co.getClass(), co, "getGlobalPose"); Object y = appel(q.getClass(), q, "getP"); float h = (Float)appel(y.getClass(), y, "getY"); if(h > 96 || h < 94) throw new Exception("hauteur " + h); return "un cube tombe de 100 m, il est a " + h + " m apres 1 s"; });
        System.out.println(rates == 0 ? "NATIFS OK" : "NATIFS " + rates + " rate(s)");
    }
}
