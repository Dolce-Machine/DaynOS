#include "keyboard.h"
#include "io.h"
#include "terminal.h"

// Tampon circulaire entre l'IRQ (producteur) et la boucle principale (consommateur).
// Une seule écriture de chaque côté : kbd_head n'est modifié que par keyboard_isr,
// kbd_tail que par keyboard_getchar -> pas besoin de verrou sur un CPU unique.
#define KBD_BUFFER_SIZE 64

static volatile char kbd_buffer[KBD_BUFFER_SIZE];
static volatile uint32_t kbd_head = 0;
static volatile uint32_t kbd_tail = 0;
static uint8_t irq_pulse = 0;
static int kbd_present = 0; // 0 tant que le contrôleur 8042 n'a pas été détecté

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

static void kbd_push(char c)
{
    uint32_t next = (kbd_head + 1) % KBD_BUFFER_SIZE;
    if (next == kbd_tail)
        return; // tampon plein : la touche est perdue plutôt que d'écraser les anciennes
    kbd_buffer[kbd_head] = c;
    kbd_head = next;
}

int keyboard_has_char(void)
{
    return kbd_head != kbd_tail;
}

char keyboard_getchar(void)
{
    if (kbd_head == kbd_tail)
        return 0;
    char c = kbd_buffer[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUFFER_SIZE;
    return c;
}

int init_keyboard(void)
{
    // 0. Certaines machines UEFI récentes n'ont plus de contrôleur 8042 : le port 0x64
    // ne répond pas et se lit 0xFF (tous les bits à 1, dont "donnée disponible").
    // Sans cette vérification, les boucles de lecture ci-dessous tourneraient sans fin.
    if (inb(0x64) == 0xFF)
        return 0;

    // 1. Désactiver temporairement le port PS/2 pendant la configuration
    kbd_wait_write();
    outb(0x64, 0xAD);

    // 2. Vider le tampon de sortie 0x60 (borné : il contient au plus quelques octets)
    for (int i = 0; i < 32 && (inb(0x64) & 0x01); i++)
        inb(0x60);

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

    kbd_present = 1;
    return 1;
}

void keyboard_isr(void)
{
    if (!kbd_present)
        return; // pas de contrôleur : rien à lire (et 0xFF ferait boucler sans fin)

    while (inb(0x64) & 0x01)
    {
        uint8_t scancode = inb(0x60);

        // Témoin visuel en haut à droite de l'écran à chaque signal reçu du port 0x60
        irq_pulse++;
        terminal_putat((char)('0' + (irq_pulse % 10)), vga_couleur(VGA_BLANC, VGA_VERT),
                       terminal_cols() - 1, 0);

        if (scancode & 0x80)
        {
            continue;
        }

        // Le pilote ne fait que traduire : l'affichage et l'édition de ligne sont le rôle du shell
        char c = scancode_azerty[scancode];
        if (c != 0)
            kbd_push(c);
    }
}
