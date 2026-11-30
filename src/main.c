#include <stdio.h>
#include <stdlib.h>
#include <ncurses.h>
#include <string.h>

#include "../include/utils.h"

int main() {
/*  ====  Testing the function creer_reservation ============
 *  
  reservation R1;
  R1.id_reservation = 1;
  printf("Donnez le nom du client >>>  ");
  scanf("%99s", R1.nom_client);
  strcpy(R1.nom_salle_reservation, "AVICENNE");
  R1.date_debut.jour = 15;
  R1.date_debut.mois = 3;
  R1.date_debut.annee = 2017;
  R1.date_debut.heures = 20;
  R1.date_debut.minutes = 56;
  R1.date_debut.secondes = 23;
  R1.date_fin.jour = 16;
  R1.date_fin.mois = 3;
  R1.date_fin.annee = 2017;
  R1.date_fin.heures = 20;
  R1.date_fin.minutes = 56;
  R1.date_fin.secondes = 23;
  R1.nb_personnes = 25;
  R1.tarif = 1520;
  R1.statut_reservation = EN_COURS;
  creer_reservation(R1.id_reservation, R1.nom_client, R1.nom_salle_reservation, R1.date_debut, R1.date_fin, R1.nb_personnes, R1.tarif, R1.statut_reservation);
*/

  /*
  int nb_salles = 50;
  salle* salles;
  charger_salles("data/salles.json", &salles);
  
  for (int i = 0; i<50; i++){
    printf("%s\n", salles[i].nom);
  }
  
  printf("%d", salles[1].statut);
*/ 
  /*
  verifier_disponible(salles);
  bool test;
  test = verifier_capacite("Salle Leibniz", 50, salles);
  printf("%b", test);
  
  reservation* reservations;
  int nb_reservations;
  nb_reservations = charger_reservations("data/reservations.json", &reservations);
  printf("%s\n", reservations[1].nom_salle_reservation);
  printf("%d\n", reservations[1].date_fin.mois);

  printf("%d", nb_reservations);
  calculer_tarif(&reservations[0],salles,nb_salles);
  printf("%f", reservations[0].tarif);
  generer_facture(3, reservations, nb_reservations, salles, nb_salles); 
  free(salles);
  free(reservations);
  
  */ 

/*
salle *salles = NULL;
int nb_salles = charger_salles("data/salles.json", &salles);

reservation *reservations = NULL;
int nb_reservations = charger_reservations("data/reservations.json", &reservations);


afficher_ca_par_salle(salles, nb_salles, reservations, nb_reservations);


float ca_pythagore = calculer_ca_salle("Salle Pythagore", reservations, nb_reservations);
printf("\nCA de la Salle Pythagore : %.2f DT\n", ca_pythagore);

free(salles);
free(reservations);
*/

reservation *reservations = NULL;
int nb_reservations = charger_reservations("data/reservations.json", &reservations);

// Afficher le bilan complet pour l'année 2026
afficher_reservations_par_mois(reservations, nb_reservations, 2026);

// Ou récupérer le nombre pour un seul mois (ex : Décembre 2026)
int nb_decembre = compter_reservations_par_mois(reservations, nb_reservations, DECEMBRE, 2026);
printf("\nEn decembre 2026, il y a %d reservation(s).\n", nb_decembre);

free(reservations);









}
