#ifndef UI_H
#define UI_H

#include "utils.h"

/* Initialise ncurses, lance le tableau de bord interactif, puis ferme ncurses */
void ui_lancer(const salle *salles, int nb_salles,
               reservation **reservations, int *nb_reservations);

#endif
