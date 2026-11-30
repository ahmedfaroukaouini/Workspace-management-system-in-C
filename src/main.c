#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <locale.h>
#include <ncurses.h>
#include "../include/utils.h"

/* =========================================================================
 *  PALETTE & THEMES (256-color adaptatif + repli 8 couleurs)
 * ========================================================================= */
enum {
    CP_HEADER = 1,
    CP_FOOTER,
    CP_BTN,
    CP_BTN_DANGER,
    CP_BORDER,
    CP_TITLE,
    CP_SELECT,
    CP_ZEBRA,
    CP_MUTED,
    CP_SUCCESS,
    CP_BADGE_OK,
    CP_ERROR,
    CP_BADGE_ERR,
    CP_WARN,
    CP_BADGE_WARN,
    CP_ACCENT,
    CP_BAR_1,
    CP_BAR_2,
    CP_BAR_3,
    CP_SHADOW,
    CP_INPUT,
    CP_GOLD,
    CP_SILVER,
    CP_BRONZE
};

typedef enum {
    THEME_OCEAN = 0,
    THEME_EMERALD = 1,
    THEME_ROYAL = 2,
    THEME_COUNT = 3
} ThemeId;

static ThemeId g_theme = THEME_OCEAN;

static const char *NOMS_THEMES[THEME_COUNT] = {
    "Ocean",
    "Emeraude",
    "Royal"
};

static const char *NOMS_MOIS[12] = {
    "Janvier", "Fevrier", "Mars", "Avril", "Mai", "Juin",
    "Juillet", "Aout", "Septembre", "Octobre", "Novembre", "Decembre"
};

static void appliquer_theme(ThemeId theme) {
    g_theme = theme;
    if (!has_colors()) return;

    use_default_colors();

    if (COLORS >= 256) {
        short c_hdr_bg = 17, c_border = 67, c_title = 81, c_sel_bg = 24;
        short c_btn_bg = 30, c_accent = 221, c_bar1 = 44;

        if (theme == THEME_EMERALD) {
            c_hdr_bg = 22;
            c_border = 65;
            c_title  = 114;
            c_sel_bg = 23;
            c_btn_bg = 29;
            c_accent = 222;
            c_bar1   = 78;
        } else if (theme == THEME_ROYAL) {
            c_hdr_bg = 53;
            c_border = 97;
            c_title  = 147;
            c_sel_bg = 54;
            c_btn_bg = 61;
            c_accent = 219;
            c_bar1   = 141;
        }

        init_pair(CP_HEADER,     231, c_hdr_bg);
        init_pair(CP_FOOTER,     252, 235);
        init_pair(CP_BTN,        231, c_btn_bg);
        init_pair(CP_BTN_DANGER, 231, 160);
        init_pair(CP_BORDER,     c_border, -1);
        init_pair(CP_TITLE,      c_title,  -1);
        init_pair(CP_SELECT,     231, c_sel_bg);
        init_pair(CP_ZEBRA,      252, 235);
        init_pair(CP_MUTED,      245, -1);
        init_pair(CP_SUCCESS,    78,  -1);
        init_pair(CP_BADGE_OK,   231, 28);
        init_pair(CP_ERROR,      203, -1);
        init_pair(CP_BADGE_ERR,  231, 160);
        init_pair(CP_WARN,       220, -1);
        init_pair(CP_BADGE_WARN, 232, 214);
        init_pair(CP_ACCENT,     c_accent, -1);
        init_pair(CP_BAR_1,      c_bar1, -1);
        init_pair(CP_BAR_2,      78,  -1);
        init_pair(CP_BAR_3,      214, -1);
        init_pair(CP_SHADOW,     238, -1);
        init_pair(CP_INPUT,      231, 237);
        init_pair(CP_GOLD,       220, -1);
        init_pair(CP_SILVER,     252, -1);
        init_pair(CP_BRONZE,     172, -1);
    } else {
        short c_primary = (theme == THEME_EMERALD) ? COLOR_GREEN
                        : (theme == THEME_ROYAL)   ? COLOR_MAGENTA
                                                   : COLOR_BLUE;
        short c_title   = (theme == THEME_EMERALD) ? COLOR_GREEN
                        : (theme == THEME_ROYAL)   ? COLOR_MAGENTA
                                                   : COLOR_CYAN;

        init_pair(CP_HEADER,     COLOR_WHITE, c_primary);
        init_pair(CP_FOOTER,     COLOR_WHITE, COLOR_BLACK);
        init_pair(CP_BTN,        COLOR_BLACK, COLOR_CYAN);
        init_pair(CP_BTN_DANGER, COLOR_WHITE, COLOR_RED);
        init_pair(CP_BORDER,     c_title,     -1);
        init_pair(CP_TITLE,      c_title,     -1);
        init_pair(CP_SELECT,     COLOR_BLACK, COLOR_CYAN);
        init_pair(CP_ZEBRA,      -1,          -1);
        init_pair(CP_MUTED,      COLOR_WHITE, -1);
        init_pair(CP_SUCCESS,    COLOR_GREEN, -1);
        init_pair(CP_BADGE_OK,   COLOR_BLACK, COLOR_GREEN);
        init_pair(CP_ERROR,      COLOR_RED,   -1);
        init_pair(CP_BADGE_ERR,  COLOR_WHITE, COLOR_RED);
        init_pair(CP_WARN,       COLOR_YELLOW,-1);
        init_pair(CP_BADGE_WARN, COLOR_BLACK, COLOR_YELLOW);
        init_pair(CP_ACCENT,     COLOR_YELLOW,-1);
        init_pair(CP_BAR_1,      COLOR_CYAN,  -1);
        init_pair(CP_BAR_2,      COLOR_GREEN, -1);
        init_pair(CP_BAR_3,      COLOR_YELLOW,-1);
        init_pair(CP_SHADOW,     COLOR_BLACK, -1);
        init_pair(CP_INPUT,      COLOR_WHITE, COLOR_BLUE);
        init_pair(CP_GOLD,       COLOR_YELLOW,-1);
        init_pair(CP_SILVER,     COLOR_WHITE, -1);
        init_pair(CP_BRONZE,     COLOR_RED,   -1);
    }
}

/* =========================================================================
 *  UTILITAIRES SOURIS, CHAINES & CALCULS RAPIDES
 * ========================================================================= */
static bool est_clic_gauche(mmask_t bstate) {
    return (bstate & (BUTTON1_CLICKED | BUTTON1_PRESSED | BUTTON1_DOUBLE_CLICKED)) != 0;
}

static bool est_double_clic(mmask_t bstate) {
    return (bstate & BUTTON1_DOUBLE_CLICKED) != 0;
}

static bool contient_insensible(const char *texte, const char *filtre) {
    if (!filtre || filtre[0] == '\0') return true;
    if (!texte) return false;

    size_t len_f = strlen(filtre);
    for (size_t i = 0; texte[i] != '\0'; i++) {
        size_t j = 0;
        while (j < len_f && texte[i + j] != '\0' &&
               tolower((unsigned char)texte[i + j]) == tolower((unsigned char)filtre[j])) {
            j++;
        }
        if (j == len_f) return true;
    }
    return false;
}

static void tronquer_chaine(const char *src, char *dst, size_t max_chars) {
    if (!dst || max_chars == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t len = strlen(src);
    if (len <= max_chars) {
        memcpy(dst, src, len + 1);
    } else if (max_chars >= 4) {
        memcpy(dst, src, max_chars - 3);
        dst[max_chars - 3] = '.';
        dst[max_chars - 2] = '.';
        dst[max_chars - 1] = '.';
        dst[max_chars] = '\0';
    } else {
        memcpy(dst, src, max_chars);
        dst[max_chars] = '\0';
    }
}

static double calculer_ca_total(const reservation *reservations, int nb_res) {
    double total = 0.0;
    for (int i = 0; i < nb_res; i++) {
        total += (double)reservations[i].tarif;
    }
    return total;
}

static int compter_salles_libres(const salle *salles, int nb_salles) {
    int c = 0;
    for (int i = 0; i < nb_salles; i++) {
        if (salles[i].statut == LIBRE) c++;
    }
    return c;
}

static int compter_res_en_cours(const reservation *reservations, int nb_res) {
    int c = 0;
    for (int i = 0; i < nb_res; i++) {
        if (reservations[i].statut_reservation == EN_COURS) c++;
    }
    return c;
}

/* =========================================================================
 *  COMPOSANTS VISUELS REUTILISABLES (CADRES, OMBRES, BARRES, SCROLLBAR)
 * ========================================================================= */
static void remplir_ligne(int y, int x, int w, int pair, attr_t attrs) {
    if (w <= 0) return;
    attron(COLOR_PAIR(pair) | attrs);
    mvhline(y, x, ' ', w);
    attroff(COLOR_PAIR(pair) | attrs);
}

static void dessiner_cadre_titre(int y, int x, int h, int w,
                                 const char *titre, int pair_bord, bool ombre) {
    if (h < 3 || w < 4) return;
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);

    /* Ombre douce a droite et en bas */
    if (ombre) {
        attron(COLOR_PAIR(CP_SHADOW));
        for (int r = 1; r <= h; r++) {
            if (y + r < max_y - 1 && x + w < max_x) {
                mvaddch(y + r, x + w, ACS_CKBOARD);
            }
        }
        if (y + h < max_y - 1) {
            for (int c = 1; c <= w; c++) {
                if (x + c < max_x) {
                    mvaddch(y + h, x + c, ACS_CKBOARD);
                }
            }
        }
        attroff(COLOR_PAIR(CP_SHADOW));
    }

    attron(COLOR_PAIR(pair_bord));
    mvaddch(y,         x,         ACS_ULCORNER);
    mvaddch(y,         x + w - 1, ACS_URCORNER);
    mvaddch(y + h - 1, x,         ACS_LLCORNER);
    mvaddch(y + h - 1, x + w - 1, ACS_LRCORNER);
    mvhline(y,         x + 1,     ACS_HLINE, w - 2);
    mvhline(y + h - 1, x + 1,     ACS_HLINE, w - 2);
    mvvline(y + 1,     x,         ACS_VLINE, h - 2);
    mvvline(y + 1,     x + w - 1, ACS_VLINE, h - 2);
    attroff(COLOR_PAIR(pair_bord));

    if (titre && titre[0] != '\0' && w > 8) {
        char buf[128];
        int max_t = w - 6;
        if (max_t > (int)sizeof(buf) - 1) max_t = (int)sizeof(buf) - 1;
        tronquer_chaine(titre, buf, (size_t)max_t);
        attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
        mvprintw(y, x + 2, " %s ", buf);
        attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);
    }
}

static void dessiner_separateur(int y, int x, int w, int pair_bord) {
    if (w < 3) return;
    attron(COLOR_PAIR(pair_bord));
    mvaddch(y, x, ACS_LTEE);
    mvhline(y, x + 1, ACS_HLINE, w - 2);
    mvaddch(y, x + w - 1, ACS_RTEE);
    attroff(COLOR_PAIR(pair_bord));
}

static void dessiner_jauge(int y, int x, int largeur, double ratio, int pair_fill) {
    if (largeur <= 0) return;
    if (ratio < 0.0) ratio = 0.0;
    if (ratio > 1.0) ratio = 1.0;

    int rempli = (int)lround(ratio * (double)largeur);
    if (ratio > 0.0 && rempli == 0) rempli = 1;
    if (rempli > largeur) rempli = largeur;

    attron(COLOR_PAIR(pair_fill) | A_BOLD);
    for (int i = 0; i < rempli; i++) {
        mvaddch(y, x + i, ACS_CKBOARD);
    }
    attroff(COLOR_PAIR(pair_fill) | A_BOLD);

    attron(COLOR_PAIR(CP_MUTED));
    for (int i = rempli; i < largeur; i++) {
        mvaddch(y, x + i, ACS_BULLET);
    }
    attroff(COLOR_PAIR(CP_MUTED));
}

static void dessiner_scrollbar(int y, int x, int h, int offset, int total, int visibles) {
    if (h < 2) return;
    attron(COLOR_PAIR(CP_MUTED));
    mvvline(y, x, ACS_VLINE, h);
    attroff(COLOR_PAIR(CP_MUTED));

    if (total <= visibles || total <= 0) {
        attron(COLOR_PAIR(CP_TITLE));
        mvvline(y, x, ACS_CKBOARD, h);
        attroff(COLOR_PAIR(CP_TITLE));
        return;
    }

    int thumb_h = (visibles * h) / total;
    if (thumb_h < 1) thumb_h = 1;
    if (thumb_h > h) thumb_h = h;

    int max_off = total - visibles;
    int thumb_y = y + (int)(((double)offset / (double)max_off) * (double)(h - thumb_h));

    attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
    mvvline(thumb_y, x, ACS_CKBOARD, thumb_h);
    attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);
}

static void dessiner_entete(const char *ecran, int nb_salles, int nb_res) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    (void)max_y;

    remplir_ligne(0, 0, max_x, CP_HEADER, A_BOLD);
    remplir_ligne(1, 0, max_x, CP_HEADER, A_NORMAL);

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char horloge[32] = "";
    if (t) {
        snprintf(horloge, sizeof(horloge), "%02d/%02d/%04d %02d:%02d",
                 t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
                 t->tm_hour, t->tm_min);
    }

    attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
    mvaddch(0, 2, ACS_DIAMOND);
    printw(" RESERVA PRO  |  %s", ecran);
    attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

    /* Badge Theme cliquable + horloge en haut a droite */
    char badge_theme[32];
    snprintf(badge_theme, sizeof(badge_theme), " [T] %s ", NOMS_THEMES[g_theme]);
    int pos_horloge = max_x - (int)strlen(horloge) - 2;
    int pos_theme   = pos_horloge - (int)strlen(badge_theme) - 2;

    if (pos_theme > 32) {
        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        mvprintw(0, pos_theme, "%s", badge_theme);
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);
    }
    if (pos_horloge > 20) {
        attron(COLOR_PAIR(CP_HEADER));
        mvprintw(0, pos_horloge, "%s", horloge);
        attroff(COLOR_PAIR(CP_HEADER));
    }

    attron(COLOR_PAIR(CP_HEADER));
    mvprintw(1, 2, "Systeme de Gestion & Prevision des Salles  |  Salles: %d  |  Reservations: %d",
             nb_salles, nb_res);
    attroff(COLOR_PAIR(CP_HEADER));
}

static bool clic_sur_theme(const MEVENT *ev, int max_x) {
    if (!ev || ev->y != 0) return false;
    /* Zone approximative du bouton [T] Theme en haut a droite */
    return (ev->x >= max_x - 36 && ev->x <= max_x - 18);
}

static void basculer_theme(void) {
    appliquer_theme((ThemeId)((g_theme + 1) % THEME_COUNT));
}

static void dessiner_barre_bas(const char *aide, const char *btn_droite, bool danger) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);

    remplir_ligne(max_y - 1, 0, max_x, CP_FOOTER, A_NORMAL);
    attron(COLOR_PAIR(CP_FOOTER));
    mvprintw(max_y - 1, 2, "%.*s", max_x - 24, aide);
    attroff(COLOR_PAIR(CP_FOOTER));

    if (btn_droite && btn_droite[0] != '\0') {
        int len = (int)strlen(btn_droite);
        int bx = max_x - len - 2;
        if (bx > 1) {
            int cp = danger ? CP_BTN_DANGER : CP_BTN;
            attron(COLOR_PAIR(cp) | A_BOLD);
            mvprintw(max_y - 1, bx, "%s", btn_droite);
            attroff(COLOR_PAIR(cp) | A_BOLD);
        }
    }
}

static void attendre_retour(void) {
    while (1) {
        int ch = getch();
        if (ch == KEY_RESIZE) continue;
        if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK && est_clic_gauche(ev.bstate)) {
                break;
            }
        } else {
            break;
        }
    }
}

/* Saisie securisee dans un champ stylise (desactive la souris pendant getnstr) */
static void lire_champ_stylise(int y, int x, int largeur_champ, char *buf, int taille) {
    mousemask(0, NULL);
    remplir_ligne(y, x, largeur_champ, CP_INPUT, A_NORMAL);
    attron(COLOR_PAIR(CP_INPUT) | A_BOLD);
    move(y, x + 1);
    echo();
    curs_set(1);
    int max_saisie = (taille - 1 < largeur_champ - 2) ? (taille - 1) : (largeur_champ - 2);
    if (max_saisie < 1) max_saisie = 1;
    getnstr(buf, max_saisie);
    noecho();
    curs_set(0);
    attroff(COLOR_PAIR(CP_INPUT) | A_BOLD);
    mousemask(ALL_MOUSE_EVENTS, NULL);
}

/* Boite de dialogue modale centree (info ou erreur) */
static void afficher_modal_message(const char *titre, const char *ligne1,
                                   const char *ligne2, bool est_erreur) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);

    int w = 64;
    if (w > max_x - 4) w = max_x - 4;
    int h = 9;
    int y = (max_y - h) / 2;
    int x = (max_x - w) / 2;

    for (int r = 0; r < h; r++) {
        remplir_ligne(y + r, x, w, CP_ZEBRA, A_NORMAL);
    }
    dessiner_cadre_titre(y, x, h, w, titre, est_erreur ? CP_ERROR : CP_SUCCESS, true);

    attron(COLOR_PAIR(est_erreur ? CP_ERROR : CP_SUCCESS) | A_BOLD);
    mvprintw(y + 2, x + 3, "%.*s", w - 6, ligne1 ? ligne1 : "");
    attroff(COLOR_PAIR(est_erreur ? CP_ERROR : CP_SUCCESS) | A_BOLD);

    if (ligne2 && ligne2[0] != '\0') {
        attron(COLOR_PAIR(CP_ZEBRA));
        mvprintw(y + 4, x + 3, "%.*s", w - 6, ligne2);
        attroff(COLOR_PAIR(CP_ZEBRA));
    }

    const char *btn = " [ OK / CONTINUER ] ";
    int bx = x + (w - (int)strlen(btn)) / 2;
    attron(COLOR_PAIR(est_erreur ? CP_BTN_DANGER : CP_BTN) | A_BOLD);
    mvprintw(y + h - 3, bx, "%s", btn);
    attroff(COLOR_PAIR(est_erreur ? CP_BTN_DANGER : CP_BTN) | A_BOLD);

    refresh();
    attendre_retour();
}

/* =========================================================================
 *  ECRAN 1 : CATALOGUE DES SALLES (RECHERCHE, FILTRE STATUT, INSPECTEUR)
 * ========================================================================= */
static void ecran_salles(const salle *salles, int nb_salles, int nb_res) {
    int filtre_statut = 0; /* 0 = Toutes, 1 = Libres, 2 = Reservees */
    char recherche[64] = "";
    int selection = 0;
    int offset = 0;

    int *indices = (int *)malloc((size_t)(nb_salles > 0 ? nb_salles : 1) * sizeof(int));
    if (!indices) return;

    while (1) {
        /* Construire la liste filtree */
        int nb_filtres = 0;
        for (int i = 0; i < nb_salles; i++) {
            if (filtre_statut == 1 && salles[i].statut != LIBRE) continue;
            if (filtre_statut == 2 && salles[i].statut != RESERVEE) continue;
            if (!contient_insensible(salles[i].nom, recherche) &&
                !contient_insensible(salles[i].equipements, recherche)) {
                continue;
            }
            indices[nb_filtres++] = i;
        }

        if (selection >= nb_filtres) selection = nb_filtres > 0 ? nb_filtres - 1 : 0;
        if (selection < 0) selection = 0;

        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        clear();
        dessiner_entete("CATALOGUE DES SALLES", nb_salles, nb_res);

        /* Barre d'outils / filtres */
        const char *label_f = (filtre_statut == 0) ? "Toutes"
                            : (filtre_statut == 1) ? "Libres uniquement"
                                                   : "Reservees uniquement";
        int tb_w = max_x - 4;
        dessiner_cadre_titre(3, 2, 3, tb_w, "RECHERCHE & FILTRES", CP_BORDER, false);
        mvprintw(4, 4, "Filtre [/] : ");
        attron(COLOR_PAIR(recherche[0] ? CP_ACCENT : CP_MUTED) | A_BOLD);
        printw("%-22.22s", recherche[0] ? recherche : "(aucun)");
        attroff(COLOR_PAIR(recherche[0] ? CP_ACCENT : CP_MUTED) | A_BOLD);

        printw("   Statut [F] : ");
        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" %s ", label_f);
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        attron(COLOR_PAIR(CP_MUTED));
        mvprintw(4, max_x - 24, "Affichees : %d / %d", nb_filtres, nb_salles);
        attroff(COLOR_PAIR(CP_MUTED));

        /* Zone tableau + inspecteur bas */
        int inspect_h = 5;
        int table_y = 6;
        int table_h = max_y - table_y - inspect_h - 1;
        if (table_h < 5) table_h = 5;
        int lignes_visibles = table_h - 3;
        if (lignes_visibles < 1) lignes_visibles = 1;

        if (selection < offset) offset = selection;
        if (selection >= offset + lignes_visibles) offset = selection - lignes_visibles + 1;
        if (offset < 0) offset = 0;

        dessiner_cadre_titre(table_y, 2, table_h, tb_w, "LISTE DES SALLES", CP_BORDER, false);

        /* En-tete colonnes */
        remplir_ligne(table_y + 1, 3, tb_w - 2, CP_HEADER, A_BOLD);
        attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
        mvprintw(table_y + 1, 4, "%-3s %-26s %8s %13s  %-11s %s",
                 "#", "NOM DE LA SALLE", "CAPACITE", "TARIF / H", "STATUT",
                 (max_x > 84) ? "EQUIPEMENTS" : "");
        attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

        if (nb_filtres == 0) {
            attron(COLOR_PAIR(CP_WARN) | A_BOLD);
            mvprintw(table_y + 3, 6, "Aucune salle ne correspond a votre recherche.");
            attroff(COLOR_PAIR(CP_WARN) | A_BOLD);
        } else {
            for (int i = 0; i < lignes_visibles && (offset + i) < nb_filtres; i++) {
                int pos = offset + i;
                int idx = indices[pos];
                const salle *s = &salles[idx];
                int row = table_y + 2 + i;
                bool sel = (pos == selection);
                int row_cp = sel ? CP_SELECT : ((i % 2 == 1) ? CP_ZEBRA : 0);

                if (row_cp != 0) {
                    remplir_ligne(row, 3, tb_w - 3, row_cp, sel ? A_BOLD : A_NORMAL);
                    attron(COLOR_PAIR(row_cp) | (sel ? A_BOLD : A_NORMAL));
                }

                char nom_tr[32];
                tronquer_chaine(s->nom, nom_tr, 25);
                mvprintw(row, 4, "%3d %-26s %5d p. %9.2f DT  ",
                         idx + 1, nom_tr, s->capacite, s->tarif_horaire);

                if (row_cp != 0) attroff(COLOR_PAIR(row_cp) | (sel ? A_BOLD : A_NORMAL));

                /* Badge statut colore */
                if (s->statut == LIBRE) {
                    attron(COLOR_PAIR(CP_BADGE_OK) | A_BOLD);
                    printw("  LIBRE  ");
                    attroff(COLOR_PAIR(CP_BADGE_OK) | A_BOLD);
                } else {
                    attron(COLOR_PAIR(CP_BADGE_ERR) | A_BOLD);
                    printw(" RESERVEE");
                    attroff(COLOR_PAIR(CP_BADGE_ERR) | A_BOLD);
                }

                if (max_x > 84) {
                    int eq_w = max_x - 73;
                    if (eq_w > 6) {
                        char eq_tr[128];
                        if (eq_w > (int)sizeof(eq_tr) - 1) eq_w = (int)sizeof(eq_tr) - 1;
                        tronquer_chaine(s->equipements, eq_tr, (size_t)eq_w);
                        if (row_cp != 0) attron(COLOR_PAIR(row_cp) | (sel ? A_BOLD : A_NORMAL));
                        printw("  %s", eq_tr);
                        if (row_cp != 0) attroff(COLOR_PAIR(row_cp) | (sel ? A_BOLD : A_NORMAL));
                    }
                }
            }
        }

        dessiner_scrollbar(table_y + 2, 2 + tb_w - 2, lignes_visibles, offset, nb_filtres, lignes_visibles);

        /* Panneau inspecteur bas pour la salle selectionnee */
        int ins_y = table_y + table_h;
        dessiner_cadre_titre(ins_y, 2, inspect_h, tb_w, "FICHE DETAILLEE DE LA SALLE SELECTIONNEE", CP_BORDER, false);
        if (nb_filtres > 0) {
            const salle *s = &salles[indices[selection]];
            attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
            mvprintw(ins_y + 1, 4, "%s", s->nom);
            attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);

            printw("   |   Capacite: ");
            attron(COLOR_PAIR(CP_ACCENT) | A_BOLD);
            printw("%d personnes", s->capacite);
            attroff(COLOR_PAIR(CP_ACCENT) | A_BOLD);

            printw("   |   Tarif: ");
            attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
            printw("%.2f DT/h", s->tarif_horaire);
            attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);

            attron(COLOR_PAIR(CP_MUTED));
            mvprintw(ins_y + 2, 4, "Equipements : ");
            attroff(COLOR_PAIR(CP_MUTED));
            printw("%.*s", tb_w - 20, s->equipements);

            if ((int)strlen(s->equipements) > tb_w - 20 && tb_w > 22) {
                mvprintw(ins_y + 3, 18, "%.*s", tb_w - 20, s->equipements + (tb_w - 20));
            }
        } else {
            attron(COLOR_PAIR(CP_MUTED));
            mvprintw(ins_y + 2, 4, "Selectionnez une salle pour afficher ses equipements complets.");
            attroff(COLOR_PAIR(CP_MUTED));
        }

        dessiner_barre_bas("[HAUT/BAS/Molette] Naviguer | [/] Chercher | [F] Filtrer statut | [T] Theme",
                           " [ RETOUR (Q) ] ", false);
        refresh();

        int ch = getch();
        if (ch == 'q' || ch == 'Q' || ch == 27) {
            if (ch == 27 && recherche[0] != '\0') {
                recherche[0] = '\0';
                selection = offset = 0;
            } else {
                break;
            }
        } else if (ch == 't' || ch == 'T') {
            basculer_theme();
        } else if (ch == 'f' || ch == 'F') {
            filtre_statut = (filtre_statut + 1) % 3;
            selection = offset = 0;
        } else if (ch == '/') {
            lire_champ_stylise(4, 17, 22, recherche, (int)sizeof(recherche));
            selection = offset = 0;
        } else if (ch == KEY_DOWN && selection < nb_filtres - 1) {
            selection++;
        } else if (ch == KEY_UP && selection > 0) {
            selection--;
        } else if (ch == KEY_NPAGE) {
            selection += lignes_visibles;
            if (selection >= nb_filtres) selection = nb_filtres > 0 ? nb_filtres - 1 : 0;
        } else if (ch == KEY_PPAGE) {
            selection -= lignes_visibles;
            if (selection < 0) selection = 0;
        } else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && selection > 0) {
                    selection--;
                }
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && selection < nb_filtres - 1) {
                    selection++;
                }
#endif
                else if (est_clic_gauche(ev.bstate)) {
                    if (clic_sur_theme(&ev, max_x)) {
                        basculer_theme();
                    } else if (ev.y == max_y - 1 && ev.x >= max_x - 20) {
                        break;
                    } else if (ev.y == 4 && ev.x >= 40 && ev.x <= 72) {
                        filtre_statut = (filtre_statut + 1) % 3;
                        selection = offset = 0;
                    } else if (ev.y == 4 && ev.x >= 4 && ev.x <= 39) {
                        lire_champ_stylise(4, 17, 22, recherche, (int)sizeof(recherche));
                        selection = offset = 0;
                    } else if (ev.y >= table_y + 2 && ev.y < table_y + 2 + lignes_visibles) {
                        int clicked = offset + (ev.y - (table_y + 2));
                        if (clicked >= 0 && clicked < nb_filtres) selection = clicked;
                    }
                }
            }
        }
    }

    free(indices);
}

/* =========================================================================
 *  APERCU VISUEL D'UNE FACTURE (.txt) DANS UN CADRE RECU
 * ========================================================================= */
static void afficher_apercu_facture(int id_res, int nb_salles, int nb_res) {
    char chemin[64];
    snprintf(chemin, sizeof(chemin), "factures/facture_%d.txt", id_res);

    FILE *fp = fopen(chemin, "r");
    if (!fp) {
        afficher_modal_message("ERREUR FICHIER", "Impossible d'ouvrir le fichier facture genere :", chemin, true);
        return;
    }

    char lignes[128][256];
    int nb_lignes = 0;
    while (nb_lignes < 128 && fgets(lignes[nb_lignes], sizeof(lignes[nb_lignes]), fp)) {
        size_t len = strlen(lignes[nb_lignes]);
        while (len > 0 && (lignes[nb_lignes][len - 1] == '\n' || lignes[nb_lignes][len - 1] == '\r')) {
            lignes[nb_lignes][--len] = '\0';
        }
        nb_lignes++;
    }
    fclose(fp);

    int offset = 0;
    while (1) {
        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        clear();
        char titre[64];
        snprintf(titre, sizeof(titre), "APERCU FACTURE #%d (%s)", id_res, chemin);
        dessiner_entete(titre, nb_salles, nb_res);

        int card_w = 72;
        if (card_w > max_x - 4) card_w = max_x - 4;
        int card_h = max_y - 5;
        if (card_h < 8) card_h = 8;
        int card_x = (max_x - card_w) / 2;
        int card_y = 3;
        int vis = card_h - 4;
        if (vis < 1) vis = 1;

        dessiner_cadre_titre(card_y, card_x, card_h, card_w, "FACTURE OFFICIELLE GENEREE", CP_SUCCESS, true);

        attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        mvprintw(card_y + 1, card_x + 3, "Fichier enregistre : %s", chemin);
        attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        dessiner_separateur(card_y + 2, card_x, card_w, CP_BORDER);

        for (int i = 0; i < vis && (offset + i) < nb_lignes; i++) {
            const char *txt = lignes[offset + i];
            int r = card_y + 3 + i;
            if (strstr(txt, "TOTAL TTC") != NULL) {
                attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
                mvprintw(r, card_x + 4, "%.*s", card_w - 8, txt);
                attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
            } else if (strstr(txt, "FACTURE") != NULL || strstr(txt, "Montant") != NULL || strstr(txt, "TVA") != NULL) {
                attron(COLOR_PAIR(CP_ACCENT) | A_BOLD);
                mvprintw(r, card_x + 4, "%.*s", card_w - 8, txt);
                attroff(COLOR_PAIR(CP_ACCENT) | A_BOLD);
            } else if (txt[0] == '=' || txt[0] == '-') {
                attron(COLOR_PAIR(CP_MUTED));
                mvprintw(r, card_x + 4, "%.*s", card_w - 8, txt);
                attroff(COLOR_PAIR(CP_MUTED));
            } else {
                mvprintw(r, card_x + 4, "%.*s", card_w - 8, txt);
            }
        }

        dessiner_scrollbar(card_y + 3, card_x + card_w - 2, vis, offset, nb_lignes, vis);
        dessiner_barre_bas("[HAUT/BAS/Molette] Defiler la facture | [Q / ENTREE] Fermer l'apercu",
                           " [ FERMER (Q) ] ", false);
        refresh();

        int ch = getch();
        if (ch == 'q' || ch == 'Q' || ch == 27 || ch == '\n' || ch == KEY_ENTER) {
            break;
        } else if (ch == KEY_DOWN && offset + vis < nb_lignes) {
            offset++;
        } else if (ch == KEY_UP && offset > 0) {
            offset--;
        } else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && offset > 0) offset--;
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && offset + vis < nb_lignes) offset++;
#endif
                else if (est_clic_gauche(ev.bstate) && ev.y == max_y - 1 && ev.x >= max_x - 20) {
                    break;
                }
            }
        }
    }
}

/* =========================================================================
 *  ECRAN 2 : LISTE DES RESERVATIONS (RECHERCHE, FILTRE, FACTURE DIRECTE)
 * ========================================================================= */
static void ecran_reservations(const reservation *reservations, int nb_res,
                               const salle *salles, int nb_salles) {
    int filtre_statut = 0; /* 0 = Toutes, 1 = EN_COURS, 2 = ACHEVEE */
    char recherche[64] = "";
    int selection = 0;
    int offset = 0;

    int *indices = (int *)malloc((size_t)(nb_res > 0 ? nb_res : 1) * sizeof(int));
    if (!indices) return;

    while (1) {
        int nb_filtres = 0;
        for (int i = 0; i < nb_res; i++) {
            if (filtre_statut == 1 && reservations[i].statut_reservation != EN_COURS) continue;
            if (filtre_statut == 2 && reservations[i].statut_reservation != ACHEVEE) continue;
            if (!contient_insensible(reservations[i].nom_client, recherche) &&
                !contient_insensible(reservations[i].nom_salle_reservation, recherche)) {
                continue;
            }
            indices[nb_filtres++] = i;
        }

        if (selection >= nb_filtres) selection = nb_filtres > 0 ? nb_filtres - 1 : 0;
        if (selection < 0) selection = 0;

        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        clear();
        dessiner_entete("GESTION DES RESERVATIONS", nb_salles, nb_res);

        int tb_w = max_x - 4;
        const char *lbl_f = (filtre_statut == 0) ? "Toutes"
                          : (filtre_statut == 1) ? "En cours"
                                                 : "Achevees";
        dessiner_cadre_titre(3, 2, 3, tb_w, "RECHERCHE & FILTRES", CP_BORDER, false);
        mvprintw(4, 4, "Client/Salle [/] : ");
        attron(COLOR_PAIR(recherche[0] ? CP_ACCENT : CP_MUTED) | A_BOLD);
        printw("%-20.20s", recherche[0] ? recherche : "(aucun)");
        attroff(COLOR_PAIR(recherche[0] ? CP_ACCENT : CP_MUTED) | A_BOLD);

        printw("   Statut [S] : ");
        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" %s ", lbl_f);
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        attron(COLOR_PAIR(CP_MUTED));
        mvprintw(4, max_x - 24, "Affichees : %d / %d", nb_filtres, nb_res);
        attroff(COLOR_PAIR(CP_MUTED));

        int inspect_h = 5;
        int table_y = 6;
        int table_h = max_y - table_y - inspect_h - 1;
        if (table_h < 5) table_h = 5;
        int vis = table_h - 3;
        if (vis < 1) vis = 1;

        if (selection < offset) offset = selection;
        if (selection >= offset + vis) offset = selection - vis + 1;
        if (offset < 0) offset = 0;

        dessiner_cadre_titre(table_y, 2, table_h, tb_w, "HISTORIQUE & RESERVATIONS EN COURS", CP_BORDER, false);

        remplir_ligne(table_y + 1, 3, tb_w - 2, CP_HEADER, A_BOLD);
        attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
        mvprintw(table_y + 1, 4, "%-5s %-18s %-20s %-16s %5s %11s  %s",
                 "ID", "CLIENT", "SALLE", "DEBUT", "PERS", "MONTANT", "STATUT");
        attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

        if (nb_filtres == 0) {
            attron(COLOR_PAIR(CP_WARN) | A_BOLD);
            mvprintw(table_y + 3, 6, "Aucune reservation trouvee.");
            attroff(COLOR_PAIR(CP_WARN) | A_BOLD);
        } else {
            for (int i = 0; i < vis && (offset + i) < nb_filtres; i++) {
                int pos = offset + i;
                const reservation *r = &reservations[indices[pos]];
                int row = table_y + 2 + i;
                bool sel = (pos == selection);
                int row_cp = sel ? CP_SELECT : ((i % 2 == 1) ? CP_ZEBRA : 0);

                if (row_cp != 0) {
                    remplir_ligne(row, 3, tb_w - 3, row_cp, sel ? A_BOLD : A_NORMAL);
                    attron(COLOR_PAIR(row_cp) | (sel ? A_BOLD : A_NORMAL));
                }

                char cl[24], sa[24];
                tronquer_chaine(r->nom_client, cl, 17);
                tronquer_chaine(r->nom_salle_reservation, sa, 19);

                mvprintw(row, 4, "#%-4d %-18s %-20s %02d/%02d/%04d %02d:%02d %4d %8.2f DT  ",
                         r->id_reservation, cl, sa,
                         r->date_debut.jour, r->date_debut.mois, r->date_debut.annee,
                         r->date_debut.heures, r->date_debut.minutes,
                         r->nb_personnes, r->tarif);

                if (row_cp != 0) attroff(COLOR_PAIR(row_cp) | (sel ? A_BOLD : A_NORMAL));

                if (r->statut_reservation == EN_COURS) {
                    attron(COLOR_PAIR(CP_BADGE_WARN) | A_BOLD);
                    printw(" EN COURS ");
                    attroff(COLOR_PAIR(CP_BADGE_WARN) | A_BOLD);
                } else {
                    attron(COLOR_PAIR(CP_BADGE_OK) | A_BOLD);
                    printw(" ACHEVEE  ");
                    attroff(COLOR_PAIR(CP_BADGE_OK) | A_BOLD);
                }
            }
        }

        dessiner_scrollbar(table_y + 2, 2 + tb_w - 2, vis, offset, nb_filtres, vis);

        /* Inspecteur bas + bouton generer facture */
        int ins_y = table_y + table_h;
        dessiner_cadre_titre(ins_y, 2, inspect_h, tb_w, "DETAIL DE LA RESERVATION SELECTIONNEE", CP_BORDER, false);
        if (nb_filtres > 0) {
            const reservation *r = &reservations[indices[selection]];
            attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
            mvprintw(ins_y + 1, 4, "Reservation #%d  -  %s", r->id_reservation, r->nom_client);
            attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);

            mvprintw(ins_y + 2, 4, "Salle : ");
            attron(COLOR_PAIR(CP_ACCENT) | A_BOLD);
            printw("%-24.24s", r->nom_salle_reservation);
            attroff(COLOR_PAIR(CP_ACCENT) | A_BOLD);

            printw("  Du %02d-%02d-%04d %02d:%02d au %02d-%02d-%04d %02d:%02d",
                   r->date_debut.jour, r->date_debut.mois, r->date_debut.annee,
                   r->date_debut.heures, r->date_debut.minutes,
                   r->date_fin.jour, r->date_fin.mois, r->date_fin.annee,
                   r->date_fin.heures, r->date_fin.minutes);

            float ttc = r->tarif * 1.18f;
            mvprintw(ins_y + 3, 4, "Participants: %d  |  HT: %.2f DT  |  TTC (18%%): ",
                     r->nb_personnes, r->tarif);
            attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
            printw("%.2f DT", ttc);
            attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);

            if (tb_w > 64) {
                attron(COLOR_PAIR(CP_BTN) | A_BOLD);
                mvprintw(ins_y + 2, tb_w - 22, " [F] FACTURE (.TXT) ");
                attroff(COLOR_PAIR(CP_BTN) | A_BOLD);
            }
        } else {
            attron(COLOR_PAIR(CP_MUTED));
            mvprintw(ins_y + 2, 4, "Double-cliquez ou appuyez sur [F] pour generer une facture.");
            attroff(COLOR_PAIR(CP_MUTED));
        }

        dessiner_barre_bas("[HAUT/BAS/Molette] Defiler | [/] Chercher | [S] Statut | [F / Dbl-Clic] Facture",
                           " [ RETOUR (Q) ] ", false);
        refresh();

        int ch = getch();
        bool lancer_facture = false;

        if (ch == 'q' || ch == 'Q' || ch == 27) {
            if (ch == 27 && recherche[0] != '\0') {
                recherche[0] = '\0';
                selection = offset = 0;
            } else {
                break;
            }
        } else if (ch == 't' || ch == 'T') {
            basculer_theme();
        } else if (ch == 's' || ch == 'S') {
            filtre_statut = (filtre_statut + 1) % 3;
            selection = offset = 0;
        } else if (ch == '/') {
            lire_champ_stylise(4, 23, 20, recherche, (int)sizeof(recherche));
            selection = offset = 0;
        } else if (ch == 'f' || ch == 'F' || ch == '\n' || ch == KEY_ENTER) {
            lancer_facture = true;
        } else if (ch == KEY_DOWN && selection < nb_filtres - 1) {
            selection++;
        } else if (ch == KEY_UP && selection > 0) {
            selection--;
        } else if (ch == KEY_NPAGE) {
            selection += vis;
            if (selection >= nb_filtres) selection = nb_filtres > 0 ? nb_filtres - 1 : 0;
        } else if (ch == KEY_PPAGE) {
            selection -= vis;
            if (selection < 0) selection = 0;
        } else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && selection > 0) {
                    selection--;
                }
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && selection < nb_filtres - 1) {
                    selection++;
                }
#endif
                else if (est_clic_gauche(ev.bstate)) {
                    if (clic_sur_theme(&ev, max_x)) {
                        basculer_theme();
                    } else if (ev.y == max_y - 1 && ev.x >= max_x - 20) {
                        break;
                    } else if (ev.y == 4 && ev.x >= 44 && ev.x <= 72) {
                        filtre_statut = (filtre_statut + 1) % 3;
                        selection = offset = 0;
                    } else if (ev.y == 4 && ev.x >= 4 && ev.x <= 43) {
                        lire_champ_stylise(4, 23, 20, recherche, (int)sizeof(recherche));
                        selection = offset = 0;
                    } else if (ev.y == ins_y + 2 && ev.x >= tb_w - 22 && ev.x <= tb_w) {
                        lancer_facture = true;
                    } else if (ev.y >= table_y + 2 && ev.y < table_y + 2 + vis) {
                        int clicked = offset + (ev.y - (table_y + 2));
                        if (clicked >= 0 && clicked < nb_filtres) {
                            selection = clicked;
                            if (est_double_clic(ev.bstate)) lancer_facture = true;
                        }
                    }
                }
            }
        }

        if (lancer_facture && nb_filtres > 0) {
            int id = reservations[indices[selection]].id_reservation;
            if (generer_facture(id, reservations, nb_res, salles, nb_salles) == 0) {
                afficher_apercu_facture(id, nb_salles, nb_res);
            } else {
                afficher_modal_message("ERREUR FACTURE", "Impossible de generer la facture demandee.", "", true);
            }
        }
    }

    free(indices);
}

/* =========================================================================
 *  SELECTEUR INTERACTIF DE SALLE (POPUP POUR CREATION DE RESERVATION)
 * ========================================================================= */
static int choisir_salle_interactif(const salle *salles, int nb_salles, int nb_res) {
    if (!salles || nb_salles <= 0) return -1;

    int sel = 0, offset = 0;
    char filtre[48] = "";
    int *idx = (int *)malloc((size_t)nb_salles * sizeof(int));
    if (!idx) return -1;

    int resultat = -1;
    while (1) {
        int nb_f = 0;
        for (int i = 0; i < nb_salles; i++) {
            if (contient_insensible(salles[i].nom, filtre)) {
                idx[nb_f++] = i;
            }
        }
        if (sel >= nb_f) sel = nb_f > 0 ? nb_f - 1 : 0;
        if (sel < 0) sel = 0;

        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        clear();
        dessiner_entete("NOUVELLE RESERVATION  >  CHOIX DE LA SALLE", nb_salles, nb_res);

        int w = 74;
        if (w > max_x - 4) w = max_x - 4;
        int h = max_y - 5;
        if (h < 10) h = 10;
        int x = (max_x - w) / 2;
        int y = 3;
        int vis = h - 5;
        if (vis < 1) vis = 1;

        if (sel < offset) offset = sel;
        if (sel >= offset + vis) offset = sel - vis + 1;
        if (offset < 0) offset = 0;

        dessiner_cadre_titre(y, x, h, w, "SELECTIONNEZ UNE SALLE (CLIC OU ENTREE)", CP_BORDER, true);

        mvprintw(y + 1, x + 3, "Recherche rapide [/] : ");
        attron(COLOR_PAIR(filtre[0] ? CP_ACCENT : CP_MUTED) | A_BOLD);
        printw("%-24.24s", filtre[0] ? filtre : "(tapez / pour filtrer)");
        attroff(COLOR_PAIR(filtre[0] ? CP_ACCENT : CP_MUTED) | A_BOLD);

        remplir_ligne(y + 2, x + 1, w - 2, CP_HEADER, A_BOLD);
        attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
        mvprintw(y + 2, x + 3, "%-28s %10s %13s  %s", "SALLE", "CAPACITE", "TARIF / H", "STATUT");
        attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

        for (int i = 0; i < vis && (offset + i) < nb_f; i++) {
            int pos = offset + i;
            const salle *s = &salles[idx[pos]];
            int row = y + 3 + i;
            bool is_sel = (pos == sel);
            int cp = is_sel ? CP_SELECT : ((i % 2 == 1) ? CP_ZEBRA : 0);

            if (cp != 0) {
                remplir_ligne(row, x + 1, w - 3, cp, is_sel ? A_BOLD : A_NORMAL);
                attron(COLOR_PAIR(cp) | (is_sel ? A_BOLD : A_NORMAL));
            }

            char nbuf[32];
            tronquer_chaine(s->nom, nbuf, 27);
            mvprintw(row, x + 3, "%-28s %6d p. %9.2f DT  ", nbuf, s->capacite, s->tarif_horaire);

            if (cp != 0) attroff(COLOR_PAIR(cp) | (is_sel ? A_BOLD : A_NORMAL));

            if (s->statut == LIBRE) {
                attron(COLOR_PAIR(CP_BADGE_OK) | A_BOLD);
                printw(" LIBRE  ");
                attroff(COLOR_PAIR(CP_BADGE_OK) | A_BOLD);
            } else {
                attron(COLOR_PAIR(CP_BADGE_ERR) | A_BOLD);
                printw("RESERVEE");
                attroff(COLOR_PAIR(CP_BADGE_ERR) | A_BOLD);
            }
        }

        dessiner_scrollbar(y + 3, x + w - 2, vis, offset, nb_f, vis);
        dessiner_barre_bas("[HAUT/BAS/Molette] Choisir | [ENTREE / Clic] Valider | [/] Filtrer | [Q] Annuler",
                           " [ ANNULER (Q) ] ", true);
        refresh();

        int ch = getch();
        if (ch == 'q' || ch == 'Q' || ch == 27) {
            resultat = -1;
            break;
        } else if (ch == '/') {
            lire_champ_stylise(y + 1, x + 26, 24, filtre, (int)sizeof(filtre));
            sel = offset = 0;
        } else if (ch == KEY_DOWN && sel < nb_f - 1) {
            sel++;
        } else if (ch == KEY_UP && sel > 0) {
            sel--;
        } else if ((ch == '\n' || ch == KEY_ENTER) && nb_f > 0) {
            resultat = idx[sel];
            break;
        } else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && sel > 0) sel--;
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && sel < nb_f - 1) sel++;
#endif
                else if (est_clic_gauche(ev.bstate)) {
                    if (ev.y == max_y - 1 && ev.x >= max_x - 20) {
                        resultat = -1;
                        break;
                    } else if (ev.y == y + 1 && ev.x >= x + 3 && ev.x <= x + 52) {
                        lire_champ_stylise(y + 1, x + 26, 24, filtre, (int)sizeof(filtre));
                        sel = offset = 0;
                    } else if (ev.y >= y + 3 && ev.y < y + 3 + vis && ev.x > x && ev.x < x + w - 2) {
                        int c = offset + (ev.y - (y + 3));
                        if (c >= 0 && c < nb_f) {
                            if (c == sel || est_double_clic(ev.bstate)) {
                                resultat = idx[c];
                                break;
                            }
                            sel = c;
                        }
                    }
                }
            }
        }
    }

    free(idx);
    return resultat;
}

/* =========================================================================
 *  ECRAN 3 : ASSISTANT DE CREATION DE RESERVATION (CARTE + RECAPITULATIF)
 * ========================================================================= */
static void ecran_creer_reservation(const salle *salles, int nb_salles,
                                    reservation **reservations, int *nb_res) {
    if (!salles || nb_salles <= 0) {
        afficher_modal_message("IMPOSSIBLE", "Aucune salle chargee dans le systeme.", "", true);
        return;
    }

    /* Etape 1 : Choisir la salle dans le selecteur visuel */
    int idx_salle = choisir_salle_interactif(salles, nb_salles, *nb_res);
    if (idx_salle < 0) return;

    reservation r;
    memset(&r, 0, sizeof(r));

    int max_id = 0;
    for (int i = 0; i < *nb_res; i++) {
        if ((*reservations)[i].id_reservation > max_id) {
            max_id = (*reservations)[i].id_reservation;
        }
    }
    r.id_reservation = max_id + 1;
    strncpy(r.nom_salle_reservation, salles[idx_salle].nom, sizeof(r.nom_salle_reservation) - 1);
    r.statut_reservation = EN_COURS;

    /* Etape 2 : Formulaire dans une carte centree */
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);

    clear();
    dessiner_entete("ASSISTANT DE CREATION DE RESERVATION", nb_salles, *nb_res);

    int card_w = 74;
    if (card_w > max_x - 4) card_w = max_x - 4;
    int card_h = 18;
    int cx = (max_x - card_w) / 2;
    int cy = 4;

    dessiner_cadre_titre(cy, cx, card_h, card_w, "FORMULAIRE DE RESERVATION", CP_BORDER, true);

    /* En-tete recap salle selectionnee */
    attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
    mvprintw(cy + 2, cx + 3, "Reservation #%d  |  Salle : %s", r.id_reservation, r.nom_salle_reservation);
    attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);
    attron(COLOR_PAIR(CP_MUTED));
    mvprintw(cy + 3, cx + 3, "Capacite max : %d personnes   |   Tarif horaire : %.2f DT/h",
             salles[idx_salle].capacite, salles[idx_salle].tarif_horaire);
    attroff(COLOR_PAIR(CP_MUTED));
    dessiner_separateur(cy + 4, cx, card_w, CP_BORDER);

    int lbl_x = cx + 3;
    int inp_x = cx + 34;
    int inp_w = card_w - 37;
    if (inp_w < 18) inp_w = 18;

    mvprintw(cy + 6,  lbl_x, "1. Nom du client             :");
    mvprintw(cy + 8,  lbl_x, "2. Nombre de participants    :");
    mvprintw(cy + 10, lbl_x, "3. Debut (JJ-MM-AAAA hh:mm)  :");
    mvprintw(cy + 12, lbl_x, "4. Fin   (JJ-MM-AAAA hh:mm)  :");

    remplir_ligne(cy + 6,  inp_x, inp_w, CP_INPUT, A_NORMAL);
    remplir_ligne(cy + 8,  inp_x, inp_w, CP_INPUT, A_NORMAL);
    remplir_ligne(cy + 10, inp_x, inp_w, CP_INPUT, A_NORMAL);
    remplir_ligne(cy + 12, inp_x, inp_w, CP_INPUT, A_NORMAL);

    dessiner_barre_bas("Remplissez chaque champ puis appuyez sur [ENTREE] (laissez vide pour annuler)",
                       " SAISIE EN COURS ", false);
    refresh();

    /* Champ 1 : Nom du client */
    lire_champ_stylise(cy + 6, inp_x, inp_w, r.nom_client, (int)sizeof(r.nom_client));
    if (r.nom_client[0] == '\0') {
        afficher_modal_message("ANNULE", "Creation de reservation annulee.", "", false);
        return;
    }

    /* Champ 2 : Participants */
    char buf_pers[16] = "";
    lire_champ_stylise(cy + 8, inp_x, inp_w, buf_pers, (int)sizeof(buf_pers));
    r.nb_personnes = atoi(buf_pers);
    if (!verifier_capacite(r.nom_salle_reservation, r.nb_personnes, salles, nb_salles)) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Participants (%d) invalide ou superieur a la capacite (%d).",
                 r.nb_personnes, salles[idx_salle].capacite);
        afficher_modal_message("CAPACITE DEPASSEE", msg, "Veuillez choisir une salle plus grande.", true);
        return;
    }

    /* Champ 3 : Date debut (accepte JJ-MM-AAAA hh:mm ou JJ-MM-AAAA hh:mm:ss) */
    char buf_deb[32] = "", buf_deb_full[40] = "";
    lire_champ_stylise(cy + 10, inp_x, inp_w, buf_deb, (int)sizeof(buf_deb));
    if (strlen(buf_deb) == 16) {
        snprintf(buf_deb_full, sizeof(buf_deb_full), "%s:00", buf_deb);
    } else {
        snprintf(buf_deb_full, sizeof(buf_deb_full), "%s", buf_deb);
    }
    if (!parse_date(buf_deb_full, &r.date_debut)) {
        afficher_modal_message("DATE INVALIDE", "Format de date de debut incorrect.",
                               "Exemple attendu : 15-04-2026 09:00", true);
        return;
    }

    /* Champ 4 : Date fin */
    char buf_fin[32] = "", buf_fin_full[40] = "";
    lire_champ_stylise(cy + 12, inp_x, inp_w, buf_fin, (int)sizeof(buf_fin));
    if (strlen(buf_fin) == 16) {
        snprintf(buf_fin_full, sizeof(buf_fin_full), "%s:00", buf_fin);
    } else {
        snprintf(buf_fin_full, sizeof(buf_fin_full), "%s", buf_fin);
    }
    if (!parse_date(buf_fin_full, &r.date_fin) || comparer_dates(r.date_fin, r.date_debut) <= 0) {
        afficher_modal_message("DATE DE FIN INVALIDE",
                               "La date de fin doit etre valide et strictement apres le debut.",
                               "Exemple attendu : 15-04-2026 12:00", true);
        return;
    }

    /* Verification chevauchement */
    if (verifier_chevauchement_reservations(&r, *reservations, *nb_res)) {
        afficher_modal_message("CONFLIT DE CRENEAU",
                               "Cette salle est deja reservee sur ce creneau horaire.",
                               "Essayez un autre horaire ou une autre salle.", true);
        return;
    }

    /* Calcul automatique du tarif */
    if (calculer_tarif(&r, salles, nb_salles) != 0) {
        afficher_modal_message("ERREUR TARIF", "Impossible de calculer le tarif de cette reservation.", "", true);
        return;
    }

    /* Etape 3 : Carte de confirmation avec decompte HT / TVA / TTC */
    float tva = r.tarif * 0.18f;
    float ttc = r.tarif + tva;
    int choix_btn = 0; /* 0 = Confirmer, 1 = Annuler */

    while (1) {
        getmaxyx(stdscr, max_y, max_x);
        clear();
        dessiner_entete("CONFIRMATION DE LA RESERVATION", nb_salles, *nb_res);

        int rw = 68;
        if (rw > max_x - 4) rw = max_x - 4;
        int rh = 16;
        int rx = (max_x - rw) / 2;
        int ry = (max_y - rh) / 2;

        dessiner_cadre_titre(ry, rx, rh, rw, "RECAPITULATIF & DEVIS ESTIMATIF", CP_SUCCESS, true);

        mvprintw(ry + 2, rx + 4, "Reservation N  : #%d", r.id_reservation);
        mvprintw(ry + 3, rx + 4, "Client         : %s", r.nom_client);
        mvprintw(ry + 4, rx + 4, "Salle          : %s (%d participants)", r.nom_salle_reservation, r.nb_personnes);
        mvprintw(ry + 5, rx + 4, "Debut          : %02d-%02d-%04d a %02d:%02d",
                 r.date_debut.jour, r.date_debut.mois, r.date_debut.annee,
                 r.date_debut.heures, r.date_debut.minutes);
        mvprintw(ry + 6, rx + 4, "Fin            : %02d-%02d-%04d a %02d:%02d",
                 r.date_fin.jour, r.date_fin.mois, r.date_fin.annee,
                 r.date_fin.heures, r.date_fin.minutes);

        dessiner_separateur(ry + 7, rx, rw, CP_BORDER);

        mvprintw(ry + 8,  rx + 4, "Montant HT     : %10.2f DT", r.tarif);
        mvprintw(ry + 9,  rx + 4, "TVA (18%%)      : %10.2f DT", tva);
        attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        mvprintw(ry + 10, rx + 4, "TOTAL TTC      : %10.2f DT", ttc);
        attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);

        const char *b_ok  = " [ CONFIRMER (O) ] ";
        const char *b_can = " [ ANNULER (N) ] ";
        int bx1 = rx + rw / 2 - (int)strlen(b_ok) - 2;
        int bx2 = rx + rw / 2 + 2;

        attron(COLOR_PAIR(choix_btn == 0 ? CP_BADGE_OK : CP_FOOTER) | A_BOLD);
        mvprintw(ry + 13, bx1, "%s", b_ok);
        attroff(COLOR_PAIR(choix_btn == 0 ? CP_BADGE_OK : CP_FOOTER) | A_BOLD);

        attron(COLOR_PAIR(choix_btn == 1 ? CP_BTN_DANGER : CP_FOOTER) | A_BOLD);
        mvprintw(ry + 13, bx2, "%s", b_can);
        attroff(COLOR_PAIR(choix_btn == 1 ? CP_BTN_DANGER : CP_FOOTER) | A_BOLD);

        dessiner_barre_bas("[GAUCHE/DROITE] Choisir | [O / ENTREE] Confirmer | [N / ESC] Annuler",
                           " [ ANNULER (N) ] ", true);
        refresh();

        int ch = getch();
        int action = -1;
        if (ch == 'o' || ch == 'O') action = 1;
        else if (ch == 'n' || ch == 'N' || ch == 27) action = 0;
        else if (ch == KEY_LEFT || ch == KEY_RIGHT || ch == '\t') choix_btn = 1 - choix_btn;
        else if (ch == '\n' || ch == KEY_ENTER) action = (choix_btn == 0) ? 1 : 0;
        else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK && est_clic_gauche(ev.bstate)) {
                if (ev.y == ry + 13 && ev.x >= bx1 && ev.x < bx1 + (int)strlen(b_ok)) action = 1;
                else if (ev.y == ry + 13 && ev.x >= bx2 && ev.x < bx2 + (int)strlen(b_can)) action = 0;
                else if (ev.y == max_y - 1 && ev.x >= max_x - 20) action = 0;
            }
        }

        if (action == 0) {
            afficher_modal_message("ANNULE", "La reservation n'a pas ete enregistree.", "", false);
            return;
        } else if (action == 1) {
            if (creer_reservation(r.id_reservation, r.nom_client, r.nom_salle_reservation,
                                  r.date_debut, r.date_fin, r.nb_personnes,
                                  r.tarif, (char)r.statut_reservation) == 0) {
                /* Recharger les reservations depuis le disque */
                reservation *nouvelles = NULL;
                int n = charger_reservations("data/reservations.json", &nouvelles);
                if (n >= 0) {
                    free(*reservations);
                    *reservations = nouvelles;
                    *nb_res = n;
                }
                char ok_msg[128];
                snprintf(ok_msg, sizeof(ok_msg), "Reservation #%d enregistree (%.2f DT TTC).",
                         r.id_reservation, ttc);
                afficher_modal_message("SUCCES", ok_msg, "Sauvegardee dans data/reservations.json.", false);
            } else {
                afficher_modal_message("ERREUR SAUVEGARDE",
                                       "Echec d'ecriture dans data/reservations.json.", "", true);
            }
            return;
        }
    }
}

/* =========================================================================
 *  ECRAN 4 : GENERATEUR & SELECTION DE FACTURE
 * ========================================================================= */
static void ecran_facture(const reservation *reservations, int nb_res,
                          const salle *salles, int nb_salles) {
    if (!reservations || nb_res <= 0) {
        afficher_modal_message("AUCUNE RESERVATION",
                               "Aucune reservation disponible pour generer une facture.", "", true);
        return;
    }

    int sel = 0, offset = 0;
    while (1) {
        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        clear();
        dessiner_entete("GENERATION DE FACTURE (.TXT)", nb_salles, nb_res);

        int w = max_x - 6;
        if (w > 96) w = 96;
        int x = (max_x - w) / 2;
        int y = 3;
        int h = max_y - 5;
        if (h < 9) h = 9;
        int vis = h - 5;
        if (vis < 1) vis = 1;

        if (sel < offset) offset = sel;
        if (sel >= offset + vis) offset = sel - vis + 1;
        if (offset < 0) offset = 0;

        dessiner_cadre_titre(y, x, h, w, "SELECTIONNEZ UNE RESERVATION A FACTURER (OU TAPEZ [I] POUR SAISIR UN ID)", CP_BORDER, true);

        attron(COLOR_PAIR(CP_MUTED));
        mvprintw(y + 1, x + 3, "Cliquez sur une ligne ou appuyez sur [ENTREE] pour generer factures/facture_<ID>.txt");
        attroff(COLOR_PAIR(CP_MUTED));

        remplir_ligne(y + 2, x + 1, w - 2, CP_HEADER, A_BOLD);
        attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
        mvprintw(y + 2, x + 3, "%-6s %-20s %-22s %-12s %12s", "ID", "CLIENT", "SALLE", "DATE", "TOTAL TTC");
        attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

        for (int i = 0; i < vis && (offset + i) < nb_res; i++) {
            int idx = offset + i;
            const reservation *r = &reservations[idx];
            int row = y + 3 + i;
            bool is_sel = (idx == sel);
            int cp = is_sel ? CP_SELECT : ((i % 2 == 1) ? CP_ZEBRA : 0);

            if (cp != 0) {
                remplir_ligne(row, x + 1, w - 3, cp, is_sel ? A_BOLD : A_NORMAL);
                attron(COLOR_PAIR(cp) | (is_sel ? A_BOLD : A_NORMAL));
            }
            char c_tr[24], s_tr[24];
            tronquer_chaine(r->nom_client, c_tr, 19);
            tronquer_chaine(r->nom_salle_reservation, s_tr, 21);

            mvprintw(row, x + 3, "#%-5d %-20s %-22s %02d-%02d-%04d   %9.2f DT",
                     r->id_reservation, c_tr, s_tr,
                     r->date_debut.jour, r->date_debut.mois, r->date_debut.annee,
                     r->tarif * 1.18f);

            if (cp != 0) attroff(COLOR_PAIR(cp) | (is_sel ? A_BOLD : A_NORMAL));
        }

        dessiner_scrollbar(y + 3, x + w - 2, vis, offset, nb_res, vis);
        dessiner_barre_bas("[HAUT/BAS/Molette] Choisir | [ENTREE / Dbl-Clic] Generer | [I] Saisir ID | [T] Theme",
                           " [ RETOUR (Q) ] ", false);
        refresh();

        int ch = getch();
        int id_cible = -1;

        if (ch == 'q' || ch == 'Q' || ch == 27) {
            break;
        } else if (ch == 't' || ch == 'T') {
            basculer_theme();
        } else if (ch == KEY_DOWN && sel < nb_res - 1) {
            sel++;
        } else if (ch == KEY_UP && sel > 0) {
            sel--;
        } else if (ch == '\n' || ch == KEY_ENTER) {
            id_cible = reservations[sel].id_reservation;
        } else if (ch == 'i' || ch == 'I') {
            char buf_id[16] = "";
            mvprintw(y + 1, x + 3, "Entrez l'ID de la reservation a facturer :                          ");
            lire_champ_stylise(y + 1, x + 46, 12, buf_id, (int)sizeof(buf_id));
            if (buf_id[0] != '\0') id_cible = atoi(buf_id);
        } else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && sel > 0) sel--;
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && sel < nb_res - 1) sel++;
#endif
                else if (est_clic_gauche(ev.bstate)) {
                    if (clic_sur_theme(&ev, max_x)) {
                        basculer_theme();
                    } else if (ev.y == max_y - 1 && ev.x >= max_x - 20) {
                        break;
                    } else if (ev.y >= y + 3 && ev.y < y + 3 + vis && ev.x > x && ev.x < x + w - 2) {
                        int c = offset + (ev.y - (y + 3));
                        if (c >= 0 && c < nb_res) {
                            if (c == sel || est_double_clic(ev.bstate)) {
                                id_cible = reservations[c].id_reservation;
                            }
                            sel = c;
                        }
                    }
                }
            }
        }

        if (id_cible > 0) {
            if (generer_facture(id_cible, reservations, nb_res, salles, nb_salles) == 0) {
                afficher_apercu_facture(id_cible, nb_salles, nb_res);
            } else {
                char msg[96];
                snprintf(msg, sizeof(msg), "Reservation #%d introuvable ou erreur d'ecriture.", id_cible);
                afficher_modal_message("FACTURE IMPOSSIBLE", msg, "", true);
            }
        }
    }
}

/* =========================================================================
 *  ECRAN 5 : CHIFFRE D'AFFAIRES PAR SALLE (BARRES PROPORTIONNELLES + TRI)
 * ========================================================================= */
typedef struct {
    char nom[100];
    int nb_res;
    float ca;
} LigneCA;

static int cmp_ca_desc(const void *a, const void *b) {
    const LigneCA *x = (const LigneCA *)a;
    const LigneCA *y = (const LigneCA *)b;
    if (y->ca > x->ca) return 1;
    if (y->ca < x->ca) return -1;
    return strcmp(x->nom, y->nom);
}

static int cmp_ca_nom(const void *a, const void *b) {
    const LigneCA *x = (const LigneCA *)a;
    const LigneCA *y = (const LigneCA *)b;
    return strcmp(x->nom, y->nom);
}

static void ecran_ca_salles(const salle *salles, int nb_salles,
                            const reservation *reservations, int nb_res) {
    if (!salles || nb_salles <= 0) {
        afficher_modal_message("INFO", "Aucune salle disponible.", "", true);
        return;
    }

    LigneCA *lignes = (LigneCA *)calloc((size_t)nb_salles, sizeof(LigneCA));
    if (!lignes) return;

    double ca_total = 0.0;
    float max_ca = 0.0f;
    for (int i = 0; i < nb_salles; i++) {
        strncpy(lignes[i].nom, salles[i].nom, sizeof(lignes[i].nom) - 1);
        lignes[i].ca = calculer_ca_salle(salles[i].nom, reservations, nb_res);
        for (int j = 0; j < nb_res; j++) {
            if (strcmp(reservations[j].nom_salle_reservation, salles[i].nom) == 0) {
                lignes[i].nb_res++;
            }
        }
        ca_total += (double)lignes[i].ca;
        if (lignes[i].ca > max_ca) max_ca = lignes[i].ca;
    }

    int mode_tri = 0; /* 0 = CA decroissant, 1 = Alphabetique */
    qsort(lignes, (size_t)nb_salles, sizeof(LigneCA), cmp_ca_desc);

    int offset = 0;
    while (1) {
        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        clear();
        dessiner_entete("ANALYSE : CHIFFRE D'AFFAIRES PAR SALLE", nb_salles, nb_res);

        int tb_w = max_x - 4;
        /* Bandeau resume KPI */
        dessiner_cadre_titre(3, 2, 3, tb_w, "SYNTHESE FINANCIERE", CP_BORDER, false);
        mvprintw(4, 4, "CA Total : ");
        attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        printw("%.2f DT", ca_total);
        attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);

        printw("   |   Moyenne / Salle : ");
        attron(COLOR_PAIR(CP_ACCENT) | A_BOLD);
        printw("%.2f DT", nb_salles > 0 ? ca_total / (double)nb_salles : 0.0);
        attroff(COLOR_PAIR(CP_ACCENT) | A_BOLD);

        printw("   |   Tri [S] : ");
        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" %s ", mode_tri == 0 ? "CA Decroissant" : "Nom A-Z");
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        int table_y = 6;
        int table_h = max_y - table_y - 1;
        if (table_h < 6) table_h = 6;
        int vis = table_h - 3;
        if (vis < 1) vis = 1;

        dessiner_cadre_titre(table_y, 2, table_h, tb_w, "REPARTITION DU CHIFFRE D'AFFAIRES", CP_BORDER, false);
        remplir_ligne(table_y + 1, 3, tb_w - 2, CP_HEADER, A_BOLD);
        attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
        mvprintw(table_y + 1, 4, "%-26s %6s %14s %7s   %s",
                 "SALLE", "RES.", "CHIFFRE D'AFF.", "PART",
                 (max_x > 76) ? "VISUALISATION" : "");
        attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

        int bar_w = max_x - 66;
        if (bar_w > 30) bar_w = 30;

        for (int i = 0; i < vis && (offset + i) < nb_salles; i++) {
            const LigneCA *l = &lignes[offset + i];
            int row = table_y + 2 + i;
            int cp = (i % 2 == 1) ? CP_ZEBRA : 0;

            if (cp != 0) {
                remplir_ligne(row, 3, tb_w - 3, cp, A_NORMAL);
                attron(COLOR_PAIR(cp));
            }
            char nbuf[32];
            tronquer_chaine(l->nom, nbuf, 25);
            double part = (ca_total > 0.0) ? ((double)l->ca / ca_total) * 100.0 : 0.0;

            mvprintw(row, 4, "%-26s %6d ", nbuf, l->nb_res);
            if (cp != 0) attroff(COLOR_PAIR(cp));

            attron(COLOR_PAIR(l->ca > 0.0f ? CP_ACCENT : CP_MUTED) | (l->ca > 0.0f ? A_BOLD : A_NORMAL));
            printw("%11.2f DT", l->ca);
            attroff(COLOR_PAIR(l->ca > 0.0f ? CP_ACCENT : CP_MUTED) | (l->ca > 0.0f ? A_BOLD : A_NORMAL));

            if (cp != 0) attron(COLOR_PAIR(cp));
            printw(" %5.1f%%   ", part);
            if (cp != 0) attroff(COLOR_PAIR(cp));

            if (bar_w >= 8) {
                double ratio = (max_ca > 0.0f) ? (double)l->ca / (double)max_ca : 0.0;
                int bcp = (ratio >= 0.7) ? CP_BAR_2 : (ratio >= 0.35 ? CP_BAR_1 : CP_BAR_3);
                dessiner_jauge(row, 61, bar_w, ratio, bcp);
            }
        }

        dessiner_scrollbar(table_y + 2, 2 + tb_w - 2, vis, offset, nb_salles, vis);
        dessiner_barre_bas("[HAUT/BAS/Molette] Defiler | [S] Changer tri | [T] Theme",
                           " [ RETOUR (Q) ] ", false);
        refresh();

        int ch = getch();
        if (ch == 'q' || ch == 'Q' || ch == 27) break;
        else if (ch == 't' || ch == 'T') basculer_theme();
        else if (ch == 's' || ch == 'S') {
            mode_tri = 1 - mode_tri;
            qsort(lignes, (size_t)nb_salles, sizeof(LigneCA),
                  mode_tri == 0 ? cmp_ca_desc : cmp_ca_nom);
            offset = 0;
        } else if (ch == KEY_DOWN && offset + vis < nb_salles) offset++;
        else if (ch == KEY_UP && offset > 0) offset--;
        else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && offset > 0) offset--;
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && offset + vis < nb_salles) offset++;
#endif
                else if (est_clic_gauche(ev.bstate)) {
                    if (clic_sur_theme(&ev, max_x)) basculer_theme();
                    else if (ev.y == max_y - 1 && ev.x >= max_x - 20) break;
                    else if (ev.y == 4 && ev.x >= 50) {
                        mode_tri = 1 - mode_tri;
                        qsort(lignes, (size_t)nb_salles, sizeof(LigneCA),
                              mode_tri == 0 ? cmp_ca_desc : cmp_ca_nom);
                        offset = 0;
                    }
                }
            }
        }
    }

    free(lignes);
}

/* =========================================================================
 *  ECRAN 6 : RESERVATIONS PAR MOIS (HISTOGRAMME COULEUR + SELECTEUR ANNEE)
 * ========================================================================= */
static void ecran_reservations_mois(const reservation *reservations, int nb_res, int nb_salles) {
    /* Annee initiale : 0 = toutes annees, ou annee courante / derniere annee presente */
    int annee = 0;
    int annee_ref = 2026;
    for (int i = 0; i < nb_res; i++) {
        if (reservations[i].date_debut.annee > annee_ref) {
            annee_ref = reservations[i].date_debut.annee;
        }
    }

    while (1) {
        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        int comptes[12];
        int total = 0, max_c = 0, pic_mois = -1;
        for (int m = 0; m < 12; m++) {
            comptes[m] = compter_reservations_par_mois(reservations, nb_res, m + 1, annee);
            total += comptes[m];
            if (comptes[m] > max_c) {
                max_c = comptes[m];
                pic_mois = m;
            }
        }

        clear();
        dessiner_entete("STATISTIQUES MENSUELLES (HISTOGRAMME)", nb_salles, nb_res);

        int w = max_x - 6;
        if (w > 98) w = 98;
        int x = (max_x - w) / 2;

        /* Bandeau selecteur d'annee */
        dessiner_cadre_titre(3, x, 3, w, "PERIODE D'ANALYSE", CP_BORDER, false);
        mvprintw(4, x + 3, "Periode : ");
        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" < ");
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        attron(COLOR_PAIR(CP_ACCENT) | A_BOLD);
        if (annee == 0) printw("  TOUTES ANNEES  ");
        else            printw("   ANNEE %04d    ", annee);
        attroff(COLOR_PAIR(CP_ACCENT) | A_BOLD);

        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" > ");
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        printw("    Total : ");
        attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        printw("%d res.", total);
        attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);

        if (pic_mois >= 0 && max_c > 0 && w > 72) {
            printw("   |   Pic : ");
            attron(COLOR_PAIR(CP_GOLD) | A_BOLD);
            printw("%s (%d)", NOMS_MOIS[pic_mois], max_c);
            attroff(COLOR_PAIR(CP_GOLD) | A_BOLD);
        }

        /* Cadre Histogramme */
        int ch_h = 16;
        if (ch_h > max_y - 8) ch_h = max_y - 8;
        dessiner_cadre_titre(6, x, ch_h, w, "DISTRIBUTION MENSUELLE DES RESERVATIONS", CP_BORDER, true);

        int max_bar = w - 36;
        if (max_bar < 10) max_bar = 10;
        if (max_bar > 50) max_bar = 50;

        for (int m = 0; m < 12 && (m + 2) < ch_h - 1; m++) {
            int row = 8 + m;
            bool est_pic = (m == pic_mois && max_c > 0);

            if (m % 2 == 1) remplir_ligne(row, x + 2, w - 4, CP_ZEBRA, A_NORMAL);

            attron(COLOR_PAIR(est_pic ? CP_GOLD : (m % 2 == 1 ? CP_ZEBRA : 0)) | (est_pic ? A_BOLD : A_NORMAL));
            mvprintw(row, x + 3, "%-11s", NOMS_MOIS[m]);
            attroff(COLOR_PAIR(est_pic ? CP_GOLD : (m % 2 == 1 ? CP_ZEBRA : 0)) | (est_pic ? A_BOLD : A_NORMAL));

            double pct = (total > 0) ? ((double)comptes[m] / (double)total) * 100.0 : 0.0;
            attron(COLOR_PAIR(comptes[m] > 0 ? CP_TITLE : CP_MUTED) | A_BOLD);
            mvprintw(row, x + 15, "%3d", comptes[m]);
            attroff(COLOR_PAIR(comptes[m] > 0 ? CP_TITLE : CP_MUTED) | A_BOLD);

            attron(COLOR_PAIR(CP_MUTED));
            printw(" (%4.1f%%) ", pct);
            attroff(COLOR_PAIR(CP_MUTED));

            double ratio = (max_c > 0) ? (double)comptes[m] / (double)max_c : 0.0;
            int bcp = est_pic ? CP_GOLD : (ratio >= 0.5 ? CP_BAR_2 : CP_BAR_1);
            dessiner_jauge(row, x + 28, max_bar, ratio, bcp);

            if (est_pic && (x + 29 + max_bar + 5) < (x + w - 2)) {
                attron(COLOR_PAIR(CP_GOLD) | A_BOLD);
                mvprintw(row, x + 29 + max_bar, " *PIC");
                attroff(COLOR_PAIR(CP_GOLD) | A_BOLD);
            }
        }

        dessiner_barre_bas("[GAUCHE/DROITE] Changer d'annee | [0] Toutes annees | [T] Theme",
                           " [ RETOUR (Q) ] ", false);
        refresh();

        int ch = getch();
        if (ch == 'q' || ch == 'Q' || ch == 27) break;
        else if (ch == 't' || ch == 'T') basculer_theme();
        else if (ch == '0') annee = 0;
        else if (ch == KEY_LEFT) {
            annee = (annee == 0) ? annee_ref : (annee - 1);
            if (annee < 2015) annee = 0;
        } else if (ch == KEY_RIGHT) {
            annee = (annee == 0) ? annee_ref : (annee + 1);
            if (annee > 2035) annee = 0;
        } else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK && est_clic_gauche(ev.bstate)) {
                if (clic_sur_theme(&ev, max_x)) basculer_theme();
                else if (ev.y == max_y - 1 && ev.x >= max_x - 20) break;
                else if (ev.y == 4 && ev.x >= x + 13 && ev.x <= x + 16) {
                    annee = (annee == 0) ? annee_ref : (annee - 1);
                } else if (ev.y == 4 && ev.x >= x + 33 && ev.x <= x + 36) {
                    annee = (annee == 0) ? annee_ref : (annee + 1);
                }
            }
        }
    }
}

/* =========================================================================
 *  ECRAN 7 : SALLES LES PLUS POPULAIRES (PODIUM TOP 3 + CLASSEMENT)
 * ========================================================================= */
static void ecran_salles_populaires(const salle *salles, int nb_salles,
                                    const reservation *reservations, int nb_res) {
    stat_salle *classement = NULL;
    int total = calculer_salles_populaires(salles, nb_salles, reservations, nb_res, &classement);
    if (total <= 0 || !classement) {
        afficher_modal_message("CLASSEMENT", "Aucune salle disponible a classer.", "", true);
        return;
    }

    bool actives_seulement = false;
    int offset = 0;

    while (1) {
        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        int nb_affiches = 0;
        for (int i = 0; i < total; i++) {
            if (!actives_seulement || classement[i].nb_reservations > 0) nb_affiches++;
        }

        clear();
        dessiner_entete("PALMARES : SALLES LES PLUS POPULAIRES", nb_salles, nb_res);

        int tb_w = max_x - 4;
        /* Podium Top 3 en haut */
        int pod_y = 3;
        int pod_h = 6;
        int card_w = (tb_w - 4) / 3;
        if (card_w >= 20 && max_y >= 22) {
            const char *titres[3] = { " #1  OR (TOP 1) ", " #2  ARGENT ", " #3  BRONZE " };
            int couleurs[3] = { CP_GOLD, CP_SILVER, CP_BRONZE };

            for (int k = 0; k < 3; k++) {
                int cx = 2 + k * (card_w + 2);
                dessiner_cadre_titre(pod_y, cx, pod_h, card_w, titres[k], couleurs[k], false);
                if (k < total) {
                    char nm[48];
                    tronquer_chaine(classement[k].nom_salle, nm, (size_t)(card_w - 4));
                    attron(COLOR_PAIR(couleurs[k]) | A_BOLD);
                    mvprintw(pod_y + 2, cx + 2, "%s", nm);
                    attroff(COLOR_PAIR(couleurs[k]) | A_BOLD);

                    mvprintw(pod_y + 3, cx + 2, "Reservations : %d", classement[k].nb_reservations);
                    attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
                    mvprintw(pod_y + 4, cx + 2, "CA : %.2f DT", classement[k].ca_total);
                    attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
                }
            }
        } else {
            pod_h = 0;
        }

        int table_y = pod_y + pod_h;
        int table_h = max_y - table_y - 1;
        if (table_h < 6) table_h = 6;
        int vis = table_h - 3;
        if (vis < 1) vis = 1;

        if (offset > nb_affiches - vis) offset = nb_affiches - vis;
        if (offset < 0) offset = 0;

        char titre_tab[80];
        snprintf(titre_tab, sizeof(titre_tab), "CLASSEMENT COMPLET (%s - [F] Basculer)",
                 actives_seulement ? "Salles actives uniquement" : "Toutes les salles");
        dessiner_cadre_titre(table_y, 2, table_h, tb_w, titre_tab, CP_BORDER, false);

        remplir_ligne(table_y + 1, 3, tb_w - 2, CP_HEADER, A_BOLD);
        attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
        mvprintw(table_y + 1, 4, "%-6s %-26s %10s %14s   %s",
                 "RANG", "SALLE", "RESERVAT.", "CA GENERE",
                 (max_x > 78) ? "POPULARITE" : "");
        attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

        int max_res_top = (total > 0 && classement[0].nb_reservations > 0) ? classement[0].nb_reservations : 1;
        int bar_w = max_x - 68;
        if (bar_w > 28) bar_w = 28;

        int shown = 0, skipped = 0;
        for (int i = 0; i < total && shown < vis; i++) {
            if (actives_seulement && classement[i].nb_reservations == 0) continue;
            if (skipped < offset) {
                skipped++;
                continue;
            }
            int row = table_y + 2 + shown;
            int cp = (shown % 2 == 1) ? CP_ZEBRA : 0;
            if (cp != 0) remplir_ligne(row, 3, tb_w - 3, cp, A_NORMAL);

            int rcp = (i == 0) ? CP_GOLD : (i == 1 ? CP_SILVER : (i == 2 ? CP_BRONZE : (cp ? cp : 0)));
            if (rcp != 0) attron(COLOR_PAIR(rcp) | (i < 3 ? A_BOLD : A_NORMAL));
            mvprintw(row, 4, "#%-5d ", i + 1);
            if (rcp != 0) attroff(COLOR_PAIR(rcp) | (i < 3 ? A_BOLD : A_NORMAL));

            char nm[32];
            tronquer_chaine(classement[i].nom_salle, nm, 25);
            if (cp != 0) attron(COLOR_PAIR(cp));
            mvprintw(row, 11, "%-26s %10d ", nm, classement[i].nb_reservations);
            if (cp != 0) attroff(COLOR_PAIR(cp));

            attron(COLOR_PAIR(classement[i].ca_total > 0.0f ? CP_ACCENT : CP_MUTED) | A_BOLD);
            printw("%11.2f DT", classement[i].ca_total);
            attroff(COLOR_PAIR(classement[i].ca_total > 0.0f ? CP_ACCENT : CP_MUTED) | A_BOLD);

            if (bar_w >= 8) {
                double ratio = (double)classement[i].nb_reservations / (double)max_res_top;
                int bcp = (i == 0) ? CP_GOLD : (ratio >= 0.5 ? CP_BAR_2 : CP_BAR_1);
                dessiner_jauge(row, 63, bar_w, ratio, bcp);
            }
            shown++;
        }

        dessiner_scrollbar(table_y + 2, 2 + tb_w - 2, vis, offset, nb_affiches, vis);
        dessiner_barre_bas("[HAUT/BAS/Molette] Defiler | [F] Filtrer salles actives | [T] Theme",
                           " [ RETOUR (Q) ] ", false);
        refresh();

        int ch = getch();
        if (ch == 'q' || ch == 'Q' || ch == 27) break;
        else if (ch == 't' || ch == 'T') basculer_theme();
        else if (ch == 'f' || ch == 'F') {
            actives_seulement = !actives_seulement;
            offset = 0;
        } else if (ch == KEY_DOWN && offset + vis < nb_affiches) offset++;
        else if (ch == KEY_UP && offset > 0) offset--;
        else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && offset > 0) offset--;
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && offset + vis < nb_affiches) offset++;
#endif
                else if (est_clic_gauche(ev.bstate)) {
                    if (clic_sur_theme(&ev, max_x)) basculer_theme();
                    else if (ev.y == max_y - 1 && ev.x >= max_x - 20) break;
                }
            }
        }
    }

    free(classement);
}

/* =========================================================================
 *  ECRAN 8 : PREVISION DU CA PAR REGRESSION LINEAIRE (MCO + STEPPING MOIS)
 * ========================================================================= */
typedef struct {
    modele_regression modele;
    double prevision;
} LignePrev;

static int cmp_prev_desc(const void *a, const void *b) {
    const LignePrev *x = (const LignePrev *)a;
    const LignePrev *y = (const LignePrev *)b;
    if (y->prevision > x->prevision) return 1;
    if (y->prevision < x->prevision) return -1;
    return strcmp(x->modele.nom_salle, y->modele.nom_salle);
}

static int cmp_prev_r2(const void *a, const void *b) {
    const LignePrev *x = (const LignePrev *)a;
    const LignePrev *y = (const LignePrev *)b;
    if (y->modele.r2 > x->modele.r2) return 1;
    if (y->modele.r2 < x->modele.r2) return -1;
    return cmp_prev_desc(a, b);
}

static int cmp_prev_nom(const void *a, const void *b) {
    const LignePrev *x = (const LignePrev *)a;
    const LignePrev *y = (const LignePrev *)b;
    return strcmp(x->modele.nom_salle, y->modele.nom_salle);
}

static void ecran_prevision_ca(const salle *salles, int nb_salles,
                               const reservation *reservations, int nb_res) {
    if (!salles || nb_salles <= 0) {
        afficher_modal_message("INFO", "Aucune salle disponible.", "", true);
        return;
    }

    /* Initialiser sur le mois suivant la date actuelle */
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    int mois_cible = t ? (t->tm_mon + 2) : 1;
    int annee_cible = t ? (t->tm_year + 1900) : 2027;
    if (mois_cible > 12) {
        mois_cible = 1;
        annee_cible++;
    }

    LignePrev *lignes = (LignePrev *)calloc((size_t)nb_salles, sizeof(LignePrev));
    if (!lignes) return;

    bool modele_ok = false;
    int nb_mois_hist = 0;
    for (int i = 0; i < nb_salles; i++) {
        lignes[i].modele = entrainer_regression_salle(salles[i].nom, reservations, nb_res);
        if (lignes[i].modele.valide) {
            modele_ok = true;
            nb_mois_hist = lignes[i].modele.nb_mois;
        }
    }

    int mode_tri = 0; /* 0 = CA prevu, 1 = Fiabilite R2, 2 = Nom */
    int offset = 0;

    while (1) {
        double total_prevu = 0.0;
        int nb_hausse = 0, nb_baisse = 0;
        for (int i = 0; i < nb_salles; i++) {
            lignes[i].prevision = predire_ca_salle(&lignes[i].modele, mois_cible, annee_cible);
            total_prevu += lignes[i].prevision;
            if (lignes[i].modele.a > 0.01) nb_hausse++;
            else if (lignes[i].modele.a < -0.01) nb_baisse++;
        }

        qsort(lignes, (size_t)nb_salles, sizeof(LignePrev),
              mode_tri == 0 ? cmp_prev_desc : (mode_tri == 1 ? cmp_prev_r2 : cmp_prev_nom));

        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        clear();
        char titre[80];
        snprintf(titre, sizeof(titre), "PREVISION CA : %s %04d (REGRESSION MCO)",
                 NOMS_MOIS[mois_cible - 1], annee_cible);
        dessiner_entete(titre, nb_salles, nb_res);

        int tb_w = max_x - 4;
        /* Bandeau horizon & KPI */
        dessiner_cadre_titre(3, 2, 4, tb_w, "HORIZON DE PREVISION & SYNTHESE", CP_BORDER, false);
        mvprintw(4, 4, "Mois cible : ");
        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" < ");
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        attron(COLOR_PAIR(CP_ACCENT) | A_BOLD);
        printw(" %-9s %04d ", NOMS_MOIS[mois_cible - 1], annee_cible);
        attroff(COLOR_PAIR(CP_ACCENT) | A_BOLD);

        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" > ");
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        printw("   Total Prevu : ");
        attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        printw("%.2f DT", total_prevu);
        attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);

        const char *lbl_tri = (mode_tri == 0) ? "CA Prevu" : (mode_tri == 1 ? "R2" : "Nom");
        mvprintw(5, 4, "Historique : %d mois  |  Tendances : ", nb_mois_hist);
        attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        printw("^ %d hausse", nb_hausse);
        attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
        printw("  ");
        attron(COLOR_PAIR(CP_ERROR) | A_BOLD);
        printw("v %d baisse", nb_baisse);
        attroff(COLOR_PAIR(CP_ERROR) | A_BOLD);
        printw("   |   Tri [S] : ");
        attron(COLOR_PAIR(CP_BTN) | A_BOLD);
        printw(" %s ", lbl_tri);
        attroff(COLOR_PAIR(CP_BTN) | A_BOLD);

        int table_y = 7;
        int table_h = max_y - table_y - 1;
        if (table_h < 6) table_h = 6;
        int vis = table_h - 3;
        if (vis < 1) vis = 1;

        dessiner_cadre_titre(table_y, 2, table_h, tb_w, "PREVISIONS PAR SALLE (y = a*x + b)", CP_BORDER, false);

        if (!modele_ok) {
            attron(COLOR_PAIR(CP_ERROR) | A_BOLD);
            mvprintw(table_y + 3, 5, "Historique insuffisant : il faut des reservations sur au moins 2 mois distincts.");
            attroff(COLOR_PAIR(CP_ERROR) | A_BOLD);
        } else {
            remplir_ligne(table_y + 1, 3, tb_w - 2, CP_HEADER, A_BOLD);
            attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
            mvprintw(table_y + 1, 4, "%-24s %-15s %-18s %13s  %s",
                     "SALLE", "TENDANCE/MOIS", "CONFIANCE R2", "CA PREVU",
                     (max_x > 94) ? "EQUATION" : "");
            attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

            for (int i = 0; i < vis && (offset + i) < nb_salles; i++) {
                const LignePrev *lp = &lignes[offset + i];
                const modele_regression *m = &lp->modele;
                int row = table_y + 2 + i;
                int cp = (i % 2 == 1) ? CP_ZEBRA : 0;

                if (cp != 0) remplir_ligne(row, 3, tb_w - 3, cp, A_NORMAL);

                char nm[28];
                tronquer_chaine(m->nom_salle, nm, 23);
                if (cp != 0) attron(COLOR_PAIR(cp));
                mvprintw(row, 4, "%-24s ", nm);
                if (cp != 0) attroff(COLOR_PAIR(cp));

                if (m->a > 0.01) {
                    attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
                    printw("^ %+9.2f DT ", m->a);
                    attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
                } else if (m->a < -0.01) {
                    attron(COLOR_PAIR(CP_ERROR) | A_BOLD);
                    printw("v %+9.2f DT ", m->a);
                    attroff(COLOR_PAIR(CP_ERROR) | A_BOLD);
                } else {
                    attron(COLOR_PAIR(CP_MUTED));
                    printw("= %+9.2f DT ", m->a);
                    attroff(COLOR_PAIR(CP_MUTED));
                }

                /* Barre visuelle R2 + pourcentage */
                int r2_cp = (m->r2 >= 0.65) ? CP_BAR_2 : (m->r2 >= 0.30 ? CP_BAR_3 : CP_MUTED);
                dessiner_jauge(row, 45, 8, m->r2, r2_cp);
                if (cp != 0) attron(COLOR_PAIR(cp));
                mvprintw(row, 54, "%5.1f%%  ", m->r2 * 100.0);
                if (cp != 0) attroff(COLOR_PAIR(cp));

                attron(COLOR_PAIR(lp->prevision > 0.0 ? CP_ACCENT : CP_MUTED) |
                       (lp->prevision > 0.0 ? A_BOLD : A_NORMAL));
                printw("%10.2f DT", lp->prevision);
                attroff(COLOR_PAIR(lp->prevision > 0.0 ? CP_ACCENT : CP_MUTED) |
                        (lp->prevision > 0.0 ? A_BOLD : A_NORMAL));

                if (max_x > 94) {
                    attron(COLOR_PAIR(CP_MUTED));
                    printw("  y=%.1fx%+.0f", m->a, m->b);
                    attroff(COLOR_PAIR(CP_MUTED));
                }
            }
            dessiner_scrollbar(table_y + 2, 2 + tb_w - 2, vis, offset, nb_salles, vis);
        }

        dessiner_barre_bas("[GAUCHE/DROITE] -/+1 mois | [D] Saisir MM-AAAA | [S] Trier | [T] Theme",
                           " [ RETOUR (Q) ] ", false);
        refresh();

        int ch = getch();
        if (ch == 'q' || ch == 'Q' || ch == 27) break;
        else if (ch == 't' || ch == 'T') basculer_theme();
        else if (ch == 's' || ch == 'S') {
            mode_tri = (mode_tri + 1) % 3;
            offset = 0;
        } else if (ch == KEY_LEFT) {
            mois_cible--;
            if (mois_cible < 1) { mois_cible = 12; annee_cible--; }
        } else if (ch == KEY_RIGHT) {
            mois_cible++;
            if (mois_cible > 12) { mois_cible = 1; annee_cible++; }
        } else if (ch == 'd' || ch == 'D') {
            char buf[16] = "";
            mvprintw(4, 4, "Saisir MM-AAAA :                    ");
            lire_champ_stylise(4, 21, 12, buf, (int)sizeof(buf));
            int mc = 0, ac = 0;
            if (sscanf(buf, "%d-%d", &mc, &ac) == 2 && mc >= 1 && mc <= 12 && ac >= 1900) {
                mois_cible = mc;
                annee_cible = ac;
            }
        } else if (ch == KEY_DOWN && offset + vis < nb_salles) offset++;
        else if (ch == KEY_UP && offset > 0) offset--;
        else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if ((ev.bstate & BUTTON4_PRESSED) && offset > 0) offset--;
#ifdef BUTTON5_PRESSED
                else if ((ev.bstate & BUTTON5_PRESSED) && offset + vis < nb_salles) offset++;
#endif
                else if (est_clic_gauche(ev.bstate)) {
                    if (clic_sur_theme(&ev, max_x)) basculer_theme();
                    else if (ev.y == max_y - 1 && ev.x >= max_x - 20) break;
                    else if (ev.y == 4 && ev.x >= 17 && ev.x <= 20) {
                        mois_cible--;
                        if (mois_cible < 1) { mois_cible = 12; annee_cible--; }
                    } else if (ev.y == 4 && ev.x >= 37 && ev.x <= 40) {
                        mois_cible++;
                        if (mois_cible > 12) { mois_cible = 1; annee_cible++; }
                    } else if (ev.y == 5 && ev.x >= 56) {
                        mode_tri = (mode_tri + 1) % 3;
                        offset = 0;
                    }
                }
            }
        }
    }

    free(lignes);
}

/* =========================================================================
 *  MENU PRINCIPAL — TABLEAU DE BORD EXECUTIF (KPI + MENU + APERCU)
 * ========================================================================= */
int main(void) {
    setlocale(LC_ALL, "");

    /* Chargement des donnees */
    salle *salles = NULL;
    int nb_salles = charger_salles("data/salles.json", &salles);
    if (nb_salles < 0) {
        nb_salles = charger_salles("data/salles_mathematiciens.json", &salles);
    }
    if (nb_salles < 0) nb_salles = 0;

    reservation *reservations = NULL;
    int nb_reservations = charger_reservations("data/reservations.json", &reservations);
    if (nb_reservations < 0) nb_reservations = 0;

    /* Initialisation ncurses */
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    mouseinterval(150);
    mousemask(ALL_MOUSE_EVENTS, NULL);

    if (has_colors()) {
        start_color();
        appliquer_theme(THEME_OCEAN);
    }

    const char *options[9] = {
        "[1] Catalogue des salles",
        "[2] Gestion des reservations",
        "[3] Nouvelle reservation",
        "[4] Generer une facture (.txt)",
        "[5] Chiffre d'affaires par salle",
        "[6] Reservations par mois (Graphique)",
        "[7] Palmares : Salles populaires",
        "[8] Previsions CA (Regression MCO)",
        "[9] Quitter l'application"
    };

    const char *descriptions[9] = {
        "Parcourez toutes les salles, filtrez par disponibilite, cherchez par equipement et consultez les tarifs.",
        "Consultez l'historique complet, filtrez par client ou statut, et editez une facture d'un double-clic.",
        "Assistant guide : selection visuelle de salle, controle capacite & conflits, calcul automatique TTC.",
        "Generez instantanement un recu formate dans factures/facture_<ID>.txt avec apercu integre.",
        "Comparez les revenus generes par chaque salle avec part du CA total et barres visuelles.",
        "Visualisez la saisonnalite de votre activite mois par mois avec detection automatique des pics.",
        "Decouvrez le podium Or / Argent / Bronze des salles les plus demandees et les plus rentables.",
        "Estimez le chiffre d'affaires futur par moindres carres ordinaires avec indice de fiabilite R2.",
        "Ferme proprement l'application et libere l'ensemble des ressources memoire."
    };

    const int nb_options = 9;
    int selection = 0;

    while (1) {
        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);

        /* KPIs en temps reel */
        int nb_libres   = compter_salles_libres(salles, nb_salles);
        int nb_encours  = compter_res_en_cours(reservations, nb_reservations);
        double ca_total = calculer_ca_total(reservations, nb_reservations);

        stat_salle *top = NULL;
        int nb_top = (nb_salles > 0)
            ? calculer_salles_populaires(salles, nb_salles, reservations, nb_reservations, &top)
            : 0;

        clear();
        dessiner_entete("TABLEAU DE BORD PRINCIPAL", nb_salles, nb_reservations);

        /* Ligne des 4 cartes KPI (si terminal suffisamment haut et large) */
        int kpi_h = 0;
        if (max_y >= 24 && max_x >= 76) {
            kpi_h = 5;
            int kw = (max_x - 10) / 4;
            int kx[4];
            for (int k = 0; k < 4; k++) kx[k] = 2 + k * (kw + 2);

            /* KPI 1 : Salles */
            dessiner_cadre_titre(3, kx[0], kpi_h, kw, "SALLES", CP_BORDER, false);
            attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
            mvprintw(5, kx[0] + 2, "%d salles", nb_salles);
            attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);
            attron(COLOR_PAIR(CP_SUCCESS));
            mvprintw(6, kx[0] + 2, "%d libres", nb_libres);
            attroff(COLOR_PAIR(CP_SUCCESS));

            /* KPI 2 : Reservations */
            dessiner_cadre_titre(3, kx[1], kpi_h, kw, "RESERVATIONS", CP_BORDER, false);
            attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
            mvprintw(5, kx[1] + 2, "%d total", nb_reservations);
            attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);
            attron(COLOR_PAIR(CP_WARN));
            mvprintw(6, kx[1] + 2, "%d en cours", nb_encours);
            attroff(COLOR_PAIR(CP_WARN));

            /* KPI 3 : Chiffre d'affaires */
            dessiner_cadre_titre(3, kx[2], kpi_h, kw, "CA CUMULE", CP_BORDER, false);
            attron(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
            mvprintw(5, kx[2] + 2, "%.0f DT", ca_total);
            attroff(COLOR_PAIR(CP_SUCCESS) | A_BOLD);
            attron(COLOR_PAIR(CP_MUTED));
            mvprintw(6, kx[2] + 2, "HT global");
            attroff(COLOR_PAIR(CP_MUTED));

            /* KPI 4 : Top Salle */
            dessiner_cadre_titre(3, kx[3], kpi_h, kw, "TOP SALLE", CP_GOLD, false);
            if (nb_top > 0 && top && top[0].nb_reservations > 0) {
                char tn[32];
                tronquer_chaine(top[0].nom_salle, tn, (size_t)(kw - 4));
                attron(COLOR_PAIR(CP_GOLD) | A_BOLD);
                mvprintw(5, kx[3] + 2, "%s", tn);
                attroff(COLOR_PAIR(CP_GOLD) | A_BOLD);
                attron(COLOR_PAIR(CP_MUTED));
                mvprintw(6, kx[3] + 2, "%d res.", top[0].nb_reservations);
                attroff(COLOR_PAIR(CP_MUTED));
            } else {
                attron(COLOR_PAIR(CP_MUTED));
                mvprintw(5, kx[3] + 2, "Aucune donnee");
                attroff(COLOR_PAIR(CP_MUTED));
            }
        }

        /* Layout principal : Menu a gauche + Panneau apercu/podium a droite */
        int body_y = 3 + kpi_h + (kpi_h > 0 ? 1 : 0);
        int body_h = max_y - body_y - 2;
        if (body_h < 12) body_h = 12;

        bool deux_colonnes = (max_x >= 92);
        int menu_w = deux_colonnes ? 48 : (max_x - 6);
        if (menu_w > 58) menu_w = 58;
        int menu_x = deux_colonnes ? 2 : (max_x - menu_w) / 2;

        int step = (body_h >= 21) ? 2 : 1;
        int menu_h = nb_options * step + 4;
        if (menu_h > body_h) menu_h = body_h;

        dessiner_cadre_titre(body_y, menu_x, menu_h, menu_w, "NAVIGATION PRINCIPALE", CP_BORDER, true);

        int start_y = body_y + 2;
        for (int i = 0; i < nb_options; i++) {
            int iy = start_y + i * step;
            if (iy >= body_y + menu_h - 1) break;

            bool sel = (i == selection);
            if (sel) {
                int cp = (i == nb_options - 1) ? CP_BTN_DANGER : CP_SELECT;
                remplir_ligne(iy, menu_x + 2, menu_w - 4, cp, A_BOLD);
                attron(COLOR_PAIR(cp) | A_BOLD);
                mvaddch(iy, menu_x + 3, ACS_RARROW);
                printw(" %s", options[i]);
                attroff(COLOR_PAIR(cp) | A_BOLD);
            } else {
                int cp = (i == nb_options - 1) ? CP_ERROR : 0;
                if (cp != 0) attron(COLOR_PAIR(cp));
                mvprintw(iy, menu_x + 5, "%s", options[i]);
                if (cp != 0) attroff(COLOR_PAIR(cp));
            }
        }

        /* Colonne de droite : Apercu contextuel + Mini Top 3 */
        if (deux_colonnes) {
            int right_x = menu_x + menu_w + 3;
            int right_w = max_x - right_x - 2;
            if (right_w >= 26) {
                int desc_h = 8;
                dessiner_cadre_titre(body_y, right_x, desc_h, right_w, "APERCU DU MODULE", CP_BORDER, true);

                attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
                mvprintw(body_y + 2, right_x + 3, "%.*s", right_w - 6, options[selection]);
                attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);

                /* Decoupage propre sur plusieurs lignes */
                const char *d = descriptions[selection];
                int col_w = right_w - 6;
                int dy = body_y + 4;
                int pos = 0;
                int dlen = (int)strlen(d);
                while (pos < dlen && dy < body_y + desc_h - 1) {
                    int take = col_w;
                    if (pos + take >= dlen) {
                        take = dlen - pos;
                    } else {
                        int sp = take;
                        while (sp > 0 && d[pos + sp] != ' ') sp--;
                        if (sp > 0) take = sp;
                    }
                    mvprintw(dy++, right_x + 3, "%.*s", take, d + pos);
                    pos += take;
                    while (pos < dlen && d[pos] == ' ') pos++;
                }

                /* Carte Mini Top 3 sous la description */
                int top_y = body_y + desc_h + 1;
                int top_h = menu_h - desc_h - 1;
                if (top_h >= 6) {
                    dessiner_cadre_titre(top_y, right_x, top_h, right_w, "TOP 3 SALLES POPULAIRES", CP_GOLD, true);
                    int cols[3] = { CP_GOLD, CP_SILVER, CP_BRONZE };
                    for (int k = 0; k < 3 && k < nb_top && (top_y + 2 + k) < (top_y + top_h - 1); k++) {
                        char nm[32];
                        int nm_max = right_w - 22;
                        if (nm_max < 10) nm_max = 10;
                        if (nm_max > 24) nm_max = 24;
                        tronquer_chaine(top[k].nom_salle, nm, (size_t)nm_max);

                        attron(COLOR_PAIR(cols[k]) | A_BOLD);
                        mvprintw(top_y + 2 + k, right_x + 3, "#%d", k + 1);
                        attroff(COLOR_PAIR(cols[k]) | A_BOLD);

                        printw(" %-*s ", nm_max, nm);
                        attron(COLOR_PAIR(CP_ACCENT));
                        printw("%2d res.", top[k].nb_reservations);
                        attroff(COLOR_PAIR(CP_ACCENT));
                    }
                }
            }
        }

        free(top);

        dessiner_barre_bas("[HAUT/BAS] Naviguer | [1-9 / ENTREE / Clic] Ouvrir | [T] Changer theme",
                           " [ QUITTER (9) ] ", true);
        refresh();

        int ch = getch();
        bool executer = false;

        if (ch == KEY_UP) {
            selection = (selection - 1 + nb_options) % nb_options;
        } else if (ch == KEY_DOWN) {
            selection = (selection + 1) % nb_options;
        } else if (ch >= '1' && ch <= '9') {
            selection = ch - '1';
            executer = true;
        } else if (ch == '\n' || ch == KEY_ENTER) {
            executer = true;
        } else if (ch == 't' || ch == 'T') {
            basculer_theme();
        } else if (ch == 'q' || ch == 'Q') {
            selection = 8;
            executer = true;
        } else if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK && est_clic_gauche(ev.bstate)) {
                if (clic_sur_theme(&ev, max_x)) {
                    basculer_theme();
                } else if (ev.y == max_y - 1 && ev.x >= max_x - 20) {
                    selection = 8;
                    executer = true;
                } else if (ev.x >= menu_x + 1 && ev.x <= menu_x + menu_w - 2) {
                    for (int i = 0; i < nb_options; i++) {
                        int iy = start_y + i * step;
                        if (ev.y == iy) {
                            selection = i;
                            executer = true;
                            break;
                        }
                    }
                }
            }
        }

        if (executer) {
            switch (selection) {
                case 0:
                    ecran_salles(salles, nb_salles, nb_reservations);
                    break;
                case 1:
                    ecran_reservations(reservations, nb_reservations, salles, nb_salles);
                    break;
                case 2:
                    ecran_creer_reservation(salles, nb_salles, &reservations, &nb_reservations);
                    break;
                case 3:
                    ecran_facture(reservations, nb_reservations, salles, nb_salles);
                    break;
                case 4:
                    ecran_ca_salles(salles, nb_salles, reservations, nb_reservations);
                    break;
                case 5:
                    ecran_reservations_mois(reservations, nb_reservations, nb_salles);
                    break;
                case 6:
                    ecran_salles_populaires(salles, nb_salles, reservations, nb_reservations);
                    break;
                case 7:
                    ecran_prevision_ca(salles, nb_salles, reservations, nb_reservations);
                    break;
                case 8:
                    endwin();
                    free(salles);
                    free(reservations);
                    return 0;
            }
        }
    }
}
