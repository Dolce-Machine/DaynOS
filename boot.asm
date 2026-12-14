MBALIGN  equ  1 << 0            ; modules alignés sur 4 Ko
MEMINFO  equ  1 << 1            ; fournir la carte mémoire
VIDMODE  equ  1 << 2            ; demander un mode vidéo à GRUB (champs ci-dessous)
FLAGS    equ  MBALIGN | MEMINFO | VIDMODE
MAGIC    equ  0x1BADB002
CHECKSUM equ -(MAGIC + FLAGS)

section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM
    ; Champs d'adresses : ignorés (bit 16 non positionné, l'ELF suffit) mais obligatoires
    ; pour que les champs vidéo soient au bon décalage
    dd 0, 0, 0, 0, 0
    ; Mode vidéo souhaité : GRUB choisit le plus proche disponible
    dd 0                        ; 0 = framebuffer linéaire (1 = mode texte EGA)
    dd 1024                     ; largeur
    dd 768                      ; hauteur
    dd 32                       ; bits par pixel

section .bss
align 16
stack_bottom:
resb 16384 ; 16 KB
stack_top:

section .text
global _start
global gdt_flush
global idt_load
global isr_stub_table

extern kernel_main
extern exception_handler

_start:
    cli
    mov esp, stack_top
    ; kernel_main(magic, mbi) : convention cdecl, arguments empilés de droite à gauche
    push ebx                    ; adresse de la structure multiboot_info
    push eax                    ; magic 0x2BADB002 si chargé par un bootloader Multiboot
    call kernel_main
.hang:
    hlt
    jmp .hang

gdt_flush:
    mov eax, [esp + 4]
    lgdt [eax]
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    jmp 0x08:.flush
.flush:
    ret

idt_load:
    mov eax, [esp + 4]
    lidt [eax]
    ret

%macro ISR_NOERR 1
isr_stub_%1:
    cli
    push dword 0
    push dword %1
    jmp isr_common_router
%endmacro

%macro ISR_ERR 1
isr_stub_%1:
    cli
    push dword %1
    jmp isr_common_router
%endmacro

ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR   21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_NOERR 29
ISR_NOERR 30
ISR_NOERR 31

; Interruptions matérielles PIC (IRQ 0 à 15 -> Vecteurs 32 à 47)
ISR_NOERR 32
ISR_NOERR 33
ISR_NOERR 34
ISR_NOERR 35
ISR_NOERR 36
ISR_NOERR 37
ISR_NOERR 38
ISR_NOERR 39
ISR_NOERR 40
ISR_NOERR 41
ISR_NOERR 42
ISR_NOERR 43
ISR_NOERR 44
ISR_NOERR 45
ISR_NOERR 46
ISR_NOERR 47

isr_common_router:
    pusha
    mov ax, ds
    movzx eax, ax
    push eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call exception_handler
    add esp, 4

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8
    iret

section .rodata
align 4
isr_stub_table:
%assign i 0
%rep 48
    dd isr_stub_%+i
%assign i i+1
%endrep