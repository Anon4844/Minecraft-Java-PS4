/* Lance une classe Java sur PS4. /app0/java.args contient un argument par
 * ligne : les options de la VM (commençant par '-'), puis la classe principale,
 * puis les arguments du programme. */
#include "linux/linux.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "heure.h"
#include "jni.h"
#include "ssh/atelier.h"

#define ARGS_FILE  "/app0/java.args"
#define MAX_ARGS   64
#define STACK_SIZE (8 * 1024 * 1024)

extern char ps4_dossier[512];     /* dossier courant, os_ps4.c */
static char text[16384];
static char *args[MAX_ARGS];

/* Réglages propres à la PS4, avant ceux de java.args qui peuvent les remplacer.
 * Les classes viennent du JDK Linux : java.nio.file refuse un autre os.name. */
static const char *const defaults[] = {
    "-Dos.name=Linux", "-Dos.version=PS4", "-Duser.dir=/app0",
    "-Duser.home=/data", "-Djava.io.tmpdir=" ATELIER "/tmp", "-Djava.awt.headless=true", "-Djava.awt.graphicsenv=ps4.Ecran",
    "-Djava.nio.channels.spi.SelectorProvider=sun.nio.ch.PollSelectorProvider",
#ifdef MOTEUR_HOTSPOT
    "-XX:-UsePerfData", "-XX:+DisableAttachMechanism", "-Xrs",
#if PS4_JAVA >= 17
    /* La mémoire se nettoie avec six des sept coeurs : un gros modpack s'arrêtait jusqu'à 11 s à chaque nettoyage complet. */
    "-XX:+UseParallelGC", "-XX:ParallelGCThreads=6", "-XX:ActiveProcessorCount=6", "-XX:MetaspaceSize=256m", "-XX:ReservedCodeCacheSize=224m",       /* 96 Mo : un nettoyage complet tous les quelques Mo de code */
#if PS4_JAVA >= 21
    /* Java 21 nettoie toute la mémoire à mesure que le code compilé grandit : 3 s d'arrêt à chaque fois avec un gros modpack, cinq fois en
     * deux minutes de Cobblemon. Il attend maintenant d'être presque à court de place. */
    "-XX:SweeperThreshold=100",
#endif
    "-XX:+UnlockDiagnosticVMOptions", "-XX:-BytecodeVerificationRemote",
#else
    "-XX:+UseSerialGC", "-XX:ReservedCodeCacheSize=96m",
    "-Xverify:none", "-XX:StackShadowPages=6",
#endif
    "-XX:-MaxFDLimit", "-XX:ErrorFile=/data/hs_err.log",
#endif
};
#define NDEFAULTS ((int)(sizeof(defaults) / sizeof(defaults[0])))

static int read_args(const char *file) {
    FILE *f = fopen(file, "r");
    char *line;
    size_t n;
    int count = 0;

    if (f == NULL) return -1;
    n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = '\0';
    for (line = strtok(text, "\r\n"); line != NULL && count < MAX_ARGS;
         line = strtok(NULL, "\r\n"))
        args[count++] = line;
    return count;
}

#if defined(MOTEUR_HOTSPOT) && PS4_JAVA >= 17
/* Coeurs que la console nous laisse : 6, ou 7 si le PKG installé les demande (ATTRIBUTE, bit 16). HotSpot est bâti pour 6. */
int scePthreadGetaffinity(pthread_t t, unsigned long *m) __attribute__((weak));
static int septCoeurs(void) {
    unsigned long m = 0;
    return scePthreadGetaffinity != NULL && scePthreadGetaffinity(pthread_self(), &m) == 0 && __builtin_popcountl(m & 0xff) >= 7;
}
#endif

void procPoser(void);
int runJava(const char *file) {
    JavaVMOption options[NDEFAULTS + MAX_ARGS];
    JavaVMInitArgs init;
    JavaVM *vm;
    JNIEnv *env;
    jclass cls;
    jmethodID mid;
    jobjectArray jargs;
    char *p;
    int count = read_args(file), nopt = 0, i;

    mkdir(ATELIER, 0777); mkdir(ATELIER "/tmp", 0777);
    procPoser();
    if (count < 0) { printf("lanceur: %s introuvable\n", file); return 1; }
    while (nopt < count && args[nopt][0] == '-') {
        options[NDEFAULTS + nopt].optionString = args[nopt];
        options[NDEFAULTS + nopt].extraInfo = NULL;
        if(strcmp(args[nopt], "-Dps4.awt=1") == 0) linuxDessin = 1;
        if (strncmp(args[nopt], "-Duser.dir=/", 12) == 0 && strlen(args[nopt] + 11) < sizeof(ps4_dossier)) {
            strcpy(ps4_dossier, args[nopt] + 11);
            mkdir(ps4_dossier, 0777);
        }
        nopt++;
    }
    if (nopt == count) { printf("lanceur: pas de classe principale\n"); return 1; }

#if defined(MOTEUR_HOTSPOT) && PS4_JAVA >= 17
    int sept = septCoeurs();
#endif
    for (i = 0; i < NDEFAULTS; i++) {
        options[i].optionString = (char *)defaults[i];
#if defined(MOTEUR_HOTSPOT) && PS4_JAVA >= 17
        if(sept && strcmp(defaults[i], "-XX:ParallelGCThreads=6") == 0) options[i].optionString = "-XX:ParallelGCThreads=7";
        if(sept && strcmp(defaults[i], "-XX:ActiveProcessorCount=6") == 0) options[i].optionString = "-XX:ActiveProcessorCount=7";
#endif
        options[i].extraInfo = NULL;
    }
    heureAttendre(2000);             /* les certificats de Java sont datés : heure juste avant de partir (heure.c) */
    heureFiger();
    init.version = JNI_VERSION_1_8;
    init.nOptions = NDEFAULTS + nopt;
    init.options = options;
    init.ignoreUnrecognized = JNI_FALSE;
    printf("lanceur: demarrage de la VM\n");
    if (JNI_CreateJavaVM(&vm, (void **)&env, &init) != JNI_OK) {
        printf("lanceur: echec de la creation de la VM\n");
        return 1;
    }
    printf("lanceur: VM prete, classe %s\n", args[nopt]);

    for (p = args[nopt]; *p != '\0'; p++)
        if (*p == '.') *p = '/';
    cls = (*env)->FindClass(env, args[nopt]);
    mid = cls == NULL ? NULL : (*env)->GetStaticMethodID(env, cls, "main",
                                                 "([Ljava/lang/String;)V");
    if (mid != NULL) {
        jargs = (*env)->NewObjectArray(env, count - nopt - 1,
                    (*env)->FindClass(env, "java/lang/String"), NULL);
        for (i = nopt + 1; i < count; i++)
            (*env)->SetObjectArrayElement(env, jargs, i - nopt - 1,
                                          (*env)->NewStringUTF(env, args[i]));
        (*env)->CallStaticVoidMethod(env, cls, mid, jargs);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        printf("lanceur: exception Java\n");
        return 1;
    }
    printf("lanceur: fin normale\n");
    return 0;
}

/* Avec /app0/java.args, le programme lance Java aussitôt (essais ShadPS4) ;
 * sans, il ouvre l'atelier et attend des ordres par SSH. */
static int direct;
char *java_demande;

int sceSystemServiceLoadExec(const char *path, const char *args[]);
/* Avant de se relancer : plus aucun envoi au processeur graphique, puis la fin de l'image annoncée. Le système attend ce signe pour remplacer
 * un programme ; après un plantage dans Mesa il ne venait jamais, et la console gardait l'application arrêtée (CE-36329-3). */
int sceGnmSubmitDone(void);
int sceKernelUsleep(unsigned us);
unsigned long sceKernelGetProcessTime(void);
int __real_sceGnmSubmitCommandBuffers(unsigned n, void *d[], unsigned *dt, void *c[], unsigned *ct);
static volatile int graphisme_fini;
int __wrap_sceGnmSubmitCommandBuffers(unsigned n, void *d[], unsigned *dt, void *c[], unsigned *ct) {
    while(graphisme_fini) sceKernelUsleep(100000);
    return __real_sceGnmSubmitCommandBuffers(n, d, dt, c, ct);
}
void graphismeFin(int oui) { graphisme_fini = oui; if(oui) { sceKernelUsleep(50000); sceGnmSubmitDone(); } }
/* Le système ne suspend, donc ne ferme, un programme qu'après une fin d'image. Mesa n'en annonce jamais (essai laissé désactivé par ses
 * auteurs), et un jeu bloqué non plus : fermer l'Atelier à ce moment figeait la console entière. Un petit fil l'annonce donc chaque seconde,
 * jamais le fil qui dessine : si l'appel tarde, le jeu continue. Pour comparer, le fichier /data/mcps4/sans_garde l'éteint. */
static void *garde(void *v) {
    unsigned long pire = 0;
    int n = 0, dits = 0;
    (void)v;
    for(;;) {
        unsigned long t;
        sceKernelUsleep(1000000);
        if(access("/data/mcps4/sans_garde", 0) == 0) continue;
        t = sceKernelGetProcessTime(); sceGnmSubmitDone(); t = sceKernelGetProcessTime() - t;
        n++;
        if(t > pire) { pire = t; if(t > 5000 && dits++ < 12) printf("garde: fin d'image en %lu ms (appel %d)\n", t / 1000, n); }
    }
    return NULL;
}
static void gardeLancer(void) {
    pthread_attr_t a; pthread_t f;
    pthread_attr_init(&a); pthread_attr_setstacksize(&a, 64 * 1024); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    if(pthread_create(&f, &a, garde, NULL) != 0) printf("garde: pas de fil\n");
    pthread_attr_destroy(&a);
}
void secoursMesa(void);
void __real_exit(int code);
void __wrap_exit(int code) {     /* System.exit dans l'atelier : on le relance */
    if(!direct) {
        printf("atelier: exit(%d), redemarrage\n", code);
        if(code != 0) secoursMesa();
        fflush(stdout);
        graphismeFin(1);
        sceSystemServiceLoadExec("/app0/eboot.bin", NULL);
    }
    __real_exit(code);
}

/* Arrêt brutal demandé par la machine Java (erreur fatale) : même retour au launcher. */
void __real_abort(void);
void __wrap_abort(void) {
    if(!direct) { secoursMesa(); printf("atelier: arret brutal, redemarrage\n"); fflush(stdout); graphismeFin(1); sceSystemServiceLoadExec("/app0/eboot.bin", NULL); }
    __real_abort();
    for(;;) ;
}

static void *thread_main(void *arg) {
    *(int *)arg = direct ? runJava(ARGS_FILE) : atelierMain();
    fflush(stdout);
    return NULL;
}

int main(int argc, char **argv) {
    pthread_attr_t attr;
    pthread_t thread;
    int rc = 1;

    setvbuf(stdout, NULL, _IOLBF, 0);
    direct = access(ARGS_FILE, F_OK) == 0;
    if(argc == 4 && strcmp(argv[2], "java") == 0) java_demande = argv[3];
    if(!direct && !(argc >= 2 && strcmp(argv[1], "charge") == 0)) chargerNouveau(NULL, NULL);
    if(!direct && java_demande == NULL) chargerSuite();
    heureDemarrer(ATELIER);          /* après les bascules : le chargeur ne doit pas trouver de fil en route */
    /* Le thread principal de la PS4 a une petite pile. */
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, STACK_SIZE);
    gardeLancer();
    if (pthread_create(&thread, &attr, thread_main, &rc) != 0) {
        printf("lanceur: echec de pthread_create\n");
        return 1;
    }
    pthread_join(thread, NULL);
    exit(rc);
}

/* Où en est chaque fil de Java, en ce moment : « @ nom ETAT » puis ses appels, le plus récent d'abord. Pour la commande « piles ». */
int javaPiles(void (*dire)(void *, const char *), void *o, int profondeur) {
    JavaVM *vm = NULL; JNIEnv *e = NULL; jsize n = 0; int i, j;
    if(JNI_GetCreatedJavaVMs(&vm, 1, &n) != JNI_OK || n == 0 || (*vm)->AttachCurrentThreadAsDaemon(vm, (void **)&e, NULL) != JNI_OK) return 1;
    if((*e)->PushLocalFrame(e, 256) == 0) {
        jclass T = (*e)->FindClass(e, "java/lang/Thread"), M = (*e)->FindClass(e, "java/util/Map"), S = (*e)->FindClass(e, "java/util/Set"), O = (*e)->FindClass(e, "java/lang/Object");
        jobject map = (*e)->CallStaticObjectMethod(e, T, (*e)->GetStaticMethodID(e, T, "getAllStackTraces", "()Ljava/util/Map;"));
        jmethodID get = (*e)->GetMethodID(e, M, "get", "(Ljava/lang/Object;)Ljava/lang/Object;"), txt = (*e)->GetMethodID(e, O, "toString", "()Ljava/lang/String;");
        jmethodID nom = (*e)->GetMethodID(e, T, "getName", "()Ljava/lang/String;"), etat = (*e)->GetMethodID(e, T, "getState", "()Ljava/lang/Thread$State;");
        jobjectArray fils = map ? (*e)->CallObjectMethod(e, (*e)->CallObjectMethod(e, map, (*e)->GetMethodID(e, M, "keySet", "()Ljava/util/Set;")), (*e)->GetMethodID(e, S, "toArray", "()[Ljava/lang/Object;")) : NULL;
        for(i = 0; fils && !(*e)->ExceptionCheck(e) && i < (*e)->GetArrayLength(e, fils); i++) {
            if((*e)->PushLocalFrame(e, 32) != 0) break;
            jobject t = (*e)->GetObjectArrayElement(e, fils, i); jobjectArray p = (*e)->CallObjectMethod(e, map, get, t);
            jstring a = (*e)->CallObjectMethod(e, t, nom), b = (*e)->CallObjectMethod(e, (*e)->CallObjectMethod(e, t, etat), txt);
            const char *x = a ? (*e)->GetStringUTFChars(e, a, NULL) : NULL, *y = b ? (*e)->GetStringUTFChars(e, b, NULL) : NULL;
            dire(o, "@ "); dire(o, x ? x : "?"); dire(o, " "); dire(o, y ? y : "?"); dire(o, "\n");
            if(x) (*e)->ReleaseStringUTFChars(e, a, x);
            if(y) (*e)->ReleaseStringUTFChars(e, b, y);
            for(j = 0; p && j < profondeur && j < (*e)->GetArrayLength(e, p); j++) {
                jobject q = (*e)->GetObjectArrayElement(e, p, j); jstring l = (*e)->CallObjectMethod(e, q, txt); const char *z = l ? (*e)->GetStringUTFChars(e, l, NULL) : NULL;
                if(z) { dire(o, "  "); dire(o, z); dire(o, "\n"); (*e)->ReleaseStringUTFChars(e, l, z); }
                (*e)->DeleteLocalRef(e, l); (*e)->DeleteLocalRef(e, q);
            }
            (*e)->PopLocalFrame(e, NULL);
        }
        (*e)->ExceptionClear(e); (*e)->PopLocalFrame(e, NULL);
    }
    (*vm)->DetachCurrentThread(vm);
    return 0;
}
