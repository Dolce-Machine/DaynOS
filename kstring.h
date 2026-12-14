#ifndef KSTRING_H
#define KSTRING_H

#include <stddef.h>

// Mini-bibliothèque de chaînes du noyau (pas de libc en mode freestanding)
size_t k_strlen(const char *s);
int k_strcmp(const char *a, const char *b);

#endif
