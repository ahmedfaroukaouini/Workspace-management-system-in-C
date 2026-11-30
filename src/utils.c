#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <cjson/cJSON.h>
#include "../include/utils.h"


int creer_reservation(int id_reservation, const char * const  nom_client,const char * const nom_salle_reservation, date date_debut, date date_fin, int nb_personnes, float tarif, char statut) {
// create a cJSON object
   cJSON *json = cJSON_CreateObject();
   cJSON_AddNumberToObject(json, "id_reservation", id_reservation);
   cJSON_AddStringToObject(json, "nom_client",nom_client);
   cJSON_AddStringToObject(json, "salle", nom_salle_reservation);
   char str_date_debut[20];
   char str_date_fin[20];
   sprintf(str_date_debut, "%02d-%02d-%04d", date_debut.jour, date_debut.mois, date_debut.annee);
   sprintf(str_date_fin, "%02d-%02d-%04d", date_fin.jour, date_fin.mois, date_fin.annee);
   cJSON_AddStringToObject(json, "date_debut", str_date_debut);
   cJSON_AddStringToObject(json, "date_fin", str_date_fin); 
   cJSON_AddNumberToObject(json, "nb_personnes", nb_personnes );
   cJSON_AddNumberToObject(json, "tarif", tarif);
   cJSON_AddNumberToObject(json, "statut", statut);

  

   // convert the cJSON object to a JSON string
   char *json_str = cJSON_Print(json);

   // write the JSON string to a file
   FILE *fp = fopen("data/reservations.json", "a");
   if (fp == NULL) {
       printf("Error: Unable to open the file.\n");
       return 1;
   }
   printf("%s\n", json_str);
   fputs(json_str, fp);
   fclose(fp);
   // free the JSON string and cJSON object
   cJSON_free(json_str);
   cJSON_Delete(json);
   return 0;

}

 

char* read_data(const char* path) {
  
  FILE* f = fopen(path, "rb");
  
  if (!f) {
    perror("Error opening file !");
    return NULL;
  }

  fseek(f, 0, SEEK_END);
  long taille = ftell(f);
  rewind(f);
  
  char* raw_data = (char*)malloc(taille + 1);

  if (raw_data) {
    fread(raw_data, 1, taille, f);
    raw_data[taille] = '\0';
  }

  fclose(f);
  return raw_data;
  
}

// function that loads data from salles.json into an array 
int charger_salles(const char* path, salle** tableau_salles) {
  char* json_raw_data = read_data(path);
  if (!json_raw_data) perror("error reading json");
  cJSON* root = cJSON_Parse(json_raw_data);
  free(json_raw_data);
  if (!root || !cJSON_IsArray(root)){
    fprintf(stderr, "Erreur de parsing JSON ou le format n'est pas un tableau.\n");
    if (root) cJSON_Delete(root);
  
  }
  int nb_salles = cJSON_GetArraySize(root);
  *tableau_salles = (salle*)malloc(nb_salles * sizeof(salle));
  if (!*tableau_salles) {
    cJSON_Delete(root);
    
  }
  for (int i = 0; i < nb_salles ; i++) {
    cJSON* item = cJSON_GetArrayItem(root, i);
    cJSON* nom = cJSON_GetObjectItemCaseSensitive(item, "nom");
    cJSON* capacite = cJSON_GetObjectItemCaseSensitive(item, "capacite");
    cJSON* tarif_horaire = cJSON_GetObjectItemCaseSensitive(item, "tarif_horaire");
    cJSON* equipements = cJSON_GetObjectItemCaseSensitive(item, "equipements");
    cJSON* statut = cJSON_GetObjectItemCaseSensitive(item, "statut");

    // vérificatin des erreurs et remplissage du tableau_salles   nom->valuestring === (*nom).valuestring
    if (cJSON_IsString(nom) && nom->valuestring){
      // (*tableau_salles)[i].nom = nom->valuestring;   ch = "",  "bonjour", strncpy(ch, "bonjour", 2), ch =  "bo"
      strncpy((*tableau_salles)[i].nom, nom->valuestring,sizeof((*tableau_salles)[i].nom)-1);
      (*tableau_salles)[i].nom[sizeof((*tableau_salles)[i].nom) - 1] = '\0';
    }

    if (cJSON_IsNumber(capacite) && capacite->valueint) {
      (*tableau_salles)[i].capacite = capacite->valueint;
    }

    if (cJSON_IsNumber(tarif_horaire) && tarif_horaire->valuedouble) {
      (*tableau_salles)[i].tarif_horaire = tarif_horaire->valuedouble;
    }

    if (cJSON_IsString(equipements) && equipements->valuestring) {
      strncpy((*tableau_salles)[i].equipements, equipements->valuestring, sizeof((*tableau_salles)[i].equipements) -1);
      (*tableau_salles)[i].equipements[sizeof((*tableau_salles)[i].equipements) - 1] = '\0';
    }

    if (cJSON_IsNumber(statut) && statut->valueint) {
      (*tableau_salles)[i].statut = statut->valueint;
    }

   

    
  }
  return nb_salles;
  cJSON_Delete(root);
    
} 

// fonction qui vérifie s'il y a au moins une salle disponible 

void verifier_disponible( salle* salles){
  int x = 1;
  for (int i = 0; i<50; i++){
    x = x*(salles[i].statut);
  }
  if (x == 0) {
    for (int i = 0; i<50; i++){
      if (salles[i].statut == 0){
        printf("%s\n",salles[i].nom);
      }    
    }
  }
  else{
      printf("Aucune salle n'est disponible");
  }
}


// fonction qui vérifie que la salle a la capcité suffisante
bool verifier_capacite(const char* nom_salle, int nb_guest, salle* salles) {
  bool test = false;
  for (int i = 0; i<50; i++) {
    if (strcmp(salles[i].nom, nom_salle) && nb_guest<=salles[i].capacite) {
      test = true;
    }
  }
  return test;
}


// fonction pour remplir une case date dans un tableau de réservations à partir d'une chain de la forme "DD-MM-YYYY hh:mm:ss"
int parse_date(const char *str, date *d) {
    int mois_temp;

    int parsed = sscanf(str, "%d-%d-%d %d:%d:%d",
                        &d->jour, &mois_temp, &d->annee,
                        &d->heures, &d->minutes, &d->secondes);

    if (parsed != 6 || mois_temp < JANVIER || mois_temp > DECEMBRE) {
        return 0; // Invalid format or out-of-range month
    }

    d->mois = (enum mois)mois_temp;
    return 1; // Success
}



// fonction qui charge les réservations dans un tableau dynamique 
int charger_reservations(const char* path, reservation** tableau_reservations){

  char* json_raw_data = read_data(path);
  if (!json_raw_data) perror("error reading json");

  cJSON* root = cJSON_Parse(json_raw_data);

  free(json_raw_data);

  if (!root || !cJSON_IsArray(root)){
    fprintf(stderr, "Erreur de parsing JSON ou le format n'est pas un tableau.\n");
    if (root) cJSON_Delete(root);
  }
  
  int nb_reservations= cJSON_GetArraySize(root);
  
  *tableau_reservations = (reservation*)malloc(nb_reservations * sizeof(reservation));
  
  if (!*tableau_reservations) {
    cJSON_Delete(root);
  }
  

  for (int i = 0; i < nb_reservations ; i++) {
    cJSON* item = cJSON_GetArrayItem(root, i);
    cJSON* id_reservation = cJSON_GetObjectItemCaseSensitive(item, "id_reservation");
    cJSON* nom_client = cJSON_GetObjectItemCaseSensitive(item, "nom_client");
    cJSON* nom_salle_reservation = cJSON_GetObjectItemCaseSensitive(item, "nom_salle_reservation");
    cJSON* date_debut = cJSON_GetObjectItemCaseSensitive(item, "date_debut");
    cJSON* date_fin = cJSON_GetObjectItemCaseSensitive(item, "date_fin");
    cJSON* nb_personnes = cJSON_GetObjectItemCaseSensitive(item, "nb_personnes");
    cJSON* tarif = cJSON_GetObjectItemCaseSensitive(item, "tarif");
    cJSON* statut_reservation = cJSON_GetObjectItemCaseSensitive(item, "statut_reservation");
    
  
    // vérificatin des erreurs et remplissage du tableau_salles   nom->valuestring === (*nom).valuestring
    if (cJSON_IsNumber(id_reservation) && id_reservation->valueint){
      // (*tableau_salles)[i].nom = nom->valuestring;   ch = "",  "bonjour", strncpy(ch, "bonjour", 2), ch =  "bo"
      (*tableau_reservations)[i].id_reservation = id_reservation->valueint;

    }

    if (cJSON_IsString(nom_client) && nom_client->valuestring) {
      strncpy((*tableau_reservations)[i].nom_client, nom_client->valuestring, sizeof((*tableau_reservations)[i].nom_client) -1);
      (*tableau_reservations)[i].nom_client[sizeof((*tableau_reservations)[i].nom_client) - 1] = '\0';
    }

    if (cJSON_IsString(nom_salle_reservation) && nom_salle_reservation->valuestring) {
      strncpy((*tableau_reservations)[i].nom_salle_reservation, nom_salle_reservation->valuestring, sizeof((*tableau_reservations)[i].nom_salle_reservation) -1);
      (*tableau_reservations)[i].nom_salle_reservation[sizeof((*tableau_reservations)[i].nom_salle_reservation) - 1] = '\0';
    }


    if (cJSON_IsString(date_debut) && date_debut->valuestring) {
      parse_date(date_debut->valuestring, &(*tableau_reservations)[i].date_debut );
    }

    if (cJSON_IsString(date_fin) && date_fin->valuestring) {
      parse_date(date_fin->valuestring, &(*tableau_reservations)[i].date_fin );
    }

     if (cJSON_IsNumber(nb_personnes) && nb_personnes->valueint){
      // (*tableau_salles)[i].nom = nom->valuestring;   ch = "",  "bonjour", strncpy(ch, "bonjour", 2), ch =  "bo"
      (*tableau_reservations)[i].nb_personnes = nb_personnes->valueint;

    }
    if (cJSON_IsNumber(tarif) && tarif->valuedouble){
      // (*tableau_salles)[i].nom = nom->valuestring;   ch = "",  "bonjour", strncpy(ch, "bonjour", 2), ch =  "bo"
      (*tableau_reservations)[i].tarif = tarif->valuedouble;

    }
    
    if (cJSON_IsNumber(statut_reservation) && statut_reservation->valueint){
      // (*tableau_salles)[i].nom = nom->valuestring;   ch = "",  "bonjour", strncpy(ch, "bonjour", 2), ch =  "bo"
      (*tableau_reservations)[i].statut_reservation = statut_reservation->valueint;

    }
   
  }

cJSON_Delete(root);
return nb_reservations;
}

// fonction qui compare deux dates d1 et d2, retourne -1 si d1 < d2, 1 si d1 > d2 
int comparer_dates(date d1, date d2) {
    if (d1.annee != d2.annee)       return (d1.annee < d2.annee) ? -1 : 1; // retourne -1 si (d1.annee < d2.annee) est vrai, sinon elle retourne 1 
    if (d1.mois != d2.mois)         return (d1.mois < d2.mois) ? -1 : 1;
    if (d1.jour != d2.jour)         return (d1.jour < d2.jour) ? -1 : 1;
    if (d1.heures != d2.heures)     return (d1.heures < d2.heures) ? -1 : 1;
    if (d1.minutes != d2.minutes)   return (d1.minutes < d2.minutes) ? -1 : 1;
    if (d1.secondes != d2.secondes) return (d1.secondes < d2.secondes) ? -1 : 1;
    return 0; // retourne 0 si les deux dates sont egales 
}

bool verifier_chevauchement_dates(date De, date Fe, date Dn, date Fn){
  if ((comparer_dates(De, Dn) == -1) && (comparer_dates(Fn, Fe) == -1)) return true;
  if ((comparer_dates(Dn, De) == -1) && (comparer_dates(Fn, Fe) == -1)) return true;
  if ((comparer_dates(De, Dn) == -1) && (comparer_dates(Fe, Fn) == -1)) return true;
  if ((comparer_dates(Dn, De) == -1) && (comparer_dates(Fe, Fn) == -1)) return true;
  return false;

}



// fonction qui vérifie si une réservation chevauche avec d'autres reservations
bool verifier_chevauchement_reservations(const reservation* resv, const reservation* tableau_reservations, int nb_reservations) {
  for (int i = 0; i<nb_reservations; i++){
    if (strcmp(tableau_reservations[i].nom_salle_reservation, resv->nom_salle_reservation) && tableau_reservations[i].statut_reservation == 1) {
      if (verifier_chevauchement_dates(tableau_reservations[i].date_debut, tableau_reservations[i].date_fin, resv->date_debut, resv->date_fin)) {
        return true;
      }
    }  
  }
  
  return false;

}




// Convertit une structure date en timestamp (secondes) pour calculer une durée exacte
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

// Calcule et affecte automatiquement resv->tarif
// Retourne 0 en cas de succès, -1 si la salle est introuvable ou les dates invalides
int calculer_tarif(reservation *resv, const salle *tableau_salles, int nb_salles) {
    if (!resv || !tableau_salles || nb_salles <= 0) {
        return -1;
    }

    int i = 0;
    while (i < nb_salles && strcmp(resv->nom_salle_reservation, tableau_salles[i].nom) != 0) {
        i++;
    }

    if (i == nb_salles) {
        fprintf(stderr, "Erreur : salle '%s' introuvable.\n", resv->nom_salle_reservation);
        return -1;
    }

    time_t t_debut = date_vers_timestamp(resv->date_debut);
    time_t t_fin   = date_vers_timestamp(resv->date_fin);
    double duree_heures = difftime(t_fin, t_debut) / 3600.0;

    if (duree_heures <= 0) {
        fprintf(stderr, "Erreur : la date de fin doit etre posterieure a la date de debut.\n");
        return -1;
    }

    resv->tarif = (float)(duree_heures * tableau_salles[i].tarif_horaire);
    return 0;
}


// fonction pour générer une facture pour une réservation donnée sous la forme d'un ficher texte 
int generer_facture(int id_reservation,
                    const reservation *reservations, int nb_reservations,
                    const salle *salles, int nb_salles) {
    if (!reservations || nb_reservations <= 0) {
        fprintf(stderr, "Erreur : aucune reservation disponible.\n");
        return -1;
    }

    // Rechercher la réservation correspondante
    int idx_res = -1;
    for (int i = 0; i < nb_reservations; i++) {
        if (reservations[i].id_reservation == id_reservation) {
            idx_res = i;
            break;
        }
    }

    if (idx_res == -1) {
        fprintf(stderr, "Erreur : reservation #%d introuvable.\n", id_reservation);
        return -1;
    }

    reservation r = reservations[idx_res];

    // Rechercher la salle associée pour récupérer son tarif horaire et ses équipements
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

    //  Calculer la durée en heures
    double duree = difftime(date_vers_timestamp(r.date_fin),
                            date_vers_timestamp(r.date_debut)) / 3600.0;

    // Récupérer la date actuelle du système pour l'émission de la facture
    time_t maintenant = time(NULL);
    struct tm *ajd = localtime(&maintenant);

    // Créer et remplir le fichier de facture
    char nom_fichier[64];
    snprintf(nom_fichier, sizeof(nom_fichier), "factures/facture_%d.txt", r.id_reservation);

    FILE *fp = fopen(nom_fichier, "w");
    if (!fp) {
        perror("Erreur lors de la creation du fichier facture");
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
    fprintf(fp, "TVA (19%%)       : %10.2f DT\n", tva);
    fprintf(fp, "TOTAL TTC       : %10.2f DT\n", montant_ttc);
    fprintf(fp, "============================================================\n");
    fprintf(fp, "           Merci pour votre confiance !                     \n");

    fclose(fp);
    printf("Facture generee avec succes : %s\n", nom_fichier);
    return 0;
}

// Retourne le chiffre d'affaires généré par une salle donnée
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

// Affiche le chiffre d'affaires détaillé pour chaque salle et le total général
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



// fonction qui compte le nombre de réservations par mois
int compter_reservations_par_mois(const reservation *tableau_reservations, int nb_reservations,
                                  int mois_cible, int annee) {
    if (!tableau_reservations || nb_reservations <= 0 ||
        mois_cible < JANVIER || mois_cible > DECEMBRE) {  // ici lorsque j'ai nommé la variable du mois " int mois ", il y a eu une confusion de noms car l'attriut mois existe déja, ce qui donne par suite une erreur de type dans la comparaison, renommer la variable a suffi pour résoudre cette erreur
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


// fonction qui affiche le nombre de reservations par mois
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


// Comparateur pour qsort : trie par nb_reservations décroissant, puis par ca_total décroissant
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

// Construit et trie le classement de toutes les salles (retourne nb_salles ou -1 si erreur)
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

// Version console : affiche le Top N (passer top_n = 0 pour afficher toutes les salles)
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
