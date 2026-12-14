#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

#define TIMER_HZ 100 // fréquence des ticks : 1 tick = 10 ms

// Programme le PIT 8253/8254 (canal 0) pour lever l'IRQ 0 à TIMER_HZ
void init_timer(void);

// Appelé par exception_handler sur le vecteur 32 (IRQ 0)
void timer_handler(void);

// Nombre de ticks depuis init_timer (déborde après ~497 jours à 100 Hz)
uint32_t timer_ticks(void);

// Attend au moins ms millisecondes (précision : 1 tick = 10 ms) en laissant dormir le CPU.
// Les interruptions doivent être actives (sti), sinon le tick n'arrive jamais.
void timer_sleep(uint32_t ms);

#endif
