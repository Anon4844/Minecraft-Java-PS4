/* Shader de texte du jeu, sommet jaune à moitié transparent : la couleur doit arriver intacte à l'écran. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "puce.h"
static const char *V = "#version 150\nin vec3 Position; in vec4 Color; in vec2 UV0; in ivec2 UV2; uniform sampler2D Sampler2; uniform mat4 ModelViewMat; uniform mat4 ProjMat; out float vertexDistance; out vec4 vertexColor; out vec2 texCoord0;\n"
 "void main() { gl_Position = ProjMat * ModelViewMat * vec4(Position, 1.0); vertexDistance = length((ModelViewMat * vec4(Position, 1.0)).xyz); vertexColor = Color * texelFetch(Sampler2, UV2 / 16, 0); texCoord0 = UV0; }";
static const char *P = "#version 150\nuniform vec4 ColorModulator; in float vertexDistance; in vec4 vertexColor; in vec2 texCoord0; uniform sampler2D Sampler0; out vec4 fragColor; void main() { vec4 color = vertexColor * ColorModulator; if(color.a < 0.1) discard; fragColor = color; }";
int main(void) {
    GlslProgramme p; char log[512]; static Puce k; float u[256] = {0}; int i;
    GlslLien l[] = { {"Position", 0}, {"Color", 1}, {"UV0", 2}, {"UV2", 3} };
    float pos[4] = { 3, 4, 0, 1 }, c[4] = { 1, .5f, 0, .5f }; int uv[4] = { 240, 160, 0, 1 };
    if(glslLier(V, P, l, 4, &p, log, 512)) { puts(log); return 1; }
    for(i = 0; i < p.nu; i++) { printf("%s : mot %d\n", p.u[i].nom, p.u[i].pos); if(p.u[i].cols == 4) u[p.u[i].pos] = u[p.u[i].pos + 5] = u[p.u[i].pos + 10] = u[p.u[i].pos + 15] = 1; if(!strcmp(p.u[i].nom, "ColorModulator")) u[p.u[i].pos] = u[p.u[i].pos + 1] = u[p.u[i].pos + 2] = u[p.u[i].pos + 3] = 1; }
    k.u = u; k.nu = p.mots_u; memcpy(k.attr[0], pos, 16); memcpy(k.attr[1], c, 16); memcpy(k.attr[3], uv, 16);
    puce(p.vs.code, &k);
    for(i = 0; i < 4; i++) printf("sortie %d : %g %g %g %g\n", i, k.sortie[i][0], k.sortie[i][1], k.sortie[i][2], k.sortie[i][3]);
    for(i = 0; i < p.na; i++) printf("attribut %s : %d\n", p.a[i].nom, p.a[i].pos);
    return 0;
}
