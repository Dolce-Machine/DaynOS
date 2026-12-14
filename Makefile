# Outils de la chaîne de compilation
ASM  = nasm
CC   = x86_64-elf-gcc
EMU  = qemu-system-x86_64
GRUB = grub-mkrescue

# Drapeaux de compilation et d'édition de liens
ASMFLAGS = -f elf32
CFLAGS = -m32 -march=i686 -mno-sse -mno-sse2 -mno-mmx -mno-80387 -std=gnu99 -ffreestanding -O2 -Wall -Wextra
LDFLAGS  = -m32 -Wl,-m,elf_i386 -T linker.ld -ffreestanding -O2 -nostdlib

# Fichiers et dossiers cibles
OBJS   = boot.o kernel.o gdt.o idt.o keyboard.o terminal.o kstring.o shell.o timer.o font.o logo.o animation.o message.o
TARGET = DaynOS.bin
ISO    = DaynOS.iso
ISODIR = isodir

# Firmware UEFI pour QEMU (paquet ovmf) et modules GRUB nécessaires à une ISO hybride
OVMF      = /usr/share/OVMF/OVMF_CODE_4M.fd
OVMF_VARS = /usr/share/OVMF/OVMF_VARS_4M.fd
GRUB_BIOS = /usr/lib/grub/i386-pc
GRUB_EFI  = /usr/lib/grub/x86_64-efi

.PHONY: all iso run run-uefi clean

all: $(ISO)

# ISO hybride : grub-mkrescue ajoute un chargeur par plateforme dont les modules sont
# installés (BIOS : grub-pc-bin, UEFI : grub-efi-amd64-bin). Il ignore en silence
# ceux qui manquent : on vérifie donc leur présence pour ne jamais produire une ISO incomplète.
$(ISO): $(TARGET) grub.cfg
	@test -d $(GRUB_BIOS) || { echo "ERREUR : modules GRUB BIOS absents (sudo apt install grub-pc-bin)"; exit 1; }
	@test -d $(GRUB_EFI)  || { echo "ERREUR : modules GRUB UEFI absents (sudo apt install grub-efi-amd64-bin)"; exit 1; }
	mkdir -p $(ISODIR)/boot/grub
	cp $(TARGET) $(ISODIR)/boot/$(TARGET)
	cp grub.cfg $(ISODIR)/boot/grub/grub.cfg
	$(GRUB) -o $(ISO) $(ISODIR)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $(TARGET) $(OBJS)

boot.o: boot.asm
	$(ASM) $(ASMFLAGS) boot.asm -o boot.o

# Règle générique pour compiler n'importe quel fichier .c en .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(ISO)
	$(EMU) -cdrom $(ISO) -display gtk,grab-on-hover=on

# Même ISO, démarrée par un firmware UEFI (OVMF) au lieu du BIOS.
# OVMF a besoin d'une copie modifiable de ses variables (ordre de démarrage, etc.)
run-uefi: $(ISO)
	@test -f ovmf_vars.fd || cp $(OVMF_VARS) ovmf_vars.fd
	$(EMU) -drive if=pflash,format=raw,readonly=on,file=$(OVMF) \
	       -drive if=pflash,format=raw,file=ovmf_vars.fd \
	       -cdrom $(ISO) -display gtk,grab-on-hover=on

clean:
	rm -rf $(OBJS) $(TARGET) $(ISO) $(ISODIR) ovmf_vars.fd