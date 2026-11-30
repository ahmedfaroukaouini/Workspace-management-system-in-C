#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>

typedef struct {
    int jour;
    enum mois {
        JANVIER = 1, FEVRIER = 2, MARS = 3, AVRIL = 4, MAI = 5, JUIN = 6,
        JUILLET = 7, AOUT = 8, SEPTEMBRE = 9, OCTOBRE = 10, NOVEMBRE = 11, DECEMBRE = 12
    } mois;
    int annee;
    int heures, minutes, secondes;
} date;

typedef struct {
    char nom[100];
    int capacite;
    float tarif_horaire;
    char equipements[255];
    enum statut {
        LIBRE = 0,
        RESERVEE = 1
    } statut;
} salle;

typedef struct {
    int id_reservation;
    char nom_client[100];
    char nom_salle_reservation[100];
    date date_debut;
    date date_fin;
    int nb_personnes;
    float tarif;
    enum statut_reservation {
        EN_COURS = 1,
        ACHEVEE = 2
    } statut_reservation;
} reservation;

typedef struct {
    char nom_salle[100];
    int nb_reservations;
    float ca_total;
} stat_salle;

typedef struct {
    char nom_salle[100];
    double a;       // Pente (variation moyenne du CA en DT par mois)
    double b;       // Ordonnee a l'origine (CA de base au mois t_min)
    double r2;      // Coefficient de determination (fiabilite entre 0 et 1)
    int t_min;      // Indice du premier mois de reference (annee * 12 + mois - 1)
    int nb_mois;    // Nombre de mois utilises pour entrainer le modele
    bool valide;    // true si l'historique couvre au moins 2 mois distincts
} modele_regression;

// Lecture / Chargement JSON
char *read_data(const char *path);
int charger_salles(const char *path, salle **tableau_salles);
int charger_reservations(const char *path, reservation **tableau_reservations);

// Dates et validations
int parse_date(const char *str, date *d);
int comparer_dates(date d1, date d2);
void verifier_disponible(const salle *salles, int nb_salles);
bool verifier_capacite(const char *nom_salle, int nb_guest, const salle *salles, int nb_salles);
bool verifier_chevauchement_dates(date De, date Fe, date Dn, date Fn);
bool verifier_chevauchement_reservations(const reservation *resv,
                                         const reservation *tableau_reservations,
                                         int nb_reservations);

// Tarif, creation et facturation
int calculer_tarif(reservation *resv, const salle *tableau_salles, int nb_salles);
int creer_reservation(int id_reservation, const char * const nom_client,
                      const char * const nom_salle_reservation,
                      date date_debut, date date_fin,
                      int nb_personnes, float tarif, char statut);
int generer_facture(int id_reservation,
                    const reservation *reservations, int nb_reservations,
                    const salle *salles, int nb_salles);

// Statistiques
float calculer_ca_salle(const char *nom_salle,
                        const reservation *reservations, int nb_reservations);
void afficher_ca_par_salle(const salle *salles, int nb_salles,
                           const reservation *reservations, int nb_reservations);
int compter_reservations_par_mois(const reservation *tableau_reservations, int nb_reservations,
                                  int mois_cible, int annee);
void afficher_reservations_par_mois(const reservation *reservations, int nb_reservations,
                                    int annee);
int calculer_salles_populaires(const salle *salles, int nb_salles,
                               const reservation *reservations, int nb_reservations,
                               stat_salle **classement);
void afficher_salles_populaires(const salle *salles, int nb_salles,
                                const reservation *reservations, int nb_reservations,
                                int top_n);

// Previsions (Regression lineaire par moindres carres ordinaires)
modele_regression entrainer_regression_salle(const char *nom_salle,
                                             const reservation *reservations,
                                             int nb_reservations);
double predire_ca_salle(const modele_regression *modele,
                        int mois_cible, int annee_cible);
void afficher_previsions_ca(const salle *salles, int nb_salles,
                            const reservation *reservations, int nb_reservations,
                            int mois_cible, int annee_cible);

#endif
