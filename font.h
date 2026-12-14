#ifndef FONT_H
#define FONT_H

#include <stdint.h>

#define FONT_LARGEUR 8
#define FONT_HAUTEUR 16

// Police bitmap 8x16 indexée par code Latin-1 (0-255) : 1 octet par ligne de pixels,
// bit 7 = pixel le plus à gauche. Générée par tools/psf2c.py (voir font.c).
extern const uint8_t font_8x16[256][FONT_HAUTEUR];

#endif
