#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <sys/stat.h>
#include <cjson/cJSON.h>
#include "../include/utils.h"

int creer_reservation(int id_reservation, const char * const nom_client,
                      const char * const nom_salle_reservation,
                      date date_debut, date date_fin,
                      int nb_personnes, float tarif, char statut) {
    char *contenu = read_data("data/reservations.json");
    cJSON *tableau = contenu ? cJSON_Parse(contenu) : NULL;
    free(contenu);

    if (!cJSON_IsArray(tableau)) {
        if (tableau) cJSON_Delete(tableau);
        tableau = cJSON_CreateArray();
    }

    cJSON *json = cJSON_CreateObject();
    cJSON_AddNumberToObject(json, "id_reservation", id_reservation);
    cJSON_AddStringToObject(json, "nom_client", nom_client);
    cJSON_AddStringToObject(json, "nom_salle_reservation", nom_salle_reservation);

    char str_date_debut[24];
    char str_date_fin[24];
    snprintf(str_date_debut, sizeof(str_date_debut), "%02d-%02d-%04d %02d:%02d:%02d",
             date_debut.jour, date_debut.mois, date_debut.annee,
             date_debut.heures, date_debut.minutes, date_debut.secondes);
    snprintf(str_date_fin, sizeof(str_date_fin), "%02d-%02d-%04d %02d:%02d:%02d",
             date_fin.jour, date_fin.mois, date_fin.annee,
             date_fin.heures, date_fin.minutes, date_fin.secondes);

    cJSON_AddStringToObject(json, "date_debut", str_date_debut);
    cJSON_AddStringToObject(json, "date_fin", str_date_fin);
    cJSON_AddNumberToObject(json, "nb_personnes", nb_personnes);
    cJSON_AddNumberToObject(json, "tarif", tarif);
    cJSON_AddNumberToObject(json, "statut_reservation", (int)statut);

    cJSON_AddItemToArray(tableau, json);

    char *json_str = cJSON_Print(tableau);
    if (!json_str) {
        cJSON_Delete(tableau);
        return -1;
    }

    FILE *fp = fopen("data/reservations.json", "w");
    if (!fp) {
        cJSON_free(json_str);
        cJSON_Delete(tableau);
        return -1;
    }

    fputs(json_str, fp);
    fclose(fp);
    cJSON_free(json_str);
    cJSON_Delete(tableau);
    return 0;
}

char *read_data(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    long taille = ftell(f);
    if (taille < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);

    char *raw_data = (char *)malloc((size_t)taille + 1);
    if (!raw_data) {
        fclose(f);
        return NULL;
    }

    size_t lus = fread(raw_data, 1, (size_t)taille, f);
    raw_data[lus] = '\0';
    fclose(f);
    return raw_data;
}

int charger_salles(const char *path, salle **tableau_salles) {
    if (!path || !tableau_salles) return -1;
    *tableau_salles = NULL;

    char *json_raw_data = read_data(path);
    if (!json_raw_data) return -1;

    cJSON *root = cJSON_Parse(json_raw_data);
    free(json_raw_data);

    if (!root || !cJSON_IsArray(root)) {
        if (root) cJSON_Delete(root);
        return -1;
    }

    int nb_salles = cJSON_GetArraySize(root);
    if (nb_salles == 0) {
        cJSON_Delete(root);
        return 0;
    }

    *tableau_salles = (salle *)calloc((size_t)nb_salles, sizeof(salle));
    if (!*tableau_salles) {
        cJSON_Delete(root);
        return -1;
    }

    for (int i = 0; i < nb_salles; i++) {
        cJSON *item = cJSON_GetArrayItem(root, i);
        cJSON *nom = cJSON_GetObjectItemCaseSensitive(item, "nom");
        cJSON *capacite = cJSON_GetObjectItemCaseSensitive(item, "capacite");
        cJSON *tarif_horaire = cJSON_GetObjectItemCaseSensitive(item, "tarif_horaire");
        cJSON *equipements = cJSON_GetObjectItemCaseSensitive(item, "equipements");
        cJSON *statut = cJSON_GetObjectItemCaseSensitive(item, "statut");

        if (cJSON_IsString(nom) && nom->valuestring) {
            strncpy((*tableau_salles)[i].nom, nom->valuestring,
                    sizeof((*tableau_salles)[i].nom) - 1);
            (*tableau_salles)[i].nom[sizeof((*tableau_salles)[i].nom) - 1] = '\0';
        }
        if (cJSON_IsNumber(capacite)) {
            (*tableau_salles)[i].capacite = capacite->valueint;
        }
        if (cJSON_IsNumber(tarif_horaire)) {
            (*tableau_salles)[i].tarif_horaire = (float)tarif_horaire->valuedouble;
        }
        if (cJSON_IsString(equipements) && equipements->valuestring) {
            strncpy((*tableau_salles)[i].equipements, equipements->valuestring,
                    sizeof((*tableau_salles)[i].equipements) - 1);
            (*tableau_salles)[i].equipements[sizeof((*tableau_salles)[i].equipements) - 1] = '\0';
        }
        if (cJSON_IsNumber(statut)) {
            (*tableau_salles)[i].statut = (enum statut)statut->valueint;
        }
    }

    cJSON_Delete(root);
    return nb_salles;
}

void verifier_disponible(const salle *salles, int nb_salles) {
    if (!salles || nb_salles <= 0) {
        printf("Aucune salle chargee.\n");
        return;
    }

    bool trouvee = false;
    for (int i = 0; i < nb_salles; i++) {
        if (salles[i].statut == LIBRE) {
            printf("%s\n", salles[i].nom);
            trouvee = true;
        }
    }
    if (!trouvee) {
        printf("Aucune salle n'est disponible.\n");
    }
}

bool verifier_capacite(const char *nom_salle, int nb_guest, const salle *salles, int nb_salles) {
    if (!nom_salle || !salles || nb_salles <= 0 || nb_guest <= 0) {
        return false;
    }

    for (int i = 0; i < nb_salles; i++) {
        if (strcmp(salles[i].nom, nom_salle) == 0) {
            return nb_guest <= salles[i].capacite;
        }
    }
    return false;
}

int parse_date(const char *str, date *d) {
    if (!str || !d) return 0;

    int j, m, a, h, min, s;
    char extra;

    int parsed = sscanf(str, "%d-%d-%d %d:%d:%d%c", &j, &m, &a, &h, &min, &s, &extra);
    if (parsed != 6) {
        return 0;
    }
    if (j < 1 || j > 31 || m < JANVIER || m > DECEMBRE || a < 1900 ||
        h < 0 || h > 23 || min < 0 || min > 59 || s < 0 || s > 59) {
        return 0;
    }

    d->jour = j;
    d->mois = (enum mois)m;
    d->annee = a;
    d->heures = h;
    d->minutes = min;
    d->secondes = s;
    return 1;
}

int charger_reservations(const char *path, reservation **tableau_reservations) {
    if (!path || !tableau_reservations) return -1;
    *tableau_reservations = NULL;

    char *json_raw_data = read_data(path);
    if (!json_raw_data) return -1;

    cJSON *root = cJSON_Parse(json_raw_data);
    free(json_raw_data);

    if (!root || !cJSON_IsArray(root)) {
        if (root) cJSON_Delete(root);
        return -1;
    }

    int nb_reservations = cJSON_GetArraySize(root);
    if (nb_reservations == 0) {
        cJSON_Delete(root);
        return 0;
    }

    *tableau_reservations = (reservation *)calloc((size_t)nb_reservations, sizeof(reservation));
    if (!*tableau_reservations) {
        cJSON_Delete(root);
        return -1;
    }

    for (int i = 0; i < nb_reservations; i++) {
        cJSON *item = cJSON_GetArrayItem(root, i);
        cJSON *id_reservation = cJSON_GetObjectItemCaseSensitive(item, "id_reservation");
        cJSON *nom_client = cJSON_GetObjectItemCaseSensitive(item, "nom_client");
        cJSON *nom_salle_reservation = cJSON_GetObjectItemCaseSensitive(item, "nom_salle_reservation");
        cJSON *date_debut = cJSON_GetObjectItemCaseSensitive(item, "date_debut");
        cJSON *date_fin = cJSON_GetObjectItemCaseSensitive(item, "date_fin");
        cJSON *nb_personnes = cJSON_GetObjectItemCaseSensitive(item, "nb_personnes");
        cJSON *tarif = cJSON_GetObjectItemCaseSensitive(item, "tarif");
        cJSON *statut_reservation = cJSON_GetObjectItemCaseSensitive(item, "statut_reservation");
        if (!statut_reservation) {
            statut_reservation = cJSON_GetObjectItemCaseSensitive(item, "statut");
        }

        if (cJSON_IsNumber(id_reservation)) {
            (*tableau_reservations)[i].id_reservation = id_reservation->valueint;
        }
        if (cJSON_IsString(nom_client) && nom_client->valuestring) {
            strncpy((*tableau_reservations)[i].nom_client, nom_client->valuestring,
                    sizeof((*tableau_reservations)[i].nom_client) - 1);
            (*tableau_reservations)[i].nom_client[sizeof((*tableau_reservations)[i].nom_client) - 1] = '\0';
        }
        if (cJSON_IsString(nom_salle_reservation) && nom_salle_reservation->valuestring) {
            strncpy((*tableau_reservations)[i].nom_salle_reservation, nom_salle_reservation->valuestring,
                    sizeof((*tableau_reservations)[i].nom_salle_reservation) - 1);
            (*tableau_reservations)[i].nom_salle_reservation[sizeof((*tableau_reservations)[i].nom_salle_reservation) - 1] = '\0';
        }
        if (cJSON_IsString(date_debut) && date_debut->valuestring) {
            parse_date(date_debut->valuestring, &(*tableau_reservations)[i].date_debut);
        }
        if (cJSON_IsString(date_fin) && date_fin->valuestring) {
            parse_date(date_fin->valuestring, &(*tableau_reservations)[i].date_fin);
        }
        if (cJSON_IsNumber(nb_personnes)) {
            (*tableau_reservations)[i].nb_personnes = nb_personnes->valueint;
        }
        if (cJSON_IsNumber(tarif)) {
            (*tableau_reservations)[i].tarif = (float)tarif->valuedouble;
        }
        if (cJSON_IsNumber(statut_reservation)) {
            (*tableau_reservations)[i].statut_reservation =
                (enum statut_reservation)statut_reservation->valueint;
        }
    }

    cJSON_Delete(root);
    return nb_reservations;
}

int comparer_dates(date d1, date d2) {
    if (d1.annee != d2.annee)       return (d1.annee < d2.annee) ? -1 : 1;
    if (d1.mois != d2.mois)         return (d1.mois < d2.mois) ? -1 : 1;
    if (d1.jour != d2.jour)         return (d1.jour < d2.jour) ? -1 : 1;
    if (d1.heures != d2.heures)     return (d1.heures < d2.heures) ? -1 : 1;
    if (d1.minutes != d2.minutes)   return (d1.minutes < d2.minutes) ? -1 : 1;
    if (d1.secondes != d2.secondes) return (d1.secondes < d2.secondes) ? -1 : 1;
    return 0;
}

bool verifier_chevauchement_dates(date De, date Fe, date Dn, date Fn) {
    return (comparer_dates(Dn, Fe) < 0) && (comparer_dates(Fn, De) > 0);
}

bool verifier_chevauchement_reservations(const reservation *resv,
                                         const reservation *tableau_reservations,
                                         int nb_reservations) {
    if (!resv || !tableau_reservations || nb_reservations <= 0) {
        return false;
    }

    for (int i = 0; i < nb_reservations; i++) {
        if (strcmp(tableau_reservations[i].nom_salle_reservation, resv->nom_salle_reservation) == 0 &&
            tableau_reservations[i].statut_reservation == EN_COURS) {
            if (verifier_chevauchement_dates(tableau_reservations[i].date_debut,
                                             tableau_reservations[i].date_fin,
                                             resv->date_debut, resv->date_fin)) {
                return true;
            }
        }
    }
    return false;
}

static time_t date_vers_timestamp(date d) {
    struct tm t = {0};
    t.tm_year  = d.annee - 1900;
    t.tm_mon   = d.mois - 1;
    t.tm_mday  = d.jour;
    t.tm_hour  = d.heures;
    t.tm_min   = d.minutes;
    t.tm_sec   = d.secondes;
    t.tm_isdst = -1;
    return mktime(&t);
}

int calculer_tarif(reservation *resv, const salle *tableau_salles, int nb_salles) {
    if (!resv || !tableau_salles || nb_salles <= 0) {
        return -1;
    }

    int i = 0;
    while (i < nb_salles && strcmp(resv->nom_salle_reservation, tableau_salles[i].nom) != 0) {
        i++;
    }
    if (i == nb_salles) {
        return -1;
    }

    time_t t_debut = date_vers_timestamp(resv->date_debut);
    time_t t_fin   = date_vers_timestamp(resv->date_fin);
    double duree_heures = difftime(t_fin, t_debut) / 3600.0;

    if (duree_heures <= 0) {
        return -1;
    }

    resv->tarif = (float)(duree_heures * tableau_salles[i].tarif_horaire);
    return 0;
}

int generer_facture(int id_reservation,
                    const reservation *reservations, int nb_reservations,
                    const salle *salles, int nb_salles) {
    if (!reservations || nb_reservations <= 0) {
        return -1;
    }

    int idx_res = -1;
    for (int i = 0; i < nb_reservations; i++) {
        if (reservations[i].id_reservation == id_reservation) {
            idx_res = i;
            break;
        }
    }
    if (idx_res == -1) {
        return -1;
    }

    reservation r = reservations[idx_res];

    float tarif_horaire = 0.0f;
    const char *equipements = "Non specifies";
    if (salles && nb_salles > 0) {
        for (int j = 0; j < nb_salles; j++) {
            if (strcmp(r.nom_salle_reservation, salles[j].nom) == 0) {
                tarif_horaire = salles[j].tarif_horaire;
                equipements = salles[j].equipements;
                break;
            }
        }
    }

    double duree = difftime(date_vers_timestamp(r.date_fin),
                            date_vers_timestamp(r.date_debut)) / 3600.0;

    time_t maintenant = time(NULL);
    struct tm *ajd = localtime(&maintenant);

    mkdir("factures", 0755);

    char nom_fichier[64];
    snprintf(nom_fichier, sizeof(nom_fichier), "factures/facture_%d.txt", r.id_reservation);

    FILE *fp = fopen(nom_fichier, "w");
    if (!fp) {
        return -1;
    }

    float montant_ht = r.tarif;
    float tva = montant_ht * 0.18f;
    float montant_ttc = montant_ht + tva;

    fprintf(fp, "============================================================\n");
    fprintf(fp, "                    FACTURE DE RESERVATION                  \n");
    fprintf(fp, "============================================================\n");
    fprintf(fp, "Facture N°      : FAC-%04d-%04d\n", ajd->tm_year + 1900, r.id_reservation);
    fprintf(fp, "Date d'emission : %02d/%02d/%04d\n",
            ajd->tm_mday, ajd->tm_mon + 1, ajd->tm_year + 1900);
    fprintf(fp, "Statut          : %s\n",
            (r.statut_reservation == EN_COURS) ? "EN COURS" : "ACHEVEE");
    fprintf(fp, "------------------------------------------------------------\n");
    fprintf(fp, "CLIENT          : %s\n", r.nom_client);
    fprintf(fp, "SALLE RESERVEE  : %s\n", r.nom_salle_reservation);
    fprintf(fp, "EQUIPEMENTS     : %s\n", equipements);
    fprintf(fp, "PARTICIPANTS    : %d personne(s)\n", r.nb_personnes);
    fprintf(fp, "------------------------------------------------------------\n");
    fprintf(fp, "Debut           : %02d-%02d-%04d a %02d:%02d\n",
            r.date_debut.jour, r.date_debut.mois, r.date_debut.annee,
            r.date_debut.heures, r.date_debut.minutes);
    fprintf(fp, "Fin             : %02d-%02d-%04d a %02d:%02d\n",
            r.date_fin.jour, r.date_fin.mois, r.date_fin.annee,
            r.date_fin.heures, r.date_fin.minutes);
    fprintf(fp, "Duree totale    : %.2f heure(s)\n", duree);
    if (tarif_horaire > 0.0f) {
        fprintf(fp, "Tarif horaire   : %.2f DT / h\n", tarif_horaire);
    }
    fprintf(fp, "============================================================\n");
    fprintf(fp, "Montant HT      : %10.2f DT\n", montant_ht);
    fprintf(fp, "TVA (18%%)       : %10.2f DT\n", tva);
    fprintf(fp, "TOTAL TTC       : %10.2f DT\n", montant_ttc);
    fprintf(fp, "============================================================\n");
    fprintf(fp, "           Merci pour votre confiance !                     \n");

    fclose(fp);
    return 0;
}

float calculer_ca_salle(const char *nom_salle,
                        const reservation *reservations, int nb_reservations) {
    if (!nom_salle || !reservations || nb_reservations <= 0) {
        return 0.0f;
    }

    float ca = 0.0f;
    for (int i = 0; i < nb_reservations; i++) {
        if (strcmp(reservations[i].nom_salle_reservation, nom_salle) == 0) {
            ca += reservations[i].tarif;
        }
    }
    return ca;
}

void afficher_ca_par_salle(const salle *salles, int nb_salles,
                           const reservation *reservations, int nb_reservations) {
    if (!salles || nb_salles <= 0) {
        printf("Aucune salle disponible.\n");
        return;
    }

    float ca_total = 0.0f;

    printf("====================================================================\n");
    printf("%-30s | %-15s | %s\n", "SALLE", "RESERVATIONS", "CHIFFRE D'AFFAIRES");
    printf("--------------------------------------------------------------------\n");

    for (int i = 0; i < nb_salles; i++) {
        int nb_res_salle = 0;
        for (int j = 0; j < nb_reservations; j++) {
            if (strcmp(reservations[j].nom_salle_reservation, salles[i].nom) == 0) {
                nb_res_salle++;
            }
        }

        float ca_salle = calculer_ca_salle(salles[i].nom, reservations, nb_reservations);
        ca_total += ca_salle;

        printf("%-30s | %15d | %12.2f DT\n", salles[i].nom, nb_res_salle, ca_salle);
    }

    printf("====================================================================\n");
    printf("%-30s | %-15s | %12.2f DT\n", "TOTAL GENERAL", "", ca_total);
    printf("====================================================================\n");
}

int compter_reservations_par_mois(const reservation *tableau_reservations, int nb_reservations,
                                  int mois_cible, int annee) {
    if (!tableau_reservations || nb_reservations <= 0 ||
        mois_cible < JANVIER || mois_cible > DECEMBRE) {
        return 0;
    }

    int compteur = 0;
    for (int i = 0; i < nb_reservations; i++) {
        if ((int)tableau_reservations[i].date_debut.mois == mois_cible &&
            (annee <= 0 || tableau_reservations[i].date_debut.annee == annee)) {
            compteur++;
        }
    }
    return compteur;
}

void afficher_reservations_par_mois(const reservation *reservations, int nb_reservations,
                                    int annee) {
    const char *noms_mois[12] = {
        "Janvier", "Fevrier", "Mars", "Avril", "Mai", "Juin",
        "Juillet", "Aout", "Septembre", "Octobre", "Novembre", "Decembre"
    };

    int total_annuel = 0;

    printf("==================================================\n");
    if (annee > 0) {
        printf("  NOMBRE DE RESERVATIONS PAR MOIS (%d)\n", annee);
    } else {
        printf("  NOMBRE DE RESERVATIONS PAR MOIS (TOUTES ANNEES)\n");
    }
    printf("==================================================\n");
    printf("%-15s | %s\n", "MOIS", "NOMBRE DE RESERVATIONS");
    printf("--------------------------------------------------\n");

    for (int m = JANVIER; m <= DECEMBRE; m++) {
        int nb = compter_reservations_par_mois(reservations, nb_reservations, m, annee);
        total_annuel += nb;
        printf("%-15s | %d reservation(s)\n", noms_mois[m - 1], nb);
    }

    printf("==================================================\n");
    printf("%-15s | %d reservation(s)\n", "TOTAL", total_annuel);
    printf("==================================================\n");
}

static int comparer_popularite(const void *a, const void *b) {
    const stat_salle *s1 = (const stat_salle *)a;
    const stat_salle *s2 = (const stat_salle *)b;

    if (s2->nb_reservations != s1->nb_reservations) {
        return s2->nb_reservations - s1->nb_reservations;
    }
    if (s2->ca_total > s1->ca_total) return 1;
    if (s2->ca_total < s1->ca_total) return -1;
    return strcmp(s1->nom_salle, s2->nom_salle);
}

int calculer_salles_populaires(const salle *salles, int nb_salles,
                               const reservation *reservations, int nb_reservations,
                               stat_salle **classement) {
    if (!salles || nb_salles <= 0 || !classement) {
        return -1;
    }

    *classement = (stat_salle *)calloc((size_t)nb_salles, sizeof(stat_salle));
    if (!*classement) {
        return -1;
    }

    for (int i = 0; i < nb_salles; i++) {
        strncpy((*classement)[i].nom_salle, salles[i].nom,
                sizeof((*classement)[i].nom_salle) - 1);
        (*classement)[i].nom_salle[sizeof((*classement)[i].nom_salle) - 1] = '\0';

        for (int j = 0; j < nb_reservations; j++) {
            if (strcmp(reservations[j].nom_salle_reservation, salles[i].nom) == 0) {
                (*classement)[i].nb_reservations++;
                (*classement)[i].ca_total += reservations[j].tarif;
            }
        }
    }

    qsort(*classement, (size_t)nb_salles, sizeof(stat_salle), comparer_popularite);
    return nb_salles;
}

void afficher_salles_populaires(const salle *salles, int nb_salles,
                                const reservation *reservations, int nb_reservations,
                                int top_n) {
    stat_salle *classement = NULL;
    int total = calculer_salles_populaires(salles, nb_salles, reservations, nb_reservations, &classement);
    if (total <= 0) {
        printf("Aucune salle a classer.\n");
        return;
    }

    int limite = (top_n > 0 && top_n < total) ? top_n : total;

    printf("===========================================================================\n");
    printf("  TOP %d DES SALLES LES PLUS POPULAIRES\n", limite);
    printf("===========================================================================\n");
    printf("%-6s | %-30s | %-15s | %s\n", "RANG", "SALLE", "RESERVATIONS", "CHIFFRE D'AFFAIRES");
    printf("---------------------------------------------------------------------------\n");

    for (int i = 0; i < limite; i++) {
        printf("#%-5d | %-30.30s | %15d | %12.2f DT\n",
               i + 1,
               classement[i].nom_salle,
               classement[i].nb_reservations,
               classement[i].ca_total);
    }

    printf("===========================================================================\n");
    free(classement);
}

static int mois_vers_indice(int mois_val, int annee) {
    return annee * 12 + (mois_val - 1);
}

modele_regression entrainer_regression_salle(const char *nom_salle,
                                             const reservation *reservations,
                                             int nb_reservations) {
    modele_regression m;
    memset(&m, 0, sizeof(modele_regression));

    if (nom_salle) {
        strncpy(m.nom_salle, nom_salle, sizeof(m.nom_salle) - 1);
        m.nom_salle[sizeof(m.nom_salle) - 1] = '\0';
    }

    if (!nom_salle || !reservations || nb_reservations <= 0) {
        return m;
    }

    int t_min = 0, t_max = 0;
    bool trouve = false;

    for (int i = 0; i < nb_reservations; i++) {
        int mois_r = (int)reservations[i].date_debut.mois;
        int annee_r = reservations[i].date_debut.annee;
        if (mois_r < JANVIER || mois_r > DECEMBRE || annee_r < 1900) {
            continue;
        }
        int t = mois_vers_indice(mois_r, annee_r);
        if (!trouve) {
            t_min = t_max = t;
            trouve = true;
        } else {
            if (t < t_min) t_min = t;
            if (t > t_max) t_max = t;
        }
    }

    int nb_mois = trouve ? (t_max - t_min + 1) : 0;
    if (!trouve || nb_mois < 2) {
        return m;
    }

    double *y = (double *)calloc((size_t)nb_mois, sizeof(double));
    if (!y) {
        return m;
    }

    for (int i = 0; i < nb_reservations; i++) {
        if (strcmp(reservations[i].nom_salle_reservation, nom_salle) == 0) {
            int mois_r = (int)reservations[i].date_debut.mois;
            int annee_r = reservations[i].date_debut.annee;
            if (mois_r >= JANVIER && mois_r <= DECEMBRE && annee_r >= 1900) {
                int idx = mois_vers_indice(mois_r, annee_r) - t_min;
                if (idx >= 0 && idx < nb_mois) {
                    y[idx] += (double)reservations[i].tarif;
                }
            }
        }
    }

    double somme_x = 0.0;
    double somme_y = 0.0;
    for (int k = 0; k < nb_mois; k++) {
        somme_x += (double)k;
        somme_y += y[k];
    }
    double x_moy = somme_x / (double)nb_mois;
    double y_moy = somme_y / (double)nb_mois;

    double num = 0.0;
    double den = 0.0;
    for (int k = 0; k < nb_mois; k++) {
        double dx = (double)k - x_moy;
        double dy = y[k] - y_moy;
        num += dx * dy;
        den += dx * dx;
    }

    if (den < 1e-12) {
        free(y);
        return m;
    }

    m.a = num / den;
    m.b = y_moy - m.a * x_moy;

    double ss_tot = 0.0;
    double ss_res = 0.0;
    for (int k = 0; k < nb_mois; k++) {
        double y_hat = m.a * (double)k + m.b;
        double err = y[k] - y_hat;
        double ecart = y[k] - y_moy;
        ss_res += err * err;
        ss_tot += ecart * ecart;
    }

    if (ss_tot > 1e-9) {
        m.r2 = 1.0 - (ss_res / ss_tot);
        if (m.r2 < 0.0) m.r2 = 0.0;
        if (m.r2 > 1.0) m.r2 = 1.0;
    } else {
        m.r2 = 0.0;
    }

    m.t_min = t_min;
    m.nb_mois = nb_mois;
    m.valide = true;

    free(y);
    return m;
}

double predire_ca_salle(const modele_regression *modele,
                        int mois_cible, int annee_cible) {
    if (!modele || !modele->valide || mois_cible < JANVIER || mois_cible > DECEMBRE) {
        return 0.0;
    }

    double x_cible = (double)(mois_vers_indice(mois_cible, annee_cible) - modele->t_min);
    double prediction = modele->a * x_cible + modele->b;

    return (prediction > 0.0) ? prediction : 0.0;
}

void afficher_previsions_ca(const salle *salles, int nb_salles,
                            const reservation *reservations, int nb_reservations,
                            int mois_cible, int annee_cible) {
    if (!salles || nb_salles <= 0) {
        printf("Aucune salle disponible.\n");
        return;
    }

    double total_prevu = 0.0;

    printf("=================================================================================\n");
    printf("  PREVISION DU CHIFFRE D'AFFAIRES PAR SALLE (%02d/%04d)\n", mois_cible, annee_cible);
    printf("=================================================================================\n");
    printf("%-28s | %-14s | %-8s | %s\n", "SALLE", "TENDANCE/MOIS", "R2", "CA PREVU");
    printf("---------------------------------------------------------------------------------\n");

    for (int i = 0; i < nb_salles; i++) {
        modele_regression mod = entrainer_regression_salle(salles[i].nom, reservations, nb_reservations);
        double prev = predire_ca_salle(&mod, mois_cible, annee_cible);
        total_prevu += prev;

        printf("%-28.28s | %+10.2f DT | %6.1f%% | %11.2f DT\n",
               salles[i].nom, mod.a, mod.r2 * 100.0, prev);
    }

    printf("=================================================================================\n");
    printf("%-56s | %11.2f DT\n", "TOTAL CA PREVU POUR LE MOIS", total_prevu);
    printf("=================================================================================\n");
}
