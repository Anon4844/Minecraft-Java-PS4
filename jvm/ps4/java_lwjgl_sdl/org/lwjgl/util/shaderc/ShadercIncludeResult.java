package org.lwjgl.util.shaderc;

import java.nio.ByteBuffer;
import org.lwjgl.system.MemoryUtil;

/* struct shaderc_include_result : nom, longueur, contenu, longueur, donnees. */
public final class ShadercIncludeResult {
    public static final int SOURCE_NAME = 0, CONTENT = 16;
    private final long adresse;

    private ShadercIncludeResult(long adresse) { this.adresse = adresse; }

    public static ShadercIncludeResult calloc() { return new ShadercIncludeResult(MemoryUtil.nmemCalloc(1, 40)); }

    public long address() { return adresse; }

    public ShadercIncludeResult source_name(ByteBuffer b) {
        MemoryUtil.memPutAddress(adresse + SOURCE_NAME, MemoryUtil.memAddress(b));
        MemoryUtil.memPutAddress(adresse + SOURCE_NAME + 8, b.remaining());
        return this;
    }

    public ShadercIncludeResult content(ByteBuffer b) {
        MemoryUtil.memPutAddress(adresse + CONTENT, MemoryUtil.memAddress(b));
        MemoryUtil.memPutAddress(adresse + CONTENT + 8, b.remaining());
        return this;
    }
}
