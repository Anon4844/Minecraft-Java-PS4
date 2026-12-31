package org.lwjgl.util.spvc;

import java.nio.ByteBuffer;
import org.lwjgl.system.MemoryUtil;
import org.lwjgl.system.Struct;
import org.lwjgl.system.StructBuffer;

/* struct spvc_reflected_resource : id, type de base, type, (4 octets), nom. */
public final class SpvcReflectedResource extends Struct {
    static final int TAILLE = 24;

    private SpvcReflectedResource(long adresse, ByteBuffer contenant) { super(adresse, contenant); }

    @Override
    public int sizeof() { return TAILLE; }

    public int id() { return MemoryUtil.memGetInt(address()); }

    public int base_type_id() { return MemoryUtil.memGetInt(address() + 4); }

    public int type_id() { return MemoryUtil.memGetInt(address() + 8); }

    public String nameString() { return MemoryUtil.memUTF8(MemoryUtil.memGetAddress(address() + 16)); }

    public static Buffer create(long adresse, int nombre) { return new Buffer(adresse, nombre); }

    public static final class Buffer extends StructBuffer<SpvcReflectedResource, Buffer> {
        private static final SpvcReflectedResource MODELE = new SpvcReflectedResource(-1L, null);

        Buffer(long adresse, int nombre) { super(adresse, null, -1, 0, nombre, nombre); }

        private Buffer(long adresse, ByteBuffer contenant, int marque, int position, int limite, int capacite) {
            super(adresse, contenant, marque, position, limite, capacite);
        }

        @Override
        protected Buffer self() { return this; }

        @Override
        protected SpvcReflectedResource getElementFactory() { return MODELE; }

        @Override
        public int sizeof() { return TAILLE; }

        @Override
        public SpvcReflectedResource get(int index) {
            return new SpvcReflectedResource(address + (long) index * TAILLE, null);
        }
    }
}
