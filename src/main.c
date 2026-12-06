#include "../include/ui.h"
#include "../include/utils.h"
#include <locale.h>
#include <stdlib.h>

int main(void) {
  setlocale(LC_ALL, "");

  /* Chargement des donnees */
  salle *salles = NULL;
  int nb_salles = charger_salles("data/salles.json", &salles);
  if (nb_salles < 0) {
    nb_salles = charger_salles("data/salles_mathematiciens.json", &salles);
  }
  if (nb_salles < 0)
    nb_salles = 0;

  reservation *reservations = NULL;
  int nb_reservations =
      charger_reservations("data/reservations.json", &reservations);
  if (nb_reservations < 0)
    nb_reservations = 0;

  /* Lancement de l'interface utilisateur (ncurses) */
  ui_lancer(salles, nb_salles, &reservations, &nb_reservations);

  /* Liberation des ressources */
  free(salles);
  free(reservations);

  return 0;
}
