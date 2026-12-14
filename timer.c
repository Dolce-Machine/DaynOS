#include "timer.h"
#include "io.h"

// Le quartz du PIT oscille à 1 193 182 Hz ; on divise pour obtenir TIMER_HZ
#define PIT_FREQUENCE_BASE 1193182
#define PIT_CANAL0 0x40
#define PIT_COMMANDE 0x43

// volatile : modifié par l'IRQ 0, lu par le code normal
static volatile uint32_t ticks = 0;

void init_timer(void)
{
    uint16_t diviseur = (uint16_t)(PIT_FREQUENCE_BASE / TIMER_HZ); // 11931 -> ~100,007 Hz

    // 0x36 = canal 0, accès octet bas puis octet haut, mode 3 (onde carrée), binaire
    outb(PIT_COMMANDE, 0x36);
    outb(PIT_CANAL0, (uint8_t)(diviseur & 0xFF));
    outb(PIT_CANAL0, (uint8_t)(diviseur >> 8));
}

void timer_handler(void)
{
    ticks++;
}

uint32_t timer_ticks(void)
{
    return ticks; // lecture 32 bits alignée : atomique sur x86
}

void timer_sleep(uint32_t ms)
{
    uint32_t attente = (ms * TIMER_HZ + 999) / 1000; // arrondi au tick supérieur
    uint32_t debut = ticks;

    // Soustraction non signée : reste juste même quand le compteur déborde
    while (ticks - debut < attente)
        __asm__ volatile("hlt"); // réveillé par la prochaine IRQ (timer ou clavier)
}
