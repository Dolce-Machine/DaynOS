#ifndef MULTIBOOT_H
#define MULTIBOOT_H

#include <stdint.h>

// Valeur que GRUB place dans EAX avant de sauter vers _start
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

// Bits de multiboot_info_t.flags indiquant quels champs sont valides
#define MULTIBOOT_INFO_FRAMEBUFFER (1u << 12)

// Types de framebuffer
#define MULTIBOOT_FB_TYPE_INDEXED 0
#define MULTIBOOT_FB_TYPE_RGB 1
#define MULTIBOOT_FB_TYPE_EGA_TEXT 2

// Structure d'informations transmise par GRUB (adresse dans EBX), spécification Multiboot 1.
// Seuls les champs utiles au noyau sont nommés ; l'ordre et la taille doivent rester exacts.
typedef struct __attribute__((packed))
{
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_length;
    uint32_t mmap_addr;
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;
    uint32_t vbe_control_info;
    uint32_t vbe_mode_info;
    uint16_t vbe_mode;
    uint16_t vbe_interface_seg;
    uint16_t vbe_interface_off;
    uint16_t vbe_interface_len;

    // Framebuffer (valide si flags & MULTIBOOT_INFO_FRAMEBUFFER)
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch; // octets par ligne de pixels (peut dépasser largeur * bpp / 8)
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint8_t framebuffer_bpp;
    uint8_t framebuffer_type;

    // Le texte de la spécification place color_info à l'octet 110, mais GRUB (qui fait foi)
    // l'écrit à 112 : dans son en-tête C, ces champs sont dans une union alignée sur 4 octets.
    uint16_t _alignement;

    // Disposition des composantes couleur (valide si type == MULTIBOOT_FB_TYPE_RGB)
    uint8_t red_field_position;
    uint8_t red_mask_size;
    uint8_t green_field_position;
    uint8_t green_mask_size;
    uint8_t blue_field_position;
    uint8_t blue_mask_size;
} multiboot_info_t;

_Static_assert(__builtin_offsetof(multiboot_info_t, red_field_position) == 112,
               "disposition de multiboot_info_t incompatible avec GRUB");

#endif
