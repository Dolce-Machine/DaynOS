#ifndef KEYBOARD_H
#define KEYBOARD_H

// Configure le contrôleur PS/2 8042. Renvoie 0 s'il est absent (machines UEFI récentes)
int init_keyboard(void);

// Vide le contrôleur 8042 et range les caractères traduits dans le tampon.
// Appelé par l'IRQ 1, et par la boucle principale (avec interruptions coupées).
void keyboard_isr(void);

// Côté consommateur : renvoie 0 si aucun caractère n'est disponible
int keyboard_has_char(void);
char keyboard_getchar(void);

#endif
