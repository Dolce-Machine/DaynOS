# Dayn.OS

![Architecture](https://img.shields.io/badge/Architecture-x86__32_(i386)-00b4d8?style=flat-square&labelColor=0d1b2a)
![Standard](https://img.shields.io/badge/Boot-Multiboot_1-00b4d8?style=flat-square&labelColor=0d1b2a)
![Langages](https://img.shields.io/badge/Langages-NASM_%7C_C99-00b4d8?style=flat-square&labelColor=0d1b2a)
![Environnement](https://img.shields.io/badge/Build-WSL2_Ubuntu-00b4d8?style=flat-square&labelColor=0d1b2a)

```text
  ___                   ___  ___ 
 |   \ __ _ _  _ _ _   / _ \/ __|
 | |) / _` | || | ' \ | (_) \__ \
 |___/\__,_|\_, |_||_| \___/|___/
            |__/                 
```

Système d'exploitation minimaliste autonome (*freestanding*) développé en C et Assembleur x86.

---

## Architecture et Flux d'Amorçage

```text
[ BIOS ou UEFI ]
       │
       ▼
[ GRUB ]              ──► Lit l'en-tête Multiboot (0x1BADB002), passe en mode graphique 1024x768x32
       │
       ▼
[ boot.asm ]          ──► Pile de 16 Ko, transmet magic (EAX) + infos GRUB (EBX) au C
       │
       ▼
[ kernel.c ]          ──► Phase 1 (silencieuse) : console, GDT, IDT + PIC, timer, clavier
       │
       ▼
[ kernel.c ]          ──► Phase 2 : récit du démarrage tapé à la machine
       │
       ▼
[ shell.c ]           ──► Invite de commande interactive
```

Le noyau est découpé en couches : les **pilotes** (`keyboard.c`, `timer.c`) parlent au matériel,
le **shell** interprète la saisie, et le **terminal** (`terminal.c`) est le seul module à toucher
la mémoire vidéo. Il dessine en pixels dans le framebuffer fourni par GRUB, avec un repli
automatique sur le mode texte VGA 80x25 si aucun mode graphique n'est disponible.

### Structure du dépôt

```text
DaynOS/
├── boot.asm        # En-tête Multiboot, point d'entrée, GDT/IDT flush, stubs d'interruptions
├── linker.ld       # Script d'édition de liens (alignement 4K, chargement à 1 Mo)
├── grub.cfg        # Configuration GRUB (démarrage immédiat, pilotes vidéo)
├── Makefile        # Build du noyau et de l'ISO, lancement QEMU
├── kernel.c        # Point d'entrée C : initialisation et récit du démarrage
├── gdt.c/.h        # Global Descriptor Table (modèle mémoire plat)
├── idt.c/.h        # IDT, PIC 8259 et routage des interruptions / exceptions
├── io.h            # Accès aux ports d'E/S (inb / outb)
├── timer.c/.h      # Timer PIT 8254 (100 Hz) et attente (timer_sleep)
├── keyboard.c/.h   # Pilote clavier PS/2 AZERTY + tampon circulaire
├── shell.c/.h      # Shell interactif et ses commandes
├── kstring.c/.h    # Fonctions de chaînes du noyau (pas de libc)
├── terminal.c/.h   # Console : framebuffer graphique ou mode texte VGA
├── font.c/.h       # Police bitmap 8x16 Latin-1 (générée)
├── logo.c/.h       # Logo de Dayn.OS en pixels RGB (généré depuis assets/)
├── animation.c/.h  # Effets animés (machine à écrire, fondu du logo...)
├── message.c/.h    # ???
├── assets/         # Image source du logo
├── multiboot.h     # Structure d'informations transmise par GRUB
└── tools/
    ├── psf2c.py    # Conversion d'une police console PSF en tableau C
    └── img2c.py    # Conversion d'une image en tableau C (Pillow)
```

### Commandes du shell

| Commande | Effet |
| :--- | :--- |
| `help` | Liste les commandes |
| `clear` | Efface l'écran |
| `echo <texte>` | Répète le texte |
| `about` | Présente Dayn.OS |
| `logo` | Fait réapparaître le logo en fondu |
| `uptime` | Temps écoulé depuis le démarrage |
| `reboot` | Redémarre la machine |

---

## Environnement et Chaîne de Compilation

Le projet compile via une chaîne d'outils croisée (*cross-compiler*) isolée du système hôte sous WSL 2 (Ubuntu).

| Composant | Outil / Cible | Rôle |
| :--- | :--- | :--- |
| **Assembleur** | `NASM` (Format `elf32`) | Compilation du point d'entrée matériel |
| **Compilateur** | `x86_64-elf-gcc` (Flags `-m32 -ffreestanding`) | Compilation du noyau sans bibliothèque standard |
| **Éditeur de liens** | `GNU ld` (`elf_i386`) | Assemblage des segments mémoire selon `linker.ld` |
| **Image amorçable** | `grub-mkrescue` (+ `xorriso`, `mtools`) | ISO hybride BIOS + UEFI avec GRUB (`grub-pc-bin`, `grub-efi-amd64-bin`) |
| **Firmware UEFI** | `OVMF` (paquet `ovmf`) | Test du démarrage UEFI dans QEMU |
| **Émulateur** | `QEMU` (`qemu-system-x86_64`) | Exécution et test de l'ISO |

---

## Compilation et Exécution

Le cycle de build est automatisé via GNU Make :

```bash
# Compiler le noyau et l'image ISO amorçable
make

# Compiler puis démarrer l'ISO dans QEMU (BIOS)
make run

# Même chose avec un firmware UEFI (OVMF)
make run-uefi

# Nettoyer les artefacts de compilation (*.o, *.bin, *.iso)
make clean
```
---

## Feuille de Route (Roadmap)

### Phase 1 : Environnement et Amorçage (Terminé)
- [x] Configuration du sous-système Linux (WSL 2) et de l'émulateur QEMU
- [x] Compilation des sources GNU Binutils (2.41) et du Cross-Compiler GCC (13.2.0)
- [x] Écriture de l'en-tête Multiboot et allocation de la pile en assembleur
- [x] Script de linkage mémoire en architecture 32 bits (`elf32-i386`)
- [x] Affichage d'un logo ASCII dans le buffer vidéo matériel (`0xB8000`)


### Phase 2 : Automatisation et Architecture Noyau (Terminé)
- [x] Création d'un `Makefile` pour automatiser le cycle de build et de nettoyage
- [x] Création d'une image disque amorçable (`.iso`) avec GRUB (`grub-mkrescue`)
- [x] Implémentation de la GDT (*Global Descriptor Table*) pour segmenter la mémoire
- [x] Mise en place de l'IDT (*Interrupt Descriptor Table*) pour gérer les interruptions matérielles
- [x] Développement d'un pilote clavier PS/2 (lecture des ports I/O `0x60` et `0x64`)
- [x] Timer PIT 8254 (IRQ 0) et shell interactif
- [x] Passage du mode texte VGA au mode graphique VESA (*Framebuffer*) pour le rendu par pixels

### Phase 3 : Personnalisation (Terminé)
- [x] Police bitmap avec accents et décodage UTF-8
- [x] Démarrage narratif avec effet machine à écrire
- [x] Logo graphique de Dayn.OS (fondu au démarrage)
- [x] Message caché

### Phase 4 : Vraie machine (En cours)
- [x] ISO hybride BIOS + UEFI (Secure Boot à désactiver)
- [x] Démarrage sans contrôleur clavier PS/2 (machines UEFI récentes)
- [ ] Test sur clé USB sur une vraie machine
