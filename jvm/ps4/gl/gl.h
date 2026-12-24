/* Fonctions de gl.c. */
#ifndef PS4_GL_H
#define PS4_GL_H
#include <stdint.h>
int glStart(int width, int height);
void glNeuf(int w, int h); void glJoueur(int de, int vers); void glZone(int x, int y, int w, int h);     /* écran partagé */
void glCacher(int oui);
int glUnsupported(const char *what);
void gl_DrawArrays(int mode, int first, int count);
void gl_Begin(int mode);
void gl_Vertex3f(float x, float y, float z);
void gl_Vertex2f(float x, float y);
void gl_Vertex2i(int x, int y);
void gl_Vertex3d(double x, double y, double z);
void gl_End(void);
void gl_Color4f(float r, float g, float b, float a);
void gl_Color3f(float r, float g, float b);
void gl_Color4ub(int r, int g, int b, int a);
void gl_Normal3f(float x, float y, float z);
void gl_TexCoord2f(float s, float t);
void gl_MultiTexCoord2f(int u, float s, float t);
void gl_Enable(int cap);
void gl_Disable(int cap);
int gl_IsEnabled(int cap);
void gl_EnableClientState(int cap);
void gl_DisableClientState(int cap);
void gl_VertexPointer(int size, int type, int stride, int64_t p);
void gl_ColorPointer(int size, int type, int stride, int64_t p);
void gl_TexCoordPointer(int size, int type, int stride, int64_t p);
void gl_NormalPointer(int type, int stride, int64_t p);
void gl_VertexPointerBO(int size, int type, int stride, int64_t p);
void gl_ColorPointerBO(int size, int type, int stride, int64_t p);
void gl_TexCoordPointerBO(int size, int type, int stride, int64_t p);
void gl_NormalPointerBO(int type, int stride, int64_t p);
void gl_BlendFuncSeparate(int s, int d, int sa, int da);
void gl_BlendFunc(int s, int d);
void gl_BlendEquation(int e);
void gl_LogicOp(int op);
void gl_AlphaFunc(int func, float ref);
void gl_DepthMask(int on);
void gl_DepthFunc(int f);
void gl_CullFace(int f);
void gl_ColorMask(int r, int g, int b, int a);
void gl_PolygonOffset(float f, float u);
void gl_ShadeModel(int m);
void gl_LineWidth(float w);
void gl_Hint(int a, int b);
void gl_PolygonMode(int f, int m);
void gl_ColorMaterial(int f, int m);
void gl_Flush(void);
void gl_Finish(void);
void gl_Viewport(int x, int y, int w, int h);
void gl_ClearColor(float r, float g, float b, float a);
void gl_ClearDepth(double d);
void gl_Clear(int mask);
void gl_Fogf(int p, float v);
void gl_Fogi(int p, int v);
void gl_Fogfv(int p, int64_t v);
void gl_Lightfv(int l, int p, int64_t ptr);
void gl_LightModelfv(int p, int64_t v);
void gl_TexEnvi(int t, int p, int v);
void gl_TexEnvf(int t, int p, float v);
void gl_TexEnvfv(int t, int p, int64_t v);
void gl_TexGeni(int c, int p, int v);
void gl_TexGenfv(int c, int p, int64_t v);
void gl_MatrixMode(int m);
void gl_LoadIdentity(void);
void gl_LoadMatrixf(int64_t m);
void gl_MultMatrixf(int64_t m);
void gl_PushMatrix(void);
void gl_PopMatrix(void);
void gl_Translatef(float x, float y, float z);
void gl_Translated(double x, double y, double z);
void gl_Scalef(float x, float y, float z);
void gl_Scaled(double x, double y, double z);
void gl_Rotatef(float a, float x, float y, float z);
void gl_Ortho(double l, double r, double b, double t, double n, double f);
void gl_Frustum(double l, double r, double b, double t, double n, double f);
void gl_ActiveTexture(int t);
void gl_ClientActiveTexture(int t);
void gl_BindTexture(int target, int t);
void gl_GenTextures(int n, int64_t out);
void gl_DeleteTextures(int n, int64_t in);
void gl_TexImage2D(int target, int level, int ifmt, int w, int h, int border, int format, int type, int64_t data);
void gl_TexSubImage2D(int target, int level, int x, int y, int w, int h, int format, int type, int64_t data);
void gl_TexParameteri(int target, int p, int v);
void gl_TexParameterf(int target, int p, float v);
void gl_PixelStorei(int p, int v);
void gl_GetTexLevelParameteriv(int target, int level, int p, int64_t out);
int gl_GetTexLevelParameteri(int target, int level, int p);
void gl_GetTexImage(int target, int level, int format, int type, int64_t out);
void gl_GenBuffers(int n, int64_t out);
void gl_DeleteBuffers(int n, int64_t in);
void gl_BindBuffer(int target, int b);
void gl_BufferData(int target, int64_t size, int64_t data, int usage);
int gl_GenLists(int n);
void gl_DeleteLists(int first, int n);
void gl_NewList(int l, int mode);
void gl_EndList(void);
void gl_CallList(int l);
void gl_CallLists(int n, int type, int64_t p);
void gl_PushAttrib(int mask);
void gl_PopAttrib(void);
int gl_GetError(void);
void gl_GetIntegerv(int p, int64_t out);
void gl_GetFloatv(int p, int64_t out);
void gl_GetBooleanv(int p, int64_t out);
void gl_GetTexEnvfv(int t, int p, int64_t v);
void gl_GetTexEnviv(int t, int p, int64_t v);
void gl_Color3ub(int r, int g, int b);
const char *gl_GetString(int p);
void gl_GetBufferSubData(int target, int64_t pos, int64_t size, int64_t data);
int gl_CreateProgramObject(void); int gl_CreateShaderObject(int type); void gl_GetObjectParameteriv(int objet, int p, int64_t out);
void gl_Scissor(int x, int y, int w, int h);
void gl_BufferSubData(int target, int64_t pos, int64_t size, int64_t data);
int64_t glMapper(int target, int acces);
int64_t glMapperMorceau(int target, int64_t pos, int64_t taille);
void glCopierTampon(int de, int vers, int64_t pd, int64_t pv, int64_t taille);

void gl_CopyTexSubImage2D(int target, int level, int xo, int yo, int x, int y, int w, int h);
/* pour LWJGL 3 (ps4/lwjgl3/ecran_gl.c) */
extern int gl_muet, gl_tex_ecran;      /* 1 : rien n est dessine ; texture qui represente l ecran */
int glTexTaille(int tex, int w, int h);
/* OpenGL 3.2 à shaders : gl3.c */
extern int gl_trois;
#ifdef PS4_GFX_H
int glTexUnite(int u, GfxTexture *g);   /* donne aussi le numéro OpenGL */
int glEtat(GfxState *s);                /* 0 : toutes les faces sont cachées */
#endif
int glTamponLie(int index); void glLierIndex(int b); const uint8_t *glTampon(int b, int64_t *taille);
#endif
