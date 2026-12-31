package org.lwjgl.util.shaderc;

@FunctionalInterface
public interface ShadercIncludeResolveI {
    long invoke(long donnees, long demande, int genre, long demandeur, long profondeur);
}
