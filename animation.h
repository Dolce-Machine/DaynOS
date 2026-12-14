#ifndef ANIMATION_H
#define ANIMATION_H

// Effets visuels qui prennent du temps (ils s'appuient sur timer_sleep) :
// à appeler hors interruption, avec les interruptions actives.

#include <stdint.h>

// Écrit une chaîne lettre par lettre, avec delai ms entre deux lettres
void animation_taper(const char *s, uint32_t delai);

// Mise en scène du message caché : écran noir, signal intercepté, message tapé à
// la machine, puis le logo en fondu
void animation_message_cache(void);

// Affiche le logo de Dayn.OS sous le curseur : l'image sort du noir en fondu
// (mode graphique), ou le logo ASCII ligne par ligne (mode texte)
void animation_logo(void);

#endif
