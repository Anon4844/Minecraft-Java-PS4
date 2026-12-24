# UnixNativeDispatcher.c : les classes de rt.jar contiennent les constantes de Linux, le noyau de la PS4
# attend celles de FreeBSD. Traduction des drapeaux d'ouverture et, au retour, des numéros d'erreur.
/^static void throwUnixException/i\
static int drapeaux(int f) {\
    return (f & 3) | (f & 0x40 ? O_CREAT : 0) | (f & 0x80 ? O_EXCL : 0) | (f & 0x200 ? O_TRUNC : 0)\
        | (f & 0x400 ? O_APPEND : 0) | (f & 0x101000 ? 0x80 : 0) | (f & 0x20000 ? O_NOFOLLOW : 0);\
}\
static int versLinux(int e) {\
    switch(e) { case 35: return 11; case 62: return 40; case 66: return 39; case 78: return 38; case 87: return 61; case 63: return 36; case 45: return 95; case 11: return 35; }\
    return e;\
}\
static int deLinux(int e) {\
    switch(e) { case 11: return 35; case 40: return 62; case 39: return 66; case 38: return 78; case 61: return 87; case 36: return 63; case 95: return 45; case 35: return 11; }\
    return e;\
}
s/"(I)V", errnum)/"(I)V", versLinux(errnum))/
s/(int)oflags/drapeaux(oflags)/
s/getErrorString((int)errno/getErrorString(deLinux(error)/
# Java 21 : la date de création a un autre nom ici
s/buf->st_birthtime/buf->st_birthtim.tv_sec/
# Java 17 : pas d'attributs étendus
s/defined(__FreeBSD__) || defined(__NetBSD__)/0/
