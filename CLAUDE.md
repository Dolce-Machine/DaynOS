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
make run      # build, then boot the ISO in qemu-system-x86_64 (GTK window)
make clean    # remove *.o, DaynOS.bin, DaynOS.iso, isodir/
```

Toolchain required on PATH: `nasm`, `x86_64-elf-gcc` (used with `-m32` for both compiling and linking), `grub-mkrescue` (needs `xorriso`), `qemu-system-x86_64`. There are no tests or linter; verification is done by booting in QEMU and reading the VGA output.

When adding a new `.c` file, append its `.o` to `OBJS` in the Makefile — there is no automatic source discovery and no header dependency tracking (run `make clean` after changing a header).

## Architecture

Boot flow: GRUB (`grub.cfg`, timeout 0) → Multiboot header in `boot.asm` → `_start` sets up a 16 KB stack and calls `kernel_main` (`kernel.c`) → `terminal_init` → logo → `init_gdt` → `init_idt` → `int $0x03` self-test → `init_keyboard` → `keyboard_prompt` → `sti` → main loop.

`linker.ld` loads the kernel at 1 MiB with 4K-aligned sections; `.multiboot` must stay first in `.text`.

**`boot.asm` is more than a bootstrap** — it holds all assembly the C code depends on:
- `gdt_flush` (loads GDT, reloads segments with `0x10` data / far-jumps to `0x08` code)
- `idt_load`
- 48 ISR stubs (vectors 0–31 CPU exceptions, 32–47 remapped PIC IRQs) generated via `ISR_NOERR`/`ISR_ERR` macros, plus `isr_stub_table` exported to C
- `isr_common_router`, which pushes `pusha` + `ds` and calls the single C entry point `exception_handler(frame)`. The push order must match `daynos_isr_frame_t` in `idt.h`.

**Interrupt dispatch** is centralized in `exception_handler` (`idt.c`): vectors 32–47 are hardware IRQs (dispatch + EOI to PIC, slave EOI for ≥40); vector 3 is the breakpoint self-test (prints and returns); anything else is a CPU exception → red panic message and `cli; hlt` forever. To add an IRQ handler: add a branch there and unmask the line in `pic_remap()` (currently only IRQ1 is unmasked: master mask `0xFD`, slave `0xFF`). Only 48 IDT gates are populated; adding vectors beyond 47 requires more stubs and growing `isr_stub_table`.

**GDT** (`gdt.c`): flat model, 5 entries — null, kernel code `0x08`, kernel data `0x10`, user code `0x18`, user data `0x20`. Selectors `0x08`/`0x10` are hardcoded in `boot.asm` and `idt.c`.

**Keyboard** (`keyboard.c`): PS/2 via 8042 controller (ports `0x60`/`0x64`), scancode Set 1 with an **AZERTY** table. `keyboard_isr()` drains the output buffer and is called both from IRQ1 and from the `hlt` loop in `kernel_main` (polling fallback) — it must remain safe to call outside interrupt context. It tracks `input_len` so backspace never erases the prompt (input capped at `INPUT_MAX` = 128); only printable chars are echoed. The top-right cell (col 79, row 0, via `terminal_putat`) is a debug pulse counter incremented on every byte read.

**Display** (`terminal.c`): the only module allowed to touch `0xB8000` (80×25 VGA text mode). It is a classic console: a cursor (`term_row`/`term_col`, mirrored to the hardware cursor via CRTC ports `0x3D4`/`0x3D5`), automatic line wrap, and scrolling when the bottom is reached (the logo scrolls off). API: `terminal_init/clear/setcolor/putchar/write`, `terminal_printf` (supports `%s %c %d %u %x %%` only, no width/padding), and `terminal_putat` for absolute writes that don't move the cursor. Colors are built with `vga_couleur(texte, fond)` and the `enum vga_color` palette from `terminal.h`. Other modules must go through this API — this keeps a future VESA framebuffer switch confined to one file. The panic handler in `idt.c` prints label + vector/error code/EIP/CS/EFLAGS through it.

**Freestanding constraints**: no libc (only compiler-provided headers like `<stdint.h>`), `-nostdlib`. SSE/MMX/x87 are disabled in `CFLAGS` because the FPU is never initialized — don't use floating point. `inb`/`outb` helpers live in `io.h` (re-included by `idt.h`).

## Roadmap (from README)

Done: Makefile, GRUB ISO, GDT, IDT/PIC, PS/2 keyboard (README checkbox not yet ticked). Next: VESA framebuffer graphics mode. Note the README's "Structure du dépôt" section is outdated (lists only boot.asm/kernel.c/linker.ld).
