#include "idt.h"
#include "keyboard.h"
#include "terminal.h"
#include "timer.h"

static daynos_idt_gate_t idt_table[256];
static daynos_idt_reg_t idt_reg;
static volatile uint32_t breakpoints = 0; // nombre d'int 0x03 reçus (auto-test)

extern uint32_t isr_stub_table[48];
extern void idt_load(uint32_t);

static const char *exception_labels[32] = {
    "Division par zéro (#DE)",
    "Debug (#DB)",
    "Interruption non masquable (NMI)",
    "Point d'arrêt / Breakpoint (#BP)",
    "Débordement / Overflow (#OF)",
    "Dépassement de bornes (#BR)",
    "Opcode invalide (#UD)",
    "Coprocesseur indisponible (#NM)",
    "Double faute (#DF)",
    "Dépassement segment coprocesseur",
    "TSS invalide (#TS)",
    "Segment absent (#NP)",
    "Faute de segment de pile (#SS)",
    "Faute de protection générale (#GP)",
    "Faute de pagination (#PF)",
    "Réservé Intel (15)",
    "Erreur virgule flottante x87 (#MF)",
    "Contrôle d'alignement (#AC)",
    "Vérification machine (#MC)",
    "Exception SIMD flottante (#XM)",
    "Exception de virtualisation (#VE)",
    "Exception de protection de contrôle (#CP)",
    "Réservé Intel (22)", "Réservé Intel (23)", "Réservé Intel (24)",
    "Réservé Intel (25)", "Réservé Intel (26)", "Réservé Intel (27)",
    "Réservé Intel (28)", "Réservé Intel (29)", "Réservé Intel (30)",
    "Réservé Intel (31)"};

// Reprogrammation du contrôleur PIC 8259 (IRQ 0-15 -> Vecteurs 32-47)
static void pic_remap(void)
{
    outb(0x20, 0x11); // ICW1 : Initialisation du PIC Maître
    outb(0xA0, 0x11); // ICW1 : Initialisation du PIC Esclave
    outb(0x21, 0x20); // ICW2 : Offset PIC Maître sur le vecteur 32 (0x20)
    outb(0xA1, 0x28); // ICW2 : Offset PIC Esclave sur le vecteur 40 (0x28)
    outb(0x21, 0x04); // ICW3 : Indique au Maître que l'Esclave est sur l'IRQ 2
    outb(0xA1, 0x02); // ICW3 : Identité cascade du PIC Esclave
    outb(0x21, 0x01); // ICW4 : Mode 8086
    outb(0xA1, 0x01); // ICW4 : Mode 8086

    // Masquage des lignes IRQ sauf l'IRQ 0 (timer PIT) et l'IRQ 1 (clavier PS/2) :
    // bits 0 et 1 à 0 -> 0xFC
    outb(0x21, 0xFC);
    outb(0xA1, 0xFF);
}

static void idt_set_descriptor(uint8_t index, uint32_t base, uint16_t sel, uint8_t flags)
{
    idt_table[index].offset_low = (uint16_t)(base & 0xFFFF);
    idt_table[index].offset_high = (uint16_t)((base >> 16) & 0xFFFF);
    idt_table[index].selector = sel;
    idt_table[index].reserved = 0;
    idt_table[index].attributes = flags;
}

void init_idt(void)
{
    idt_reg.limit = (sizeof(daynos_idt_gate_t) * 256) - 1;
    idt_reg.base = (uint32_t)&idt_table;

    for (int i = 0; i < 256; i++)
    {
        idt_set_descriptor((uint8_t)i, 0, 0, 0);
    }

    // Reconfiguration du PIC 8259 avant l'enregistrement des 48 portes (ISR 0-31 + IRQ 32-47)
    pic_remap();

    for (uint8_t v = 0; v < 48; v++)
    {
        idt_set_descriptor(v, isr_stub_table[v], 0x08, 0x8E);
    }

    idt_load((uint32_t)&idt_reg);
}

void exception_handler(daynos_isr_frame_t *frame)
{
    // Traitement des interruptions matérielles PIC (Vecteurs 32 à 47)
    if (frame->vector >= 32 && frame->vector <= 47)
    {
        if (frame->vector == 32)
        {
            timer_handler(); // IRQ 0 : Timer PIT
        }
        else if (frame->vector == 33)
        {
            keyboard_isr(); // IRQ 1 : Clavier PS/2
        }
        // Envoi du signal EOI (End of Interrupt) au PIC pour autoriser les frappes suivantes
        if (frame->vector >= 40)
        {
            outb(0xA0, 0x20);
        }
        outb(0x20, 0x20);
        return;
    }

    if (frame->vector == 3)
    {
        // Auto-test : le noyau vérifie ensuite ce compteur et affiche le résultat
        breakpoints++;
        return;
    }

    // Exception CPU fatale : message rouge sur nouvelle ligne + registres utiles au diagnostic
    const char *label = (frame->vector < 32) ? exception_labels[frame->vector] : "Inconnue";

    terminal_setcolor(vga_couleur(VGA_BLANC, VGA_ROUGE));
    terminal_write("\n[ PANIC ] Le lien avec Dayn.OS s'est rompu.\n");
    terminal_printf("Exception CPU : %s\n", label);
    terminal_printf("vecteur=%u  code=0x%x  EIP=0x%x  CS=0x%x  EFLAGS=0x%x\n",
                    frame->vector, frame->error_code, frame->eip, frame->cs, frame->eflags);

    for (;;)
    {
        __asm__ volatile("cli; hlt");
    }
}

uint32_t idt_breakpoints(void)
{
    return breakpoints;
}
