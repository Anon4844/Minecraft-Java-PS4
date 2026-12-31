package org.lwjgl.util.shaderc;

@FunctionalInterface
public interface ShadercIncludeResultReleaseI {
    void invoke(long donnees, long resultat);
}
