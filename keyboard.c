#include "keyboard.h"
#include "io.h"
#include "terminal.h"

#define INPUT_MAX 128

static int input_len = 0; // nombre de caractères tapés après le prompt
static uint8_t irq_pulse = 0;

static const char scancode_azerty[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', ')', '=', '\b',
    '\t', 'a', 'z', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '^', '$', '\n',
    0, 'q', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 'm', '%', '*', 0,
    '<', 'w', 'x', 'c', 'v', 'b', 'n', ',', ';', ':', '!', 0, '*', 0, ' '};

static void kbd_wait_write(void)
{
    uint32_t timeout = 100000;
    while ((inb(0x64) & 0x02) && timeout--)
    {
    }
}

static void kbd_wait_read(void)
{
    uint32_t timeout = 100000;
    while (!(inb(0x64) & 0x01) && timeout--)
    {
    }
}

void keyboard_prompt(void)
{
    terminal_setcolor(vga_couleur(VGA_CYAN_CLAIR, VGA_NOIR));
    terminal_write("Dayn.OS # ");
    terminal_setcolor(vga_couleur(VGA_BLANC, VGA_NOIR));
    input_len = 0;
}

void init_keyboard(void)
{
    // 1. Désactiver temporairement le port PS/2 pendant la configuration
    kbd_wait_write();
    outb(0x64, 0xAD);

    // 2. Vider complètement le tampon de sortie 0x60
    while (inb(0x64) & 0x01)
    {
        inb(0x60);
    }

    // 3. Lire, modifier et réécrire l'octet de configuration du contrôleur 8042
    kbd_wait_write();
    outb(0x64, 0x20);
    kbd_wait_read();
    uint8_t config = inb(0x60);

    config |= (1 << 0) | (1 << 6); // Active IRQ 1 (bit 0) et traduction Set 1 (bit 6)
    config &= ~(1 << 4);           // Active l'horloge du port PS/2 (bit 4 à 0)

    kbd_wait_write();
    outb(0x64, 0x60);
    kbd_wait_write();
    outb(0x60, config);

    // 4. Réactiver le port PS/2 (0xAE) et le balayage clavier (0xF4)
    kbd_wait_write();
    outb(0x64, 0xAE);

    kbd_wait_write();
    outb(0x60, 0xF4);
    kbd_wait_read();
    inb(0x60); // Consomme l'acquittement 0xFA

    // 5. Acquitter toute interruption en attente sur le PIC
    outb(0x20, 0x20);
}

void keyboard_isr(void)
{
    while (inb(0x64) & 0x01)
    {
        uint8_t scancode = inb(0x60);

        // Témoin visuel en haut à droite de l'écran à chaque signal reçu du port 0x60
        irq_pulse++;
        terminal_putat((char)('0' + (irq_pulse % 10)), vga_couleur(VGA_BLANC, VGA_VERT), 79, 0);

        if (scancode & 0x80)
        {
            continue;
        }

        char c = scancode_azerty[scancode];

        if (c == '\b')
        {
            // On n'efface que ce qui a été tapé, jamais le prompt
            if (input_len > 0)
            {
                input_len--;
                terminal_putchar('\b');
            }
        }
        else if (c == '\n')
        {
            terminal_putchar('\n');
            keyboard_prompt();
        }
        else if (c >= ' ' && input_len < INPUT_MAX)
        {
            // Caractères imprimables uniquement (Échap et Tab sont ignorés)
            terminal_putchar(c);
            input_len++;
        }
    }
}
