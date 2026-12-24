/* Seul type de X11 dont Java2D a besoin ici (rect.h). */
#ifndef PS4_XLIB_H
#define PS4_XLIB_H
typedef struct { short x, y; unsigned short width, height; } XRectangle;
#endif
