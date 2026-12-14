#include "gdt.h"
#include "idt.h"
#include "keyboard.h"
#include "logo.h"
#include "multiboot.h"
#include "shell.h"
#include "timer.h"
#include "terminal.h"

/* ---------- Effet machine à écrire ---------- */

#define DELAI_LETTRE 10  // ms entre deux lettres (= 1 tick du PIT)
#define DELAI_LIGNE 150  // ms de silence après chaque ligne

// Écrit lettre par lettre. Les octets de continuation UTF-8 (ex. 2e octet de "é")
// ne déclenchent pas d'attente : une lettre accentuée ne dure pas deux fois plus longtemps.
static void ecrire_lentement(const char *s, uint32_t delai)
{
    for (int i = 0; s[i] != '\0'; i++)
    {
        terminal_putchar(s[i]);
        if (((uint8_t)s[i] & 0xC0) != 0x80)
            timer_sleep(delai);
    }
}

// Ligne de démarrage : "[ ok ]" (ou "[ !! ]") en couleur, message mystérieux tapé lettre
// par lettre en blanc, puis détail technique affiché d'un coup en gris
static void etape(int ok, const char *msg, const char *detail)
{
    terminal_setcolor(vga_couleur(ok ? VGA_VERT_CLAIR : VGA_JAUNE, VGA_NOIR));
    terminal_write(ok ? "[ ok ] " : "[ !! ] ");
    terminal_setcolor(vga_couleur(VGA_BLANC, VGA_NOIR));
    ecrire_lentement(msg, DELAI_LETTRE);
    terminal_setcolor(vga_couleur(VGA_GRIS_FONCE, VGA_NOIR));
    terminal_printf("  // %s\n", detail);
    timer_sleep(DELAI_LIGNE);
}

// Appelé par _start avec le contenu de EAX (magic) et EBX (structure d'infos GRUB)
void kernel_main(uint32_t magic, const multiboot_info_t *mbi)
{
    // Sans magic valide, EBX ne pointe vers rien de fiable : on n'utilise pas mbi
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
        mbi = 0;

    // La console est prête avant tout le reste : chaque étape peut afficher son état
    terminal_init(mbi);

    /*
     * Phase 1 : mise en route silencieuse (quelques microsecondes).
     * L'effet machine à écrire a besoin du timer, donc de la GDT, de l'IDT et des
     * interruptions : on les active d'abord, le récit du démarrage vient ensuite.
     */
    init_gdt();
    init_idt();
    init_timer();
    __asm__ volatile("int $0x03"); // auto-test : le handler incrémente un compteur et rend la main
    __asm__ volatile("sti");

    // Le 8042 se configure par échanges sur le port 0x60 : l'IRQ 1 ne doit pas
    // venir voler ses réponses au milieu, d'où la section sans interruptions
    __asm__ volatile("cli");
    init_keyboard();
    __asm__ volatile("sti");

    /* Phase 2 : le récit, tapé à la machine */
    const char *logo[] = {
        "  ___                   ___  ___ ",
        " |   \\ __ _ _  _ _ _   / _ \\/ __|",
        " | |) / _` | || | ' \\ | (_) \\__ \\",
        " |___/\\__,_|\\_, |_||_| \\___/|___/",
        "            |__/                 "};

    timer_sleep(300);

    // En graphique : le vrai logo, qui sort lentement de l'obscurité.
    // En mode texte (ou si l'image ne tient pas) : le logo ASCII, ligne par ligne.
    terminal_image_luminosite(0);
    if (terminal_image(logo_pixels, logo_largeur, logo_hauteur))
    {
        for (int lum = 8; lum <= 256; lum += 8)
        {
            terminal_image_luminosite(lum);
            timer_sleep(30);
        }
    }
    else
    {
        terminal_setcolor(vga_couleur(VGA_CYAN_CLAIR, VGA_NOIR));
        for (int row = 0; row < 5; row++)
        {
            terminal_printf("%s\n", logo[row]);
            timer_sleep(80);
        }
    }
    terminal_putchar('\n');
    timer_sleep(400);

    if (terminal_graphique())
    {
        // Pas de etape() ici : le détail contient des nombres, il passe par terminal_printf
        terminal_setcolor(vga_couleur(VGA_VERT_CLAIR, VGA_NOIR));
        terminal_write("[ ok ] ");
        terminal_setcolor(vga_couleur(VGA_BLANC, VGA_NOIR));
        ecrire_lentement("Les yeux s'ouvrent sur le monde...", DELAI_LETTRE);
        terminal_setcolor(vga_couleur(VGA_GRIS_FONCE, VGA_NOIR));
        terminal_printf("  // framebuffer VESA %ux%u, %u bits, console %dx%d\n",
                        mbi->framebuffer_width, mbi->framebuffer_height,
                        (uint32_t)mbi->framebuffer_bpp, terminal_cols(), terminal_rows());
        timer_sleep(DELAI_LIGNE);
    }
    else
        etape(0, "La vision reste floue... on se contentera des lettres.",
              "pas de framebuffer, mode texte VGA 80x25");

    etape(1, "Les frontières de la mémoire sont tracées.", "GDT, modèle plat");
    etape(1, "Mise sur écoute des signaux venus du dehors.", "IDT + PIC 8259");
    if (idt_breakpoints() == 1)
        etape(1, "Un appel lancé dans le vide... et un écho revient.", "int 0x03 intercepté");
    else
        etape(0, "Un appel lancé dans le vide... mais rien ne revient.", "int 0x03 non reçu");
    etape(1, "Un pouls se fait entendre. Cent battements par seconde.", "PIT 8254, IRQ 0");
    etape(1, "Quelqu'un, quelque part, peut désormais parler.", "clavier PS/2, IRQ 1");

    // Les points de suspension s'égrènent comme un modem qui cherche la ligne
    terminal_setcolor(vga_couleur(VGA_CYAN_CLAIR, VGA_NOIR));
    terminal_putchar('\n');
    ecrire_lentement(">> Tentative de connexion à Dayn.OS", 25);
    ecrire_lentement("...", 450);
    terminal_putchar('\n');
    timer_sleep(300);
    ecrire_lentement(">> Connexion établie. ", 25);
    timer_sleep(500);
    ecrire_lentement("Bienvenue, Dayn.\n\n", 60);

    // Les touches frappées pendant le récit attendent dans le tampon : le shell les lira
    shell_init();

    // Boucle principale : le clavier remplit un tampon (en IRQ), le shell le vide (ici, hors IRQ).
    // Ainsi une commande longue ne bloque jamais les interruptions.
    for (;;)
    {
        // Filet de sécurité : relève le 8042 au cas où une IRQ 1 aurait été manquée.
        // Interruptions coupées pour ne pas être doublé par l'IRQ 1 au milieu de la lecture.
        __asm__ volatile("cli");
        keyboard_isr();
        __asm__ volatile("sti");

        char c;
        while ((c = keyboard_getchar()) != 0)
            shell_input(c);

        // "sti; hlt" est atomique : aucune IRQ ne peut se glisser entre le test et la mise en veille
        __asm__ volatile("cli");
        if (keyboard_has_char())
            __asm__ volatile("sti");
        else
            __asm__ volatile("sti; hlt");
    }
}
