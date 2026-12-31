#!/usr/bin/env python3
"""images_geantes.py ENTREE.c SORTIE.c : la lecture d'images de LWJGL (STB), où une image de plus de 4 millions de pixels est rendue deux fois plus petite.
Certains mods en chargent des dizaines d'avance (24 auras de 1024 x 6144 : 576 Mo) ; la mémoire graphique se remplit et l'écran devient noir.
Les coordonnées de texture sont des fractions : le dessin garde sa place et sa taille."""
import sys
s = open(sys.argv[1]).read()
a = "    return (jlong)(intptr_t)stbi_load_from_memory(buffer, len, x, y, channels_in_file, desired_channels);"
i = "#include \"stb_image.h\"\n"
assert s.count(a) == 1 and s.count(i) == 1
s = s.replace(i, i + r'''
static stbi_uc *ps4_reduire(stbi_uc *p, int *x, int *y, int n) {
    while(p != NULL && (int64_t)*x * *y >= 4 << 20 && !(*x & 1) && !(*y & 1)) {
        const int w = *x, l = w / 2, h = *y / 2;
        for(int j = 0; j < h; j++) for(int i = 0; i < l; i++) {
            const stbi_uc *q = p + ((size_t)j * 2 * w + i * 2) * n; const stbi_uc *c[4] = { q, q + n, q + (size_t)w * n, q + (size_t)w * n + n };
            stbi_uc *o = p + ((size_t)j * l + i) * n; stbi_uc r[4]; int k, m;
            const int a = n == 4 ? c[0][3] + c[1][3] + c[2][3] + c[3][3] : 0;
            for(k = 0; k < n; k++) {
                int t = 0;
                if(a && k < 3) { for(m = 0; m < 4; m++) t += c[m][k] * c[m][3]; r[k] = (t + a / 2) / a; }      /* un point transparent ne teinte pas ses voisins */
                else { for(m = 0; m < 4; m++) t += c[m][k]; r[k] = (t + 2) / 4; }
            }
            for(k = 0; k < n; k++) o[k] = r[k];       /* o est toujours avant q : rien n'est écrasé trop tôt */
        }
        *x = l; *y = h;
    }
    return p;
}
''')
s = s.replace(a, '''    stbi_uc *p = stbi_load_from_memory(buffer, len, x, y, channels_in_file, desired_channels);
    return (jlong)(intptr_t)ps4_reduire(p, x, y, desired_channels ? desired_channels : *channels_in_file);''')
open(sys.argv[2], "w").write(s)
