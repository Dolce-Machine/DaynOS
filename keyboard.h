#ifndef KEYBOARD_H
#define KEYBOARD_H

void init_keyboard(void);

// Vide le contrôleur 8042 et range les caractères traduits dans le tampon.
// Appelé par l'IRQ 1, et par la boucle principale (avec interruptions coupées).
void keyboard_isr(void);

// Côté consommateur : renvoie 0 si aucun caractère n'est disponible
int keyboard_has_char(void);
char keyboard_getchar(void);

#endif
