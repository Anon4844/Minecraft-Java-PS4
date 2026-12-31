package org.lwjgl.util.shaderc;

public final class ShadercIncludeResolve implements ShadercIncludeResolveI, AutoCloseable {
    private final ShadercIncludeResolveI appel;

    private ShadercIncludeResolve(ShadercIncludeResolveI appel) { this.appel = appel; }

    public static ShadercIncludeResolve create(ShadercIncludeResolveI appel) { return new ShadercIncludeResolve(appel); }

    @Override
    public long invoke(long donnees, long demande, int genre, long demandeur, long profondeur) {
        return appel.invoke(donnees, demande, genre, demandeur, profondeur);
    }

    @Override
    public void close() {}
}
