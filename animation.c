#include "animation.h"
#include "logo.h"
#include "message.h"
#include "terminal.h"
#include "timer.h"

#define FONDU_PAS 8     // incrément de luminosité (sur 256) : 32 étapes
#define FONDU_DELAI 30  // ms par étape : environ 1 seconde au total

static const char *logo_ascii[] = {
    "  ___                   ___  ___ ",
    " |   \\ __ _ _  _ _ _   / _ \\/ __|",
    " | |) / _` | || | ' \\ | (_) \\__ \\",
    " |___/\\__,_|\\_, |_||_| \\___/|___/",
    "            |__/                 "};

// Les octets de continuation UTF-8 (ex. 2e octet de "é") ne déclenchent pas d'attente :
// une lettre accentuée ne dure pas deux fois plus longtemps qu'une autre
void animation_taper(const char *s, uint32_t delai)
{
    for (int i = 0; s[i] != '\0'; i++)
    {
        terminal_putchar(s[i]);
        if (((uint8_t)s[i] & 0xC0) != 0x80)
            timer_sleep(delai);
    }
}

void animation_message_cache(void)
{
    // 1. Le noir, et un signal qui arrive de nulle part
    terminal_setcolor(vga_couleur(VGA_GRIS_CLAIR, VGA_NOIR));
    terminal_clear();
    timer_sleep(1200);

    terminal_setcolor(vga_couleur(VGA_GRIS_FONCE, VGA_NOIR));
    animation_taper(">> signal entrant", 40);
    animation_taper("...", 500);
    terminal_putchar('\n');
    timer_sleep(500);
    animation_taper(">> identité confirmée : Dayn\n", 40);
    timer_sleep(500);
    animation_taper(">> déchiffrement", 40);
    animation_taper("......", 300);
    terminal_putchar('\n');
    timer_sleep(900);

    // 2. Le message lui-même, sur un écran vierge
    terminal_setcolor(vga_couleur(VGA_GRIS_CLAIR, VGA_NOIR));
    terminal_clear();
    timer_sleep(800);
    terminal_setcolor(vga_couleur(VGA_BLANC, VGA_NOIR));
    for (int i = 0; message_cache[i] != 0; i++)
    {
        if (message_cache[i][0] == '\0')
        {
            terminal_putchar('\n');
            timer_sleep(700); // ligne vide : on laisse respirer
            continue;
        }
        animation_taper(message_cache[i], 30);
        terminal_putchar('\n');
        timer_sleep(350);
    }

    // 3. La signature : le visage de Dayn.OS sort du noir
    timer_sleep(1000);
    terminal_putchar('\n');
    animation_logo();
    terminal_putchar('\n');
    terminal_setcolor(vga_couleur(VGA_GRIS_FONCE, VGA_NOIR));
    animation_taper(">> transmission de Pixie, fin.\n\n", 40);
}

void animation_logo(void)
{
    // L'image est posée noire, puis éclaircie pas à pas
    terminal_image_luminosite(0);
    if (terminal_image(logo_pixels, logo_largeur, logo_hauteur))
    {
        for (int lum = FONDU_PAS; lum <= 256; lum += FONDU_PAS)
        {
            terminal_image_luminosite(lum);
            timer_sleep(FONDU_DELAI);
        }
        return;
    }

    // Mode texte (ou image trop grande) : le logo ASCII
    terminal_setcolor(vga_couleur(VGA_CYAN_CLAIR, VGA_NOIR));
    for (int row = 0; row < 5; row++)
    {
        terminal_printf("%s\n", logo_ascii[row]);
        timer_sleep(80);
    }
}
