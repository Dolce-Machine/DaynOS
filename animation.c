#include "animation.h"
#include "logo.h"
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
