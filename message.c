#include "message.h"

/*
 * Le message caché de Dayn.OS.
 *
 * - Une chaîne = une ligne, tapée lettre par lettre (les accents Latin-1 sont permis :
 *   é è à ç ù ê... mais pas œ, ni les apostrophes ou guillemets typographiques ’ « »).
 * - Une chaîne vide "" = une ligne blanche et un silence plus long.
 * - Environ 120 caractères par ligne au maximum (la console fait 128 colonnes).
 * - La liste se termine obligatoirement par 0.
 */
const char *const message_cache[] = {
    "Dayn (Toi) est un ingénieur JavaScript de 28 ans qui a appris à coder bien avant de savoir faire ses",
    "lacets comme Franklin. Il a commencé ado en bidouillant des sites et des scripts sur le vieux PC",
    "familial. Aujourd'hui, il passe ses journées entre React, Node.js et des bugs qu'il jure ne pas",
    "avoir créés (comme cet OS). Il est persuadé que tout problème se règle avec un café, un bon",
    "console.log et un peu de mauvaise foi.",
    "",
    "Calme en apparence, c'est un petit nerveux parfois cachant un vrai perfectionniste. Il peut passer",
    "trois heures à renommer une variable pour qu'elle soit \"Daynable\". Ses amis le connaissent comme",
    "celui qu'on appelle quand l'imprimante ne marche plus, même s'il répète qu'il est développeur, pas",
    "technicien.",
    "",
    "En dehors du code, Dayn aime le football, c'est un vrai footix anciennement classé pro D1 Paris. Son",
    "rêve : lancer un jour son propre OS... comme moi, son créateur.",
    "",
    0,
};
