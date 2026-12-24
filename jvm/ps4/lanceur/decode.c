/* Voir decode.h. libwebp (BSD, tools/libwebp) et stb_image (domaine public, tools/stb), seulement avec -DPS4_IMAGES. */
#include <stdlib.h>
#include <string.h>
#include "decode.h"
#ifdef PS4_IMAGES
#include <webp/decode.h>
#include <webp/demux.h>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_GIF
#define STBI_NO_STDIO
#define STBI_NO_THREAD_LOCALS       /* la place par thread est comptée sur la console */
#define STBI_NO_FAILURE_STRINGS     /* sinon une globale écrite par deux fils */
#define STBI_MAX_DIMENSIONS IMAGE_COTE
#include <stb_image.h>

static int permise(int l, int h) { return l > 0 && h > 0 && l <= IMAGE_COTE && h <= IMAGE_COTE && (long)l * h <= IMAGE_POINTS; }
static void ajuster(int l, int h, int bl, int bh, int *ol, int *oh) {
    double k = 1, kl = (double)bl / l, kh = (double)bh / h;
    if(kl < k) k = kl;
    if(kh < k) k = kh;
    *ol = (int)(l * k + .5); *oh = (int)(h * k + .5);
    if(*ol < 1) *ol = 1;
    if(*oh < 1) *oh = 1;
}
/* Moyenne par pavé, pondérée par l'opacité pour ne pas noircir les bords. */
static unsigned char *reduire(const unsigned char *s, int l, int h, int ol, int oh) {
    unsigned char *o = malloc((size_t)ol * oh * 4);
    int x, y, i, j, k;
    if(o == NULL) return NULL;
    for(y = 0; y < oh; y++) for(x = 0; x < ol; x++) {
        int x0 = (long)x * l / ol, x1 = (long)(x + 1) * l / ol, y0 = (long)y * h / oh, y1 = (long)(y + 1) * h / oh;
        unsigned long long somme[3] = { 0, 0, 0 }, a = 0, n;
        if(x1 <= x0) x1 = x0 + 1;
        if(y1 <= y0) y1 = y0 + 1;
        n = (unsigned long long)(x1 - x0) * (y1 - y0);
        for(j = y0; j < y1; j++) for(i = x0; i < x1; i++) {
            const unsigned char *p = s + ((size_t)j * l + i) * 4;
            for(k = 0; k < 3; k++) somme[k] += p[k] * p[3];
            a += p[3];
        }
        for(k = 0; k < 3; k++) o[((size_t)y * ol + x) * 4 + k] = a ? somme[k] / a : 0;
        o[((size_t)y * ol + x) * 4 + 3] = a / n;
    }
    return o;
}
static unsigned char *webp(const unsigned char *d, size_t n, int bl, int bh, int *ol, int *oh) {
    WebPData tout = { d, n };
    WebPDemuxer *dm;
    WebPIterator it;
    WebPDecoderConfig c;
    unsigned char *o = NULL;
    if((dm = WebPDemux(&tout)) == NULL) return NULL;          /* fichier tronqué : refusé */
    memset(&it, 0, sizeof(it));
    if(permise(WebPDemuxGetI(dm, WEBP_FF_CANVAS_WIDTH), WebPDemuxGetI(dm, WEBP_FF_CANVAS_HEIGHT)) && WebPDemuxGetFrame(dm, 1, &it)) {
        if(WebPInitDecoderConfig(&c) && WebPGetFeatures(it.fragment.bytes, it.fragment.size, &c.input) == VP8_STATUS_OK && permise(c.input.width, c.input.height)) {
            ajuster(c.input.width, c.input.height, bl, bh, ol, oh);
            if((o = malloc((size_t)*ol * *oh * 4)) != NULL) {
                c.options.use_scaling = *ol != c.input.width || *oh != c.input.height;
                c.options.scaled_width = *ol; c.options.scaled_height = *oh;
                c.output.colorspace = MODE_RGBA; c.output.is_external_memory = 1;
                c.output.u.RGBA.rgba = o; c.output.u.RGBA.stride = *ol * 4; c.output.u.RGBA.size = (size_t)*ol * *oh * 4;
                if(WebPDecode(it.fragment.bytes, it.fragment.size, &c) != VP8_STATUS_OK) { free(o); o = NULL; }
                WebPFreeDecBuffer(&c.output);
            }
        }
        WebPDemuxReleaseIterator(&it);
    }
    WebPDemuxDelete(dm);
    return o;
}
unsigned char *imageDecoder(const unsigned char *d, size_t n, int bl, int bh, int *l, int *h) {
    int sl, sh, c;
    unsigned char *s, *o;
    if(d == NULL || n < 12 || n > IMAGE_OCTETS || bl <= 0 || bh <= 0) return NULL;
    if(memcmp(d, "RIFF", 4) == 0 && memcmp(d + 8, "WEBP", 4) == 0) return webp(d, n, bl, bh, l, h);
    if(!stbi_info_from_memory(d, n, &sl, &sh, &c) || !permise(sl, sh)) return NULL;
    if((s = stbi_load_from_memory(d, n, &sl, &sh, &c, 4)) == NULL) return NULL;
    if(!permise(sl, sh)) { stbi_image_free(s); return NULL; }
    ajuster(sl, sh, bl, bh, l, h);
    o = reduire(s, sl, sh, *l, *h);
    stbi_image_free(s);
    return o;
}
#else
unsigned char *imageDecoder(const unsigned char *d, size_t n, int bl, int bh, int *l, int *h) { (void)d; (void)n; (void)bl; (void)bh; (void)l; (void)h; return NULL; }
#endif
