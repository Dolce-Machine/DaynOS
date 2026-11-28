#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdint.h>

// Palette matérielle du mode texte VGA (4 bits par couleur)
enum vga_color
{
    VGA_NOIR = 0,
    VGA_BLEU = 1,
    VGA_VERT = 2,
    VGA_CYAN = 3,
    VGA_ROUGE = 4,
    VGA_MAGENTA = 5,
    VGA_MARRON = 6,
    VGA_GRIS_CLAIR = 7,
    VGA_GRIS_FONCE = 8,
    VGA_BLEU_CLAIR = 9,
    VGA_VERT_CLAIR = 10,
    VGA_CYAN_CLAIR = 11,
    VGA_ROUGE_CLAIR = 12,
    VGA_MAGENTA_CLAIR = 13,
    VGA_JAUNE = 14,
    VGA_BLANC = 15,
};

// Assemble l'octet d'attribut : fond sur les 4 bits hauts, texte sur les 4 bits bas
static inline uint8_t vga_couleur(enum vga_color texte, enum vga_color fond)
{
    return (uint8_t)(texte | (fond << 4));
}

// Console texte 80x25 avec curseur et défilement automatique
void terminal_init(void);
void terminal_clear(void);
void terminal_setcolor(uint8_t color);
void terminal_putchar(char c); // gère '\n', '\b' et '\t'
void terminal_write(const char *str);
void terminal_printf(const char *fmt, ...); // %s %c %d %u %x %%

// Écriture à une position absolue, sans déplacer le curseur (témoins de debug)
void terminal_putat(char c, uint8_t color, int col, int row);

#endif
