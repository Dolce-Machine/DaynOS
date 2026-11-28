#include "gdt.h"
#include "idt.h"
#include "keyboard.h"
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

    init_keyboard();
    print_ok("Pilote Clavier PS/2 actif (IRQ 1 - Port 0x60)");
    terminal_putchar('\n');

    // Affichage du prompt puis activation des IRQ matérielles
    keyboard_prompt();
    __asm__ volatile("sti");

    // Boucle principale : vide tout octet résiduel puis met le CPU en veille jusqu'à la prochaine IRQ
    for (;;)
    {
        keyboard_isr();
        __asm__ volatile("hlt");
    }
}
