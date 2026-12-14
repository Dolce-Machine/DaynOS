#include "terminal.h"
#include "font.h"
#include "io.h"
#include <stdarg.h>

/*
 * La console est une grille de cellules (caractère + attribut couleur, comme en VGA texte).
 * Toute modification passe par cells[], puis draw_cell() la reproduit à l'écran via
 * l'un des deux moteurs de rendu :
 *   - graphique : framebuffer linéaire fourni par GRUB, chaque cellule = glyphe 8x16 pixels
 *   - texte     : repli sur la mémoire VGA 0xB8000 (80x25) si GRUB n'a pas de mode graphique
 * Le reste du noyau ne voit que l'API de terminal.h et ignore quel moteur est actif.
 */

#define MAX_COLS 160 // jusqu'à 1280 pixels de large
#define MAX_ROWS 64  // jusqu'à 1024 pixels de haut

static uint16_t cells[MAX_COLS * MAX_ROWS];
static int cols = 80;
static int rows = 25;

static int term_row = 0;
static int term_col = 0;
static uint8_t term_color = 0x07; // gris clair sur noir

// Décodage UTF-8 en cours (les sources C sont en UTF-8 : "é" = 0xC3 0xA9)
static uint32_t utf8_cp = 0;
static int utf8_reste = 0;

/* ---------- Moteur texte VGA ---------- */

static volatile uint16_t *const vga = (volatile uint16_t *)0xB8000;

/* ---------- Moteur graphique ---------- */

static int graphique = 0;
static volatile uint8_t *fb; // volatile : la carte vidéo lit cette mémoire
static uint32_t fb_pitch;    // octets par ligne de pixels
static uint32_t fb_octets;   // octets par pixel (2, 3 ou 4)
static uint32_t palette[16]; // les 16 couleurs VGA, déjà encodées au format du framebuffer

// Curseur logiciel (le curseur matériel n'existe qu'en mode texte)
static int curseur_col = -1;
static int curseur_row = -1;

// RGB des 16 couleurs de la palette VGA standard
static const uint8_t vga_rgb[16][3] = {
    {0x00, 0x00, 0x00}, {0x00, 0x00, 0xAA}, {0x00, 0xAA, 0x00}, {0x00, 0xAA, 0xAA},
    {0xAA, 0x00, 0x00}, {0xAA, 0x00, 0xAA}, {0xAA, 0x55, 0x00}, {0xAA, 0xAA, 0xAA},
    {0x55, 0x55, 0x55}, {0x55, 0x55, 0xFF}, {0x55, 0xFF, 0x55}, {0x55, 0xFF, 0xFF},
    {0xFF, 0x55, 0x55}, {0xFF, 0x55, 0xFF}, {0xFF, 0xFF, 0x55}, {0xFF, 0xFF, 0xFF},
};

// Place une composante 8 bits à sa position dans le pixel, réduite à sa taille de masque
static uint32_t composante(uint8_t valeur, uint8_t position, uint8_t taille)
{
    return ((uint32_t)valeur >> (8 - taille)) << position;
}

static inline void put_pixel(volatile uint8_t *p, uint32_t couleur)
{
    switch (fb_octets)
    {
    case 4:
        *(volatile uint32_t *)p = couleur;
        break;
    case 3:
        p[0] = (uint8_t)couleur;
        p[1] = (uint8_t)(couleur >> 8);
        p[2] = (uint8_t)(couleur >> 16);
        break;
    default:
        *(volatile uint16_t *)p = (uint16_t)couleur;
        break;
    }
}

// Accepte le framebuffer GRUB s'il est utilisable : RGB, 16/24/32 bpp, adressable en 32 bits
static int init_framebuffer(const multiboot_info_t *mbi)
{
    if (mbi == 0 || !(mbi->flags & MULTIBOOT_INFO_FRAMEBUFFER))
        return 0;
    if (mbi->framebuffer_type != MULTIBOOT_FB_TYPE_RGB)
        return 0;
    if (mbi->framebuffer_bpp != 16 && mbi->framebuffer_bpp != 24 && mbi->framebuffer_bpp != 32)
        return 0;
    if (mbi->framebuffer_addr > 0xFFFFFFFFull) // inaccessible sans pagination PAE
        return 0;

    fb = (volatile uint8_t *)(uintptr_t)mbi->framebuffer_addr;
    fb_pitch = mbi->framebuffer_pitch;
    fb_octets = mbi->framebuffer_bpp / 8;

    cols = (int)(mbi->framebuffer_width / FONT_LARGEUR);
    rows = (int)(mbi->framebuffer_height / FONT_HAUTEUR);
    if (cols > MAX_COLS)
        cols = MAX_COLS;
    if (rows > MAX_ROWS)
        rows = MAX_ROWS;

    for (int i = 0; i < 16; i++)
        palette[i] = composante(vga_rgb[i][0], mbi->red_field_position, mbi->red_mask_size) |
                     composante(vga_rgb[i][1], mbi->green_field_position, mbi->green_mask_size) |
                     composante(vga_rgb[i][2], mbi->blue_field_position, mbi->blue_mask_size);
    return 1;
}

/* ---------- Rendu d'une cellule ---------- */

static inline uint16_t make_cell(uint8_t c, uint8_t color)
{
    return (uint16_t)c | ((uint16_t)color << 8);
}

// La police matérielle du mode texte VGA est en CP437, pas en Latin-1 :
// on convertit les lettres accentuées du français, le reste devient '?'
static uint8_t latin1_vers_cp437(uint8_t c)
{
    if (c < 0x80)
        return c;
    switch (c)
    {
    case 0xE0: return 0x85; // à
    case 0xE2: return 0x83; // â
    case 0xE7: return 0x87; // ç
    case 0xE8: return 0x8A; // è
    case 0xE9: return 0x82; // é
    case 0xEA: return 0x88; // ê
    case 0xEB: return 0x89; // ë
    case 0xEE: return 0x8C; // î
    case 0xEF: return 0x8B; // ï
    case 0xF4: return 0x93; // ô
    case 0xF9: return 0x97; // ù
    case 0xFB: return 0x96; // û
    case 0xFC: return 0x81; // ü
    case 0xC9: return 0x90; // É
    case 0xC7: return 0x80; // Ç
    default:   return '?';
    }
}

// Reproduit cells[row][col] à l'écran
static void draw_cell(int col, int row)
{
    uint16_t cell = cells[row * cols + col];
    uint8_t c = (uint8_t)(cell & 0xFF);
    uint8_t attr = (uint8_t)(cell >> 8);

    if (!graphique)
    {
        c = latin1_vers_cp437(c);
        vga[row * cols + col] = make_cell(c, attr);
        return;
    }

    uint32_t avant = palette[attr & 0x0F];
    uint32_t fond = palette[attr >> 4];
    const uint8_t *glyphe = font_8x16[c];
    volatile uint8_t *ligne = fb + (uint32_t)row * FONT_HAUTEUR * fb_pitch +
                              (uint32_t)col * FONT_LARGEUR * fb_octets;

    for (int y = 0; y < FONT_HAUTEUR; y++)
    {
        uint8_t bits = glyphe[y];
        for (int x = 0; x < FONT_LARGEUR; x++)
            put_pixel(ligne + x * fb_octets, (bits & (0x80 >> x)) ? avant : fond);
        ligne += fb_pitch;
    }
}

static void set_cell(int col, int row, uint8_t c, uint8_t color)
{
    cells[row * cols + col] = make_cell(c, color);
    draw_cell(col, row);
}

/* ---------- Curseur ---------- */

static void update_cursor(void)
{
    if (!graphique)
    {
        // Curseur clignotant matériel (registres 0x0E/0x0F du contrôleur CRTC)
        uint16_t pos = (uint16_t)(term_row * cols + term_col);
        outb(0x3D4, 0x0F);
        outb(0x3D5, (uint8_t)(pos & 0xFF));
        outb(0x3D4, 0x0E);
        outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
        return;
    }

    // Efface l'ancien curseur en redessinant sa cellule, puis souligne la nouvelle position
    if (curseur_col >= 0)
        draw_cell(curseur_col, curseur_row);

    uint32_t couleur = palette[term_color & 0x0F];
    volatile uint8_t *p = fb + ((uint32_t)term_row * FONT_HAUTEUR + FONT_HAUTEUR - 2) * fb_pitch +
                          (uint32_t)term_col * FONT_LARGEUR * fb_octets;
    for (int y = 0; y < 2; y++)
    {
        for (int x = 0; x < FONT_LARGEUR; x++)
            put_pixel(p + x * fb_octets, couleur);
        p += fb_pitch;
    }
    curseur_col = term_col;
    curseur_row = term_row;
}

/* ---------- Défilement et retour à la ligne ---------- */

// Remonte toute la grille d'une ligne. Seules les cellules qui changent sont redessinées :
// en graphique, une console peu remplie défile ainsi bien plus vite qu'en recopiant les pixels.
static void scroll(void)
{
    for (int i = 0; i < (rows - 1) * cols; i++)
    {
        uint16_t nouvelle = cells[i + cols];
        if (cells[i] != nouvelle)
        {
            cells[i] = nouvelle;
            draw_cell(i % cols, i / cols);
        }
    }
    for (int col = 0; col < cols; col++)
        set_cell(col, rows - 1, ' ', term_color);
    term_row = rows - 1;
}

static void newline(void)
{
    term_col = 0;
    if (++term_row >= rows)
        scroll();
}

/* ---------- API publique ---------- */

void terminal_clear(void)
{
    for (int row = 0; row < rows; row++)
        for (int col = 0; col < cols; col++)
            set_cell(col, row, ' ', term_color);
    term_row = 0;
    term_col = 0;
    curseur_col = -1; // l'ancien curseur a été effacé avec le reste
    update_cursor();
}

void terminal_init(const multiboot_info_t *mbi)
{
    graphique = init_framebuffer(mbi);
    if (!graphique)
    {
        cols = 80;
        rows = 25;
    }
    term_color = vga_couleur(VGA_GRIS_CLAIR, VGA_NOIR);
    terminal_clear();
}

void terminal_setcolor(uint8_t color)
{
    term_color = color;
}

int terminal_cols(void)
{
    return cols;
}

int terminal_rows(void)
{
    return rows;
}

int terminal_graphique(void)
{
    return graphique;
}

void terminal_putat(char c, uint8_t color, int col, int row)
{
    if (col < 0 || col >= cols || row < 0 || row >= rows)
        return;
    set_cell(col, row, (uint8_t)c, color);
}

// Affiche un glyphe à la position du curseur et avance
static void put_glyph(uint8_t c)
{
    set_cell(term_col, term_row, c, term_color);
    if (++term_col >= cols)
        newline(); // retour à la ligne automatique
}

// Écrit un caractère sans mettre à jour le curseur (évite de le redessiner à chaque lettre)
static void putchar_raw(char ch)
{
    uint8_t c = (uint8_t)ch;

    // Octets non ASCII : décodage UTF-8. Les points de code <= 0xFF (Latin-1 : é, è, à, ç...)
    // correspondent directement à un glyphe de la police ; les autres deviennent '?'.
    if (c >= 0x80)
    {
        if ((c & 0xC0) == 0x80) // octet de continuation
        {
            if (utf8_reste == 0)
                return; // continuation orpheline : ignorée
            utf8_cp = (utf8_cp << 6) | (c & 0x3F);
            if (--utf8_reste == 0)
                put_glyph(utf8_cp <= 0xFF ? (uint8_t)utf8_cp : '?');
        }
        else if ((c & 0xE0) == 0xC0)
        {
            utf8_cp = c & 0x1F;
            utf8_reste = 1;
        }
        else if ((c & 0xF0) == 0xE0)
        {
            utf8_cp = c & 0x0F;
            utf8_reste = 2;
        }
        else if ((c & 0xF8) == 0xF0)
        {
            utf8_cp = c & 0x07;
            utf8_reste = 3;
        }
        return;
    }
    utf8_reste = 0;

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
            term_col = cols - 1;
        }
        set_cell(term_col, term_row, ' ', term_color);
    }
    else if (c == '\t')
    {
        // Avance jusqu'à la prochaine colonne multiple de 4
        do
            put_glyph(' ');
        while (term_col % 4 != 0);
    }
    else if (c >= ' ')
    {
        put_glyph(c);
    }
}

void terminal_putchar(char c)
{
    putchar_raw(c);
    update_cursor();
}

void terminal_write(const char *str)
{
    for (int i = 0; str[i] != '\0'; i++)
        putchar_raw(str[i]);
    update_cursor();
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
    update_cursor();
}
