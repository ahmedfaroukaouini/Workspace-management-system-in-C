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
void charger_salles(const char* path, salle** tableau_salles) {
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
