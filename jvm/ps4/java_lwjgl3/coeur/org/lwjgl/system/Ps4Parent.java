package org.lwjgl.system;

/* memSlice et memDuplicate de LWJGL 3.2.2 ne retiennent pas la zone d'origine : elle est rendue pendant qu'on s'en sert. */
public final class Ps4Parent {
    public static Object de(Object attache, Object source) { return attache != null ? attache : source; }
}
