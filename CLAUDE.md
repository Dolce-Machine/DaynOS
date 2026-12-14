# CLAUDE.md
Réponds toujours en français.

## Mode de travail

- **Claude code, l'utilisateur valide.** L'objectif n'est plus d'apprendre le C ligne à ligne, mais de comprendre globalement l'architecture et le fonctionnement de Dayn.OS.
- **Après chaque mise à jour**, fournir un **cours résumé explicatif** : ce qui a changé, pourquoi, et comment ça s'insère dans l'architecture (flux de boot, interruptions, matériel concerné). Viser la vue d'ensemble, pas le détail syntaxique.
- **Poser des questions** pour aiguiller le besoin et le challenger : clarifier l'objectif avant d'implémenter, proposer des alternatives, signaler les compromis (simplicité vs robustesse, compatibilité matérielle, etc.).
- Attendre la validation de l'utilisateur avant de commiter.

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Dayn.OS is a minimal freestanding 32-bit x86 (i386) hobby kernel in NASM + C99, booted by GRUB via Multiboot 1. Development happens under WSL2 Ubuntu with a custom-built cross-compiler (GCC 13.2.0 / Binutils 2.41). Code comments, on-screen strings, README and commit messages are written in **French**; keep that convention (commits use the `feat(kernel): ...` / `build: ...` style).

## Commands

```bash
make          # build DaynOS.bin and the bootable DaynOS.iso (grub-mkrescue)
make run      # build, then boot the ISO in qemu-system-x86_64 (GTK window, BIOS)
make run-uefi # same ISO booted through OVMF (UEFI firmware, package ovmf)
make clean    # remove *.o, DaynOS.bin, DaynOS.iso, isodir/
```

Toolchain required on PATH: `nasm`, `x86_64-elf-gcc` (used with `-m32` for both compiling and linking), `grub-mkrescue` (needs `xorriso` and `mtools`), GRUB modules for both platforms (`grub-pc-bin` for BIOS, `grub-efi-amd64-bin` for UEFI — the Makefile refuses to build if either is missing, because grub-mkrescue would silently drop that platform), `qemu-system-x86_64`, `ovmf` for `run-uefi`. The ISO is hybrid BIOS + UEFI; check with `xorriso -indev DaynOS.iso -report_el_torito plain`. On real UEFI hardware Secure Boot must be disabled (GRUB is unsigned). There are no tests or linter; verification is done by booting in QEMU and reading the screen. Headless check: run QEMU with `-display none -monitor unix:<sock>,server,nowait`, send `sendkey` (QEMU keys are QWERTY, the OS is AZERTY: `a`→`q`) and `screendump` a PPM.

When adding a new `.c` file, append its `.o` to `OBJS` in the Makefile — there is no automatic source discovery and no header dependency tracking (run `make clean` after changing a header).

## Architecture

Boot flow: GRUB (`grub.cfg`, timeout 0, `insmod all_video`) → Multiboot header in `boot.asm` (requests a 1024×768×32 linear framebuffer) → `_start` sets up a 16 KB stack and calls `kernel_main(magic, mbi)` (EAX/EBX pushed) → `terminal_init(mbi)` → **phase 1, silent**: `init_gdt` → `init_idt` → `init_timer` → `int $0x03` self-test → `sti` → `init_keyboard` (wrapped in `cli`/`sti` so IRQ1 can't steal 8042 replies) → **phase 2, narrated**: logo + enigmatic boot messages with a typewriter effect (`ecrire_lentement`/`etape` in `kernel.c`, driven by `timer_sleep`, ~6 s) → `shell_init` → main loop (drains the keyboard buffer into `shell_input`, sleeps with atomic `sti; hlt`). Boot messages are typed in French with accents, each line = `[ ok ]` + mysterious phrase (white) + `// technical detail` (dark gray).

`linker.ld` loads the kernel at 1 MiB with 4K-aligned sections; `.multiboot` must stay first in `.text`.

**`boot.asm` is more than a bootstrap** — it holds all assembly the C code depends on:
- `gdt_flush` (loads GDT, reloads segments with `0x10` data / far-jumps to `0x08` code)
- `idt_load`
- 48 ISR stubs (vectors 0–31 CPU exceptions, 32–47 remapped PIC IRQs) generated via `ISR_NOERR`/`ISR_ERR` macros, plus `isr_stub_table` exported to C
- `isr_common_router`, which pushes `pusha` + `ds` and calls the single C entry point `exception_handler(frame)`. The push order must match `daynos_isr_frame_t` in `idt.h`.

**Interrupt dispatch** is centralized in `exception_handler` (`idt.c`): vectors 32–47 are hardware IRQs (dispatch + EOI to PIC, slave EOI for ≥40; vector 32 → `timer_handler`, 33 → `keyboard_isr`); vector 3 is the breakpoint self-test (increments a counter read via `idt_breakpoints()`, prints nothing); anything else is a CPU exception → red panic message and `cli; hlt` forever. To add an IRQ handler: add a branch there and unmask the line in `pic_remap()` (currently IRQ0 and IRQ1 are unmasked: master mask `0xFC`, slave `0xFF`). Only 48 IDT gates are populated; adding vectors beyond 47 requires more stubs and growing `isr_stub_table`.

**Timer** (`timer.c`): PIT 8254 channel 0 at `TIMER_HZ` = 100 (1 tick = 10 ms). `timer_ticks()`, and `timer_sleep(ms)` which `hlt`s until enough ticks passed — requires interrupts enabled.

**GDT** (`gdt.c`): flat model, 5 entries — null, kernel code `0x08`, kernel data `0x10`, user code `0x18`, user data `0x20`. Selectors `0x08`/`0x10` are hardcoded in `boot.asm` and `idt.c`.

**Keyboard** (`keyboard.c`): PS/2 via 8042 controller (ports `0x60`/`0x64`), scancode Set 1 with an **AZERTY** table. The driver only translates: `keyboard_isr()` drains the 8042 and pushes chars into a 64-byte ring buffer (single producer/single consumer, no lock); it is called from IRQ1 and from the main loop (with `cli`) as a polling fallback. Consumers use `keyboard_has_char()`/`keyboard_getchar()`. The top-right cell (via `terminal_putat`, col `terminal_cols()-1`) is a debug pulse counter.

**Shell** (`shell.c`): line editing (backspace never erases the prompt) and a command table (`help clear echo about logo uptime reboot`, plus a secret command: entries with `description == 0` are hidden from `help`; `about` types a hint to it). The secret message text lives in `message.c` (one string per line, `""` = pause, 0-terminated, Latin-1 only); its staging is `animation_message_cache()`. Don't reveal the secret word in README or other docs; always runs outside interrupt context. `kstring.c` provides `k_strlen`/`k_strcmp`.

**Display** (`terminal.c`): the only module allowed to touch video memory. The console is a grid of cells (char + VGA attribute, `cells[]`, max 160×64) rendered by `draw_cell()` through one of two backends: **graphic** (GRUB's RGB framebuffer from `multiboot_info_t`, 16/24/32 bpp, glyphs from the 8×16 Latin-1 font `font.c`, 16 VGA colors converted to RGB, software underline cursor; 128×48 at 1024×768) or **text fallback** (`0xB8000` 80×25 with hardware cursor, Latin-1 accents mapped to CP437) when no usable framebuffer. Scrolling shifts `cells[]` and redraws only changed cells. `putchar` decodes UTF-8 (source strings are UTF-8; code points ≤ 0xFF are displayed, others become `?` — so no `œ`, `’`, `…`). API: `terminal_init(mbi)/clear/setcolor/putchar/write`, `terminal_printf` (supports `%s %c %d %u %x %%` only, no width/padding), `terminal_putat` (absolute, doesn't move the cursor), `terminal_cols/rows/graphique`. Colors are built with `vga_couleur(texte, fond)` and `enum vga_color`. The panic handler in `idt.c` prints label + vector/error code/EIP/CS/EFLAGS through it.

**Multiboot** (`multiboot.h`): GRUB writes the framebuffer color fields at offset 112, not 110 as the spec text says (its C struct puts them in a 4-byte-aligned union) — the `_alignement` padding and a `_Static_assert` guard this. The framebuffer is accessed physically (no paging); addresses above 4 GiB are rejected.

**Logo** (`logo.c`, ~1.2 MB of source, ~520 KB in the binary): generated by `python3 tools/img2c.py assets/daynos.jpg 600 > logo.c` (needs `python3-pil`; crops the black border, resizes, zeroes near-black JPEG noise). Displayed with `terminal_image()`, which reserves a block of cells marked `CELLULE_IMAGE` (skipped by `draw_cell`, painted by `draw_image`); the image scrolls with the text, one image at a time, `terminal_image_luminosite()` drives the fade-in, implemented in `animation_logo()` (`animation.c`, which also holds the typewriter `animation_taper()`, used at boot and by the `logo` command; timed effects live there, they need interrupts enabled). Returns 0 in text mode → ASCII logo fallback.

**Font** (`font.c`): generated by `python3 tools/psf2c.py /usr/share/consolefonts/Lat15-VGA16.psf.gz > font.c`; keep its MIT-style license notice.

**UEFI specifics**: the kernel itself is unchanged (GRUB enters it in 32-bit protected mode either way), but there is no VGA text mode under UEFI, so the framebuffer (GOP) is mandatory; GRUB may keep the native resolution, hence the console grid limit of 480×135 cells (4K). Some UEFI-only machines have no 8042: `init_keyboard()` returns 0 when port `0x64` reads `0xFF`, and `keyboard_isr()` then never touches the ports (reading `0xFF` would loop forever). Test that path with `qemu-system-x86_64 -machine pc,i8042=off`.

**Freestanding constraints**: no libc (only compiler-provided headers like `<stdint.h>`), `-nostdlib`. SSE/MMX/x87 are disabled in `CFLAGS` because the FPU is never initialized — don't use floating point. `inb`/`outb` helpers live in `io.h` (re-included by `idt.h`).

## Roadmap (from README)

Done: Makefile, GRUB ISO, GDT, IDT/PIC, PS/2 keyboard, PIT timer, shell, VESA framebuffer console (README checkboxes not yet updated). Note the README's "Structure du dépôt" section is outdated (lists only boot.asm/kernel.c/linker.ld).
