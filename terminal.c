#include "terminal.h"
#include "io.h"
#include <stdarg.h>

#define VGA_LARGEUR 80
#define VGA_HAUTEUR 25

// volatile : la carte vidéo lit cette mémoire, aucune écriture ne doit être optimisée
static volatile uint16_t *const vga = (volatile uint16_t *)0xB8000;

static int term_row = 0;
static int term_col = 0;
static uint8_t term_color = 0x07; // gris clair sur noir

static inline uint16_t vga_entry(char c, uint8_t color)
{
    return (uint16_t)(unsigned char)c | ((uint16_t)color << 8);
}

// Déplace le curseur clignotant matériel (registres 0x0E/0x0F du contrôleur CRTC)
static void update_hw_cursor(void)
{
    uint16_t pos = (uint16_t)(term_row * VGA_LARGEUR + term_col);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

// Remonte tout l'écran d'une ligne et vide la dernière
static void scroll(void)
{
    for (int i = 0; i < (VGA_HAUTEUR - 1) * VGA_LARGEUR; i++)
        vga[i] = vga[i + VGA_LARGEUR];
    for (int col = 0; col < VGA_LARGEUR; col++)
        vga[(VGA_HAUTEUR - 1) * VGA_LARGEUR + col] = vga_entry(' ', term_color);
    term_row = VGA_HAUTEUR - 1;
}

static void newline(void)
{
    term_col = 0;
    if (++term_row >= VGA_HAUTEUR)
        scroll();
}

void terminal_clear(void)
{
    for (int i = 0; i < VGA_LARGEUR * VGA_HAUTEUR; i++)
        vga[i] = vga_entry(' ', term_color);
    term_row = 0;
    term_col = 0;
    update_hw_cursor();
}

void terminal_init(void)
{
    term_color = vga_couleur(VGA_GRIS_CLAIR, VGA_NOIR);
    terminal_clear();
}

void terminal_setcolor(uint8_t color)
{
    term_color = color;
}

void terminal_putat(char c, uint8_t color, int col, int row)
{
    if (col < 0 || col >= VGA_LARGEUR || row < 0 || row >= VGA_HAUTEUR)
        return;
    vga[row * VGA_LARGEUR + col] = vga_entry(c, color);
}

// Écrit un caractère sans mettre à jour le curseur matériel (coûteux : 4 accès ports)
static void putchar_raw(char c)
{
    if (c == '\n')
    {
        newline();
    }
    else if (c == '\b')
    {
        // Recule d'une case, en remontant à la ligne précédente si besoin
        if (term_col > 0)
            term_col--;
        else if (term_row > 0)
        {
            term_row--;
            term_col = VGA_LARGEUR - 1;
        }
        vga[term_row * VGA_LARGEUR + term_col] = vga_entry(' ', term_color);
    }
    else if (c == '\t')
    {
        // Avance jusqu'à la prochaine colonne multiple de 4
        do
            putchar_raw(' ');
        while (term_col % 4 != 0);
    }
    else
    {
        vga[term_row * VGA_LARGEUR + term_col] = vga_entry(c, term_color);
        if (++term_col >= VGA_LARGEUR)
            newline(); // retour à la ligne automatique
    }
}

void terminal_putchar(char c)
{
    putchar_raw(c);
    update_hw_cursor();
}

void terminal_write(const char *str)
{
    for (int i = 0; str[i] != '\0'; i++)
        putchar_raw(str[i]);
    update_hw_cursor();
}

// Affiche un entier non signé dans la base donnée (10 ou 16)
static void print_unsigned(uint32_t n, uint32_t base)
{
    const char *chiffres = "0123456789ABCDEF";
    char tampon[10]; // 2^32 - 1 tient sur 10 chiffres décimaux
    int i = 0;

    do
    {
        tampon[i++] = chiffres[n % base];
        n /= base;
    } while (n != 0);

    // Les chiffres ont été produits du plus faible au plus fort : on les inverse
    while (i > 0)
        putchar_raw(tampon[--i]);
}

void terminal_printf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);

    for (int i = 0; fmt[i] != '\0'; i++)
    {
        if (fmt[i] != '%')
        {
            putchar_raw(fmt[i]);
            continue;
        }

        switch (fmt[++i])
        {
        case 's':
        {
            const char *s = va_arg(args, const char *);
            for (int j = 0; s[j] != '\0'; j++)
                putchar_raw(s[j]);
            break;
        }
        case 'c':
            putchar_raw((char)va_arg(args, int));
            break;
        case 'd':
        {
            int32_t n = va_arg(args, int32_t);
            if (n < 0)
            {
                putchar_raw('-');
                // Conversion en non signé avant la négation : -INT32_MIN déborderait
                print_unsigned(0u - (uint32_t)n, 10);
            }
            else
                print_unsigned((uint32_t)n, 10);
            break;
        }
        case 'u':
            print_unsigned(va_arg(args, uint32_t), 10);
            break;
        case 'x':
            print_unsigned(va_arg(args, uint32_t), 16);
            break;
        case '%':
            putchar_raw('%');
            break;
        case '\0':
            i--; // '%' en fin de chaîne : on s'arrête proprement
            break;
        default:
            // Spécificateur inconnu : on l'affiche tel quel
            putchar_raw('%');
            putchar_raw(fmt[i]);
            break;
        }
    }

    va_end(args);
    update_hw_cursor();
}
