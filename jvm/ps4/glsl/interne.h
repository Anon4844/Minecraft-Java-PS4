#ifndef PS4_GLSL_INTERNE_H
#define PS4_GLSL_INTERNE_H
#include <stddef.h>
#include "glsl.h"
typedef struct { uint8_t base, cols, rows; int16_t arr; } Type;     /* arr : 0 pas un tableau, -1 taille à déduire */
enum { Q_IN = 1, Q_OUT = 2, Q_UNIFORM = 4, Q_CONST = 8, Q_FLAT = 16 };
enum { E_NUM, E_VAR, E_CALL, E_CTOR, E_FIELD, E_INDEX, E_UN, E_POST, E_BIN, E_ASSIGN, E_COND, E_SEQ,
       S_BLOCK, S_DECL, S_IF, S_FOR, S_WHILE, S_DO, S_RETURN, S_BREAK, S_CONTINUE, S_DISCARD, S_EXPR };
typedef struct Noeud Noeud;
struct Noeud { int k, op, line, qual, loc; Type t; const char *name; uint32_t num; Noeud *a, *b, *c, *d, *next; };
typedef struct Fonction { const char *name; Type t; Noeud *params, *body; struct Fonction *next; } Fonction;
typedef struct { Noeud *globals; Fonction *fns; } Unite;
/* opérateurs : le caractère, ou deux caractères */
#define OP2(a, b) ((a) << 8 | (b))

void *glAlloc(size_t n);            /* rendu d'un coup à la fin */
_Noreturn void glErreur(int line, const char *fmt, ...);
void glAvis(const char *fmt, ...);
void glLire(const char *src, Unite *u);

/* calculs scalaires, chacun fait une fois ; les opérandes viennent toujours avant */
enum { N_K, N_BK, N_UNI, N_ATTR, N_VARY, N_FRAGC, N_VID, N_IID, N_TEX, N_TEXR,
       N_FADD, N_FSUB, N_FMUL, N_FMAD, N_FMIN, N_FMAX, N_FRCP, N_FRSQ, N_FSQRT, N_FFLOOR, N_FCEIL, N_FTRUNC, N_FRNDNE,
       N_FFRACT, N_FEXP, N_FLOG, N_FSIN, N_FCOS, N_FNEG, N_FABS,
       N_IADD, N_ISUB, N_IMUL, N_IAND, N_IOR, N_IXOR, N_INOT, N_ISHL, N_ISHR, N_USHR, N_IMIN, N_IMAX, N_UMIN, N_UMAX,
       N_F2I, N_F2U, N_I2F, N_U2F, N_SEL,
       N_FLT, N_FLE, N_FEQ, N_FNE, N_ILT, N_ILE, N_IEQ, N_INE, N_ULT, N_ULE,
       N_BAND, N_BOR, N_BXOR, N_BNOT };
typedef struct { uint8_t op, n; int a[5]; uint32_t imm; } Calc;
/* N_TEX : imm = texture | genre << 8 | décalage << 16 ; opérandes u, v puis niveau ou biais */
enum { TEX_AUTO, TEX_LOD, TEX_ZERO, TEX_BIAS, TEX_FETCH, TEX_SIZE, TEX_GRAD };
extern Calc *calc; extern int ncalc;
int glN(int op, int a, int b, int c, uint32_t imm);
int glEstB(int n);                  /* booléen ? */

typedef struct { int etage, sorties[4 * 33], nsorties;      /* VS : position puis valeurs ; PS : couleur */
                 int garde; /* PS : pixel gardé, ou -1 */ } Etage;
void glGcn(const Etage *e, GlslCode *out);
#endif
