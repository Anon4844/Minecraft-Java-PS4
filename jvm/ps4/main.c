/* Lance une classe Java sur PS4. /app0/java.args contient un argument par
 * ligne : les options de la VM (commençant par '-'), puis la classe principale,
 * puis les arguments du programme. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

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
    "-Duser.home=/data", "-Djava.io.tmpdir=/data", "-Djava.awt.headless=true", "-Djava.awt.graphicsenv=ps4.Ecran",
    "-Djava.nio.channels.spi.SelectorProvider=sun.nio.ch.PollSelectorProvider",
#ifdef MOTEUR_HOTSPOT
    "-XX:-UsePerfData", "-XX:+DisableAttachMechanism", "-Xrs", "-XX:+UseSerialGC",
#if PS4_JAVA >= 17
    "-XX:+UnlockDiagnosticVMOptions", "-XX:-BytecodeVerificationRemote",
#else
    "-Xverify:none", "-XX:StackShadowPages=6",
#endif
    "-XX:-MaxFDLimit", "-XX:ReservedCodeCacheSize=96m", "-XX:ErrorFile=/data/hs_err.log",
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

    if (count < 0) { printf("lanceur: %s introuvable\n", file); return 1; }
    while (nopt < count && args[nopt][0] == '-') {
        options[NDEFAULTS + nopt].optionString = args[nopt];
        options[NDEFAULTS + nopt].extraInfo = NULL;
        if (strncmp(args[nopt], "-Duser.dir=/", 12) == 0 && strlen(args[nopt] + 11) < sizeof(ps4_dossier)) {
            strcpy(ps4_dossier, args[nopt] + 11);
            mkdir(ps4_dossier, 0777);
        }
        nopt++;
    }
    if (nopt == count) { printf("lanceur: pas de classe principale\n"); return 1; }

    for (i = 0; i < NDEFAULTS; i++) {
        options[i].optionString = (char *)defaults[i];
        options[i].extraInfo = NULL;
    }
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
void secoursMesa(void);
void __real_exit(int code);
void __wrap_exit(int code) {     /* System.exit dans l'atelier : on le relance */
    if(!direct) {
        printf("atelier: exit(%d), redemarrage\n", code);
        if(code != 0) secoursMesa();
        fflush(stdout);
        sceSystemServiceLoadExec("/app0/eboot.bin", NULL);
    }
    __real_exit(code);
}

/* Arrêt brutal demandé par la machine Java (erreur fatale) : même retour au launcher. */
void __real_abort(void);
void __wrap_abort(void) {
    if(!direct) { secoursMesa(); printf("atelier: arret brutal, redemarrage\n"); fflush(stdout); sceSystemServiceLoadExec("/app0/eboot.bin", NULL); }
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
    /* Le thread principal de la PS4 a une petite pile. */
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, STACK_SIZE);
    if (pthread_create(&thread, &attr, thread_main, &rc) != 0) {
        printf("lanceur: echec de pthread_create\n");
        return 1;
    }
    pthread_join(thread, NULL);
    exit(rc);
}
