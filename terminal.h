#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdint.h>
#include "multiboot.h"

// Palette 16 couleurs héritée du mode texte VGA (4 bits par couleur).
// En mode graphique, terminal.c la convertit en RGB : l'API reste identique.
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

// Console avec curseur et défilement automatique.
// mbi : infos GRUB ; si un framebuffer RGB est fourni, rendu en pixels (police 8x16),
// sinon (mbi NULL ou pas de framebuffer) repli sur le mode texte VGA 80x25.
void terminal_init(const multiboot_info_t *mbi);
void terminal_clear(void);
void terminal_setcolor(uint8_t color);
void terminal_putchar(char c); // gère '\n', '\b', '\t' et l'UTF-8 (caractères Latin-1)
void terminal_write(const char *str);
void terminal_printf(const char *fmt, ...); // %s %c %d %u %x %%

// Écriture à une position absolue, sans déplacer le curseur (témoins de debug)
void terminal_putat(char c, uint8_t color, int col, int row);

// Affiche une image RGB (3 octets par pixel) centrée sous le curseur, qui passe dessous.
// Elle défile avec le texte. Une seule image à la fois. Renvoie 0 en mode texte
// (ou si elle est trop grande) : l'appelant prévoit alors un remplaçant.
int terminal_image(const uint8_t *rgb, int largeur, int hauteur);

// Luminosité de l'image (0 = noire, 256 = normale), redessinée aussitôt : sert aux fondus
void terminal_image_luminosite(int luminosite);

// Dimensions de la grille de caractères (80x25 en texte, 128x48 en 1024x768)
int terminal_cols(void);
int terminal_rows(void);

// 1 si le rendu se fait dans un framebuffer graphique, 0 en mode texte VGA
int terminal_graphique(void);

#endif
