#ifndef IDT_H
#define IDT_H

#include <stdint.h>
#include "io.h"

// Descripteur d'une porte d'interruption (64 bits / 8 octets)
typedef struct
{
    uint16_t offset_low;
    uint16_t selector;
    uint8_t reserved;
    uint8_t attributes;
    uint16_t offset_high;
} __attribute__((packed)) daynos_idt_gate_t;

// Pointeur transmis à l'instruction matérielle lidt (48 bits / 6 octets)
typedef struct
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) daynos_idt_reg_t;

// État complet du processeur empilé par isr_common_router
typedef struct
{
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t vector;
    uint32_t error_code;
    uint32_t eip, cs, eflags;
} __attribute__((packed)) daynos_isr_frame_t;

void init_idt(void);
void exception_handler(daynos_isr_frame_t *frame);

// Nombre d'interruptions int 0x03 interceptées (sert à l'auto-test du démarrage)
uint32_t idt_breakpoints(void);

#endif