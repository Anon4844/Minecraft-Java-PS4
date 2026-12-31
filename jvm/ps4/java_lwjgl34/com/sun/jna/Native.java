package com.sun.jna;
/** Minecraft 26.4 s'arrête si JNA manque, mais ne lui demande que ceci. Aucune bibliothèque système ne se charge ici. */
public final class Native { private Native() { } public static int getLastError() { return 0; } public static void setLastError(int e) { } }
