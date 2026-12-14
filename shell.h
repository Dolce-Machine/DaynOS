#ifndef SHELL_H
#define SHELL_H

// Affiche le premier prompt
void shell_init(void);

// Reçoit un caractère du clavier : édition de ligne, puis exécution sur Entrée.
// Toujours appelé depuis la boucle principale, jamais depuis une interruption.
void shell_input(char c);

#endif
