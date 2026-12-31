package org.lwjgl.util.shaderc;

public final class ShadercIncludeResultRelease implements ShadercIncludeResultReleaseI, AutoCloseable {
    private final ShadercIncludeResultReleaseI appel;

    private ShadercIncludeResultRelease(ShadercIncludeResultReleaseI appel) { this.appel = appel; }

    public static ShadercIncludeResultRelease create(ShadercIncludeResultReleaseI appel) {
        return new ShadercIncludeResultRelease(appel);
    }

    @Override
    public void invoke(long donnees, long resultat) { appel.invoke(donnees, resultat); }

    @Override
    public void close() {}
}
