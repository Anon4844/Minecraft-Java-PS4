#ifndef JPEG_H
#define JPEG_H
#include <stdint.h>
int jpegEcrire(const uint8_t *rvb, int w, int h, int qualite, uint8_t *out);
#endif
