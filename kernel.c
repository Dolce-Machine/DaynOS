#include "gdt.h"
#include "idt.h"
#include "keyboard.h"
#include "shell.h"
#include "timer.h"
#include "terminal.h"

static void print_ok(const char *msg)
{
    terminal_setcolor(vga_couleur(VGA_VERT_CLAIR, VGA_NOIR));
    terminal_printf("[OK] %s\n", msg);
}

void kernel_main(void)
{
    // La console est prête avant tout le reste : chaque étape peut afficher son état
    terminal_init();

    const char *logo[] = {
        "  ___                   ___  ___ ",
        " |   \\ __ _ _  _ _ _   / _ \\/ __|",
        " | |) / _` | || | ' \\ | (_) \\__ \\",
        " |___/\\__,_|\\_, |_||_| \\___/|___/",
        "            |__/                 "};

    terminal_setcolor(vga_couleur(VGA_CYAN_CLAIR, VGA_NOIR));
    for (int row = 0; row < 5; row++)
        terminal_printf("%s\n", logo[row]);
    terminal_putchar('\n');

    init_gdt();
    print_ok("GDT initialisee (Flat Memory Model - Ring 0/3)");

    init_idt();
    print_ok("IDT & PIC 8259 initialises (ISR 0-31 / IRQ 32-47)");

    // Auto-test d'interruption logicielle : le handler affiche son propre message
    __asm__ volatile("int $0x03");

    init_timer();
    print_ok("Timer PIT 8254 actif (IRQ 0 - 100 Hz)");

    init_keyboard();
    print_ok("Pilote Clavier PS/2 actif (IRQ 1 - Port 0x60)");
    terminal_putchar('\n');

    // Affichage du prompt puis activation des IRQ matérielles
    shell_init();
    __asm__ volatile("sti");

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
