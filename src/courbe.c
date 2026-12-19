// courbe.c : dessin de la courbe d'apprentissage (taux de victoire + score moyen) dans un PNG.
// On dessine dans un tableau de pixels a double resolution, puis on reduit (anticrenelage),
// et SDL2_image ecrit le PNG. Pas de fenetre : fonctionne aussi pendant un entrainement sans affichage.
#include "courbe.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_POINTS 2048
#define LARGEUR 1600          // taille finale de l'image
#define HAUTEUR 1200
#define SS 2                  // sur-echantillonnage (dessin a 2x puis reduction)
#define SCORE_MAX 500.0f      // 50 briques x 10 points

// couleurs 0xRRGGBB
#define C_FOND    0xFFFFFF
#define C_GRILLE  0xE4E4E4
#define C_AXE     0x222222
#define C_TEXTE   0x222222
#define C_COURBE  0x5548B8
#define C_BARRE   0xB9B3E6
#define C_OR      0xE8A317
#define C_OR_BORD 0x8A5A00

static int   pts_ep[MAX_POINTS];
static float pts_score[MAX_POINTS];
static float pts_taux[MAX_POINTS];
static int   nb_pts = 0;

void courbe_ajouter(int episode, float score_moyen, float taux_victoire) {
    if (nb_pts >= MAX_POINTS) return;
    pts_ep[nb_pts] = episode;
    pts_score[nb_pts] = score_moyen;
    pts_taux[nb_pts] = taux_victoire;
    nb_pts++;
}

// ---------------------------------------------------------------- primitives de dessin
static uint32_t *tampon = NULL;   // LARGEUR*SS x HAUTEUR*SS

static void pixel(int x, int y, uint32_t c) {
    if (x < 0 || y < 0 || x >= LARGEUR * SS || y >= HAUTEUR * SS) return;
    tampon[(size_t)y * LARGEUR * SS + x] = c;
}

static void rectangle(float x0, float y0, float x1, float y1, uint32_t c) {
    for (int y = (int)(y0 * SS); y <= (int)(y1 * SS); y++)
        for (int x = (int)(x0 * SS); x <= (int)(x1 * SS); x++) pixel(x, y, c);
}

static void disque(float cx, float cy, float r, uint32_t c) {
    int R = (int)ceilf(r * SS);
    int X = (int)(cx * SS), Y = (int)(cy * SS);
    for (int dy = -R; dy <= R; dy++)
        for (int dx = -R; dx <= R; dx++)
            if (dx * dx + dy * dy <= r * SS * r * SS) pixel(X + dx, Y + dy, c);
}

// segment d'epaisseur 'ep' (en pixels finaux) ; 'pointille' > 0 : traits de cette longueur
static void ligne(float x0, float y0, float x1, float y1, float ep, uint32_t c, float pointille) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    int n = (int)(len * SS) + 1;
    for (int i = 0; i <= n; i++) {
        float t = (float)i / n;
        if (pointille > 0 && fmodf(t * len, 2 * pointille) > pointille) continue;
        disque(x0 + dx * t, y0 + dy * t, ep / 2, c);
    }
}

// petite police 5x7 (majuscules, chiffres et quelques signes), 1 octet = 1 ligne de 5 bits
typedef struct { char c; uint8_t l[7]; } Glyphe;
static const Glyphe POLICE[] = {
    {'0',{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}}, {'1',{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
    {'2',{0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}}, {'3',{0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}},
    {'4',{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}}, {'5',{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
    {'6',{0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}}, {'7',{0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
    {'8',{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}}, {'9',{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
    {'A',{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'C',{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
    {'D',{0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}}, {'E',{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
    {'I',{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}}, {'L',{0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
    {'M',{0x11,0x1B,0x15,0x15,0x11,0x11,0x11}}, {'N',{0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
    {'O',{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'P',{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
    {'R',{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}}, {'S',{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
    {'T',{0x1F,0x04,0x04,0x04,0x04,0x04,0x04}}, {'U',{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
    {'V',{0x11,0x11,0x11,0x11,0x11,0x0A,0x04}}, {'X',{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
    {'Y',{0x11,0x11,0x0A,0x04,0x04,0x04,0x04}}, {'(',{0x02,0x04,0x08,0x08,0x08,0x04,0x02}},
    {')',{0x08,0x04,0x02,0x02,0x02,0x04,0x08}}, {'%',{0x19,0x1A,0x02,0x04,0x08,0x0B,0x13}},
};

static void texte(const char *s, float x, float y, int taille, uint32_t c) {
    for (; *s; s++, x += 6 * taille) {
        for (size_t g = 0; g < sizeof(POLICE) / sizeof(POLICE[0]); g++) {
            if (POLICE[g].c != *s) continue;
            for (int r = 0; r < 7; r++)
                for (int k = 0; k < 5; k++)
                    if (POLICE[g].l[r] & (0x10 >> k))
                        rectangle(x + k * taille, y + r * taille, x + (k + 1) * taille - 0.01f, y + (r + 1) * taille - 0.01f, c);
            break;
        }
    }
}

static float largeur_texte(const char *s, int taille) { return (float)strlen(s) * 6 * taille - taille; }

// ---------------------------------------------------------------- mise en page
#define X0 150.0f
#define X1 1540.0f

typedef struct { float haut, bas, vmax; } Panneau;

static float px_x(int ep, int nb) { return X0 + (float)ep / nb * (X1 - X0); }
static float px_y(const Panneau *p, float v) { return p->bas - v / p->vmax * (p->bas - p->haut); }

static void fond_panneau(const Panneau *p, int nb_ep, const char *titre, float pas_y) {
    char buf[32];
    texte(titre, X0, p->haut - 52, 3, C_TEXTE);
    for (float v = 0; v <= p->vmax + 0.01f; v += pas_y) {            // grille horizontale + graduations
        float y = px_y(p, v);
        ligne(X0, y, X1, y, 1.5f, C_GRILLE, 0);
        snprintf(buf, sizeof buf, "%d", (int)v);
        texte(buf, X0 - 14 - largeur_texte(buf, 3), y - 10, 3, C_TEXTE);
    }
    int pas = nb_ep / 10; pas = (pas / 500) * 500; if (pas < 500) pas = 500;
    for (int e = 0; e <= nb_ep; e += pas) {                            // grille verticale
        ligne(px_x(e, nb_ep), p->haut, px_x(e, nb_ep), p->bas, 1.5f, C_GRILLE, 0);
        snprintf(buf, sizeof buf, "%d", e);
        texte(buf, px_x(e, nb_ep) - largeur_texte(buf, 3) / 2, p->bas + 14, 3, C_TEXTE);
    }
    ligne(X0, p->haut, X0, p->bas, 2.5f, C_AXE, 0);                    // axes
    ligne(X0, p->bas, X1, p->bas, 2.5f, C_AXE, 0);
}

static void serie(const Panneau *p, int nb_ep, const float *val, const float *marge) {
    for (int i = 0; i < nb_pts; i++) {                                 // barres d'erreur
        if (!marge) break;
        float lo = val[i] - marge[i], hi = val[i] + marge[i];
        if (lo < 0) lo = 0;
        if (hi > p->vmax) hi = p->vmax;
        float x = px_x(pts_ep[i], nb_ep);
        ligne(x, px_y(p, lo), x, px_y(p, hi), 3, C_BARRE, 0);
        ligne(x - 7, px_y(p, lo), x + 7, px_y(p, lo), 3, C_BARRE, 0);
        ligne(x - 7, px_y(p, hi), x + 7, px_y(p, hi), 3, C_BARRE, 0);
    }
    for (int i = 1; i < nb_pts; i++)
        ligne(px_x(pts_ep[i - 1], nb_ep), px_y(p, val[i - 1]), px_x(pts_ep[i], nb_ep), px_y(p, val[i]), 4, C_COURBE, 0);
    for (int i = 0; i < nb_pts; i++)
        disque(px_x(pts_ep[i], nb_ep), px_y(p, val[i]), 6, C_COURBE);
}

int courbe_tracer(const char *fichier, int nb_episodes, int episode_meilleur, int parties_eval) {
    if (nb_pts == 0 || nb_episodes <= 0) { fprintf(stderr, "courbe : aucun point a tracer\n"); return 0; }
    tampon = malloc((size_t)LARGEUR * SS * HAUTEUR * SS * sizeof(uint32_t));
    uint32_t *final = malloc((size_t)LARGEUR * HAUTEUR * sizeof(uint32_t));
    if (!tampon || !final) { free(tampon); free(final); return 0; }
    for (size_t i = 0; i < (size_t)LARGEUR * SS * HAUTEUR * SS; i++) tampon[i] = C_FOND;

    Panneau haut = { 110.0f, 500.0f, 100.0f };      // taux de victoire (%)
    Panneau bas  = { 680.0f, 1070.0f, SCORE_MAX };  // score moyen

    float marge[MAX_POINTS];                        // intervalle a 95 % : 1,96 * racine(p(1-p)/n), en points de %
    for (int i = 0; i < nb_pts; i++) {
        float p = pts_taux[i] / 100.0f;
        marge[i] = parties_eval > 0 ? 196.0f * sqrtf(p * (1 - p) / parties_eval) : 0;
    }

    fond_panneau(&haut, nb_episodes, "TAUX DE VICTOIRE (%)", 20);
    fond_panneau(&bas, nb_episodes, "SCORE MOYEN (SUR 500)", 100);

    if (episode_meilleur > 0) {                      // repere du meilleur reseau
        float x = px_x(episode_meilleur, nb_episodes);
        ligne(x, haut.haut, x, haut.bas, 2.5f, C_OR, 8);
        ligne(x, bas.haut, x, bas.bas, 2.5f, C_OR, 8);
        char buf[48];
        snprintf(buf, sizeof buf, "MEILLEUR (EP %d)", episode_meilleur);
        float w = largeur_texte(buf, 3);
        texte(buf, x + w + 20 > X1 ? x - w - 12 : x + 12, haut.haut + 30, 3, C_OR_BORD);
    }

    serie(&haut, nb_episodes, pts_taux, marge);
    serie(&bas, nb_episodes, pts_score, NULL);

    for (int i = 0; i < nb_pts; i++) {               // grosse pastille doree sur le point du meilleur reseau
        if (pts_ep[i] != episode_meilleur) continue;
        float x = px_x(pts_ep[i], nb_episodes);
        disque(x, px_y(&haut, pts_taux[i]), 13, C_OR_BORD); disque(x, px_y(&haut, pts_taux[i]), 10, C_OR);
        disque(x, px_y(&bas, pts_score[i]), 13, C_OR_BORD);  disque(x, px_y(&bas, pts_score[i]), 10, C_OR);
    }

    texte("EPISODE", (X0 + X1) / 2 - largeur_texte("EPISODE", 3) / 2, bas.bas + 60, 3, C_TEXTE);

    for (int y = 0; y < HAUTEUR; y++)                // reduction SSxSS -> anticrenelage
        for (int x = 0; x < LARGEUR; x++) {
            int r = 0, g = 0, b = 0;
            for (int j = 0; j < SS; j++)
                for (int i = 0; i < SS; i++) {
                    uint32_t c = tampon[(size_t)(y * SS + j) * LARGEUR * SS + x * SS + i];
                    r += (c >> 16) & 255; g += (c >> 8) & 255; b += c & 255;
                }
            final[(size_t)y * LARGEUR + x] = ((r / (SS * SS)) << 16) | ((g / (SS * SS)) << 8) | (b / (SS * SS));
        }

    SDL_Surface *surf = SDL_CreateRGBSurfaceFrom(final, LARGEUR, HAUTEUR, 32, LARGEUR * 4, 0x00FF0000, 0x0000FF00, 0x000000FF, 0);
    int ok = surf && IMG_SavePNG(surf, fichier) == 0;
    if (!ok) fprintf(stderr, "courbe : ecriture de %s impossible (%s)\n", fichier, SDL_GetError());
    if (surf) SDL_FreeSurface(surf);
    free(final); free(tampon); tampon = NULL;
    return ok;
}
