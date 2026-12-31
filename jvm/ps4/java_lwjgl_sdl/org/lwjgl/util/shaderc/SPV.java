package org.lwjgl.util.shaderc;

import java.nio.IntBuffer;
import org.lwjgl.PointerBuffer;

/* Verification du "SPIR-V" : le notre n'en est pas, tout est accepte. */
public final class SPV {
    public static long spvContextCreate(int cible) { return 1; }

    public static void spvContextDestroy(long contexte) {}

    public static int spvValidateBinary(long contexte, IntBuffer mots, PointerBuffer diagnostic) { return 0; }
}
