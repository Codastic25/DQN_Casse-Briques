/*
 * render.c - Affichage néon : briques lumineuses, balle avec halo et traînée,
 * raquette qui change de couleur à chaque rebond, vies en cœurs, raquette néon, fenêtre agrandie (mise à l'échelle), fond stylisé qui rougit quand les vies baissent, score/vies dans le titre.
 */
#include "render.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

static void fill_rect(SDL_Renderer *r, int x, int y, int w, int h,
                      Uint8 R, Uint8 G, Uint8 B, Uint8 A)
{
    SDL_Rect rect = {x, y, w, h};
    SDL_SetRenderDrawColor(r, R, G, B, A);
    SDL_RenderFillRect(r, &rect);
}

/* ---- Briques néon ---- */
/* Couleur par rangée (du haut vers le bas) : dégradé cyan -> violet.
   Pour un seul ton, mets la même couleur sur les 5 lignes. */
static const Uint8 NEON_COLORS[BRICK_ROWS][3] = {
    {  0, 230, 255}, { 57, 187, 255}, {115, 145, 255}, {172, 102, 255}, {230,  60, 255}
};

/* Brique néon : remplissage translucide + contour lumineux (cœur clair, halo qui s'estompe). */
static void draw_brick_neon(SDL_Renderer *r, int x, int y, int w, int h, Uint8 R, Uint8 G, Uint8 B)
{
    fill_rect(r, x, y, w, h, R, G, B, 40);                       /* remplissage translucide */

    static const Uint8 alpha[3] = {255, 140, 60};                /* opacité des 3 anneaux, de l'extérieur vers l'intérieur */
    for (int i = 0; i < 3; i++) {
        SDL_Rect rc = {x + i, y + i, w - 2 * i, h - 2 * i};
        if (i == 0)  /* anneau extérieur : cœur du tube, presque blanc */
            SDL_SetRenderDrawColor(r, (Uint8)((R + 255 * 2) / 3), (Uint8)((G + 255 * 2) / 3), (Uint8)((B + 255 * 2) / 3), alpha[i]);
        else         /* anneaux intérieurs : halo de la couleur de la rangée */
            SDL_SetRenderDrawColor(r, R, G, B, alpha[i]);
        SDL_RenderDrawRect(r, &rc);
    }
}

/* ---- Raquette : une couleur différente à chaque rebond de la balle ---- */
/* La 1re couleur (blanc) est celle du début de partie ; ensuite on parcourt le tableau en boucle. */
static const Uint8 PADDLE_COLORS[][3] = {
    {240, 240, 240},   /* blanc   */
    {  0, 230, 255},   /* cyan    */
    {255,  80, 200},   /* rose    */
    {120, 255, 120},   /* vert    */
    {255, 160,  50},   /* orange  */
    {170, 110, 255}    /* violet  */
};
#define PADDLE_NB_COLORS ((int)(sizeof(PADDLE_COLORS) / sizeof(PADDLE_COLORS[0])))

/* ---- Balle néon + traînée ---- */
#define TRAIL_LEN 10                 /* nombre de positions gardées pour la traînée */

static float trail_x[TRAIL_LEN], trail_y[TRAIL_LEN];   /* positions récentes, la plus récente en [0] */
static int   trail_n = 0;                                /* nombre de positions mémorisées */

/* Disque plein : une ligne horizontale par rangée de pixels. */
static void fill_disc(SDL_Renderer *r, float cx, float cy, int rad, Uint8 R, Uint8 G, Uint8 B, Uint8 A)
{
    SDL_SetRenderDrawColor(r, R, G, B, A);
    for (int dy = -rad; dy <= rad; dy++) {
        int dx = (int)sqrtf((float)(rad * rad - dy * dy));
        SDL_RenderDrawLine(r, (int)cx - dx, (int)cy + dy, (int)cx + dx, (int)cy + dy);
    }
}

/* Mémorise la position de la balle (appelé à chaque image). */
static void trail_push(float x, float y)
{
    if (trail_n > 0) {
        float dx = x - trail_x[0], dy = y - trail_y[0];
        float d2 = dx * dx + dy * dy;
        if (d2 < 1.0f) return;                    /* balle immobile (pause...) : rien à ajouter */
        if (d2 > 150.0f * 150.0f) trail_n = 0;    /* saut (nouvelle partie, vitesse très élevée) : on repart de zéro */
    }
    int keep = (trail_n < TRAIL_LEN) ? trail_n : TRAIL_LEN - 1;
    for (int i = keep; i > 0; i--) { trail_x[i] = trail_x[i - 1]; trail_y[i] = trail_y[i - 1]; }
    trail_x[0] = x;
    trail_y[0] = y;
    trail_n = keep + 1;
}

/* Balle : traînée qui s'estompe, halo lumineux, cœur blanc de la taille réelle de la balle. */
static void draw_ball_neon(SDL_Renderer *r, const Game *g)
{
    const Uint8 R = 255, G = 200, B = 60;          /* couleur du halo (jaune-orangé) */

    if (g->serve_timer > 0) trail_n = 0;           /* balle posée sur la raquette : pas de traînée */
    else                    trail_push(g->ball_x, g->ball_y);

    /* Traînée : du plus ancien au plus récent, de plus en plus grand et opaque */
    for (int i = trail_n - 1; i >= 1; i--) {
        float t = 1.0f - (float)i / (float)trail_n;                /* 0 = ancien, 1 = récent */
        int   rad = (int)(BALL_RADIUS * (0.35f + 0.65f * t));
        fill_disc(r, trail_x[i], trail_y[i], rad, R, G, B, (Uint8)(25 + 110 * t));
    }

    /* Halo : trois disques translucides de plus en plus petits */
    fill_disc(r, g->ball_x, g->ball_y, BALL_RADIUS * 2 + 4, R, G, B, 28);
    fill_disc(r, g->ball_x, g->ball_y, BALL_RADIUS + 8,     R, G, B, 55);
    fill_disc(r, g->ball_x, g->ball_y, BALL_RADIUS + 4,     R, G, B, 110);

    /* Cœur : même rayon que la balle réelle */
    fill_disc(r, g->ball_x, g->ball_y, BALL_RADIUS, 255, 255, 255, 255);
}

/* ---- Cœur de vie : petit pixel-art 7 x 6, agrandi par HEART_PIXEL ---- */
#define HEART_PIXEL 3
static void draw_heart(SDL_Renderer *r, int x, int y)
{
    static const char *MOTIF[6] = {
        ".##.##.",
        "#######",
        "#######",
        ".#####.",
        "..###..",
        "...#..."
    };
    for (int row = 0; row < 6; row++)
        for (int col = 0; col < 7; col++)
            if (MOTIF[row][col] == '#')
                fill_rect(r, x + col * HEART_PIXEL, y + row * HEART_PIXEL, HEART_PIXEL, HEART_PIXEL, 255, 70, 105, 255);
    fill_rect(r, x + HEART_PIXEL, y + HEART_PIXEL, HEART_PIXEL, HEART_PIXEL, 255, 190, 205, 255);   /* petit reflet */
}

/* ---- Raquette néon : halo translucide (3 couches de plus en plus larges) + liseré clair ---- */
static void draw_paddle_neon(SDL_Renderer *r, int x, int y, int w, int h, const Uint8 *c)
{
    enum { NB_COUCHES = 6 };
    static const int   GROW[NB_COUCHES]  = { 12, 10, 8, 6, 4, 2 };      /* débordement de chaque couche, en pixels */
    static const Uint8 ALPHA[NB_COUCHES] = { 10, 14, 20, 28, 38, 55 };  /* de la plus large (faible) à la plus proche */
    for (int i = 0; i < NB_COUCHES; i++)
        fill_rect(r, x - GROW[i], y - GROW[i], w + 2 * GROW[i], h + 2 * GROW[i], c[0], c[1], c[2], ALPHA[i]);
    fill_rect(r, x, y, w, h, c[0], c[1], c[2], 255);                    /* corps */
    fill_rect(r, x + 2, y + 2, w - 4, 3, 255, 255, 255, 120);           /* reflet clair en haut */
}

/* ---- Fond ---- */
/* Style : 0 = uni (d'origine), 1 = dégradé, 2 = dégradé + grille, 3 = dégradé + étoiles */
#ifndef BG_STYLE
#define BG_STYLE 3
#endif
#define BG_BAND 4            /* hauteur des bandes du dégradé, en pixels */
#define GRID_STEP 48         /* écart entre les lignes de la grille (960 = 20 x 48, 720 = 15 x 48) */
#define NB_STARS 90

/* Ambiance selon les vies restantes : décalage (R,V,B) ajouté au dégradé, et couleur des étoiles.
 * Index = nombre de vies (0..3). Pour désactiver l'effet : mettre BG_LIFE_EFFECT à 0. */
#ifndef BG_LIFE_EFFECT
#define BG_LIFE_EFFECT 1
#endif
#if BG_LIFE_EFFECT
static const int BG_TINT[4][3]  = { {55, -4, -14}, {50, -4, -14}, {26, 6, -12}, {0, 0, 0} };
static const Uint8 STAR_COL[4][3] = { {255,150,130}, {255,150,130}, {255,205,150}, {200,210,255} };
#endif

static Uint8 clamp8(int v) { return (Uint8)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

/* ---- Visiteur du ciel : une image PNG qui traverse l'écran de temps en temps ---- */
/* L'image doit être dans le dossier d'où l'on lance le jeu (comme meilleur_reseau.bin), PNG avec fond transparent,
 * personnage tourné vers la DROITE. Si elle est introuvable, une petite soucoupe dessinée par le code la remplace. */
#ifndef FLYER_ON
#define FLYER_ON 1
#endif
#ifndef FLYER_IMAGE
#define FLYER_IMAGE "catou1.png"
#endif
#define FLYER_NB          5       /* nombre de visiteurs (chacun a son rythme, sa taille, sa hauteur et son sens) */
#define FLYER_HAUT_MIN   24       /* hauteur affichée du plus petit, en pixels du jeu (960 x 720) */
#define FLYER_HAUT_PAS    5       /* écart de hauteur entre trois tailles (24, 29, 34) */
#ifndef FLYER_TEMPS
#define FLYER_TEMPS() SDL_GetTicks()   /* horloge du décor (remplaçable pour tester) */
#endif

static SDL_Texture *flyer_tex = NULL;
static SDL_Rect     flyer_src;               /* zone utile de l'image (sans les marges transparentes) */

/* Charge l'image et repère automatiquement la zone non transparente. Renvoie sans rien faire si le fichier manque. */
static void flyer_charger(SDL_Renderer *r)
{
    if (IMG_Init(IMG_INIT_PNG) == 0) return;
    SDL_Surface *brut = IMG_Load(FLYER_IMAGE);
    if (!brut) {
        fprintf(stderr, "Image %s introuvable (%s) : soucoupe par defaut\n", FLYER_IMAGE, IMG_GetError());
        return;
    }
    SDL_Surface *img = SDL_ConvertSurfaceFormat(brut, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(brut);
    if (!img) return;

    int x0 = img->w, y0 = img->h, x1 = -1, y1 = -1;
    for (int y = 0; y < img->h; y++) {
        const Uint32 *ligne = (const Uint32 *)((const Uint8 *)img->pixels + y * img->pitch);
        for (int x = 0; x < img->w; x++) {
            if ((ligne[x] >> 24) > 8) {                 /* pixel visible */
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
        }
    }
    if (x1 >= x0 && y1 >= y0) {
        flyer_src = (SDL_Rect){ x0, y0, x1 - x0 + 1, y1 - y0 + 1 };
        flyer_tex = SDL_CreateTextureFromSurface(r, img);
        if (flyer_tex) {
            SDL_SetTextureBlendMode(flyer_tex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureAlphaMod(flyer_tex, 235);      /* très légère transparence : reste dans le décor */
        }
    }
    SDL_FreeSurface(img);
}

/* Dessine le visiteur numéro i (0 .. FLYER_NB-1). Tout est déduit de i et de l'heure : aucun état à mémoriser. */
static void draw_flyer(SDL_Renderer *r, Uint32 t_ms, int i)
{
    Uint32 periode = 8000u + (Uint32)i * 1500u;               /* rythmes différents : 8 s, 9,5 s, 11 s ... */
    Uint32 duree   = 5000u + (Uint32)(i % 3) * 1500u;         /* vitesses différentes : traversée de 5 à 8 s */
    Uint32 t       = t_ms + (Uint32)i * 2300u;                /* décalage pour qu'ils ne partent pas ensemble */
    Uint32 cycle   = t / periode;
    Uint32 local   = t % periode;
    if (local >= duree) return;                               /* pas de visiteur pour l'instant */

    int   haut   = FLYER_HAUT_MIN + (i % 3) * FLYER_HAUT_PAS; /* trois tailles */
    int   larg   = flyer_tex ? haut * flyer_src.w / flyer_src.h : 52;
    float p      = (float)local / duree;                      /* avancement 0 -> 1 */
    int   dir    = ((cycle + (Uint32)i) % 2 == 0) ? 1 : -1;   /* alterne gauche->droite / droite->gauche */
    float marge  = flyer_tex ? (float)larg : 80.0f;           /* il entre et sort complètement de l'écran */
    float trajet = FIELD_W + 2.0f * marge;
    float x      = (dir > 0) ? -marge + p * trajet : FIELD_W + marge - p * trajet;
    float y      = 250.0f + (float)((cycle * 97u + (Uint32)i * 131u) % 380u) + 10.0f * sinf(p * 12.0f + (float)i);

    if (flyer_tex) {
        SDL_Rect dst = { (int)(x - larg / 2.0f), (int)(y - haut / 2.0f), larg, haut };
        SDL_RenderCopyEx(r, flyer_tex, &flyer_src, &dst, 0.0, NULL, dir > 0 ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
        return;
    }
    if (i != 0) return;                                       /* repli : une seule soucoupe */

    /* Repli : petite soucoupe dessinée par le code (aucun fichier nécessaire) */
    for (int i = 14; i >= 1; i--) {
        float tx = x - dir * i * 9.0f;
        float ty = y + 14.0f * (sinf((p - i * 0.004f) * 12.0f) - sinf(p * 12.0f));
        fill_rect(r, (int)tx - 5, (int)ty + 1, 10, 4, 120, 200, 255, (Uint8)(70 - i * 4));
    }
    for (int dy = -7; dy <= 7; dy++) {
        int dx = (int)(26.0f * sqrtf(1.0f - (dy * dy) / 64.0f));
        fill_rect(r, (int)x - dx, (int)y + dy, 2 * dx, 1, 90, 110, 200, 150);
    }
    fill_disc(r, x, y - 6.0f, 9, 150, 230, 255, 110);
    int blink = (int)(t_ms / 250) % 3;
    for (int i = -1; i <= 1; i++)
        fill_rect(r, (int)x + i * 12 - 2, (int)y + 1, 4, 3, 255, 230, 120, (i + 1 == blink) ? 255 : 110);
}

static void draw_background(SDL_Renderer *r, int lives)
{
    if (lives < 0) lives = 0;
    if (lives > 3) lives = 3;
#if BG_LIFE_EFFECT
    const int *tn = BG_TINT[lives];
    const Uint8 *sc = STAR_COL[lives];
    /* Dernière vie : le rouge pulse doucement (environ 1 battement par seconde) */
    int pulse = (lives == 1) ? (int)(12.0f * sinf(SDL_GetTicks() * 0.0063f)) : 0;
#else
    static const int tn[3] = {0, 0, 0};
    static const Uint8 sc[3] = {200, 210, 255};
    int pulse = 0;
#endif
#if BG_STYLE == 0
    SDL_SetRenderDrawColor(r, 20, 20, 30, 255);
    SDL_RenderClear(r);
#else
    /* Dégradé vertical : bleu nuit en haut, violet sombre en bas (reste sombre pour faire ressortir le néon) */
    SDL_SetRenderDrawColor(r, clamp8(8 + tn[0] + pulse), clamp8(8 + tn[1]), clamp8(22 + tn[2]), 255);
    SDL_RenderClear(r);
    for (int y = 0; y < FIELD_H; y += BG_BAND) {
        float t = (float)y / (float)FIELD_H;
        fill_rect(r, 0, y, FIELD_W, BG_BAND,
                  clamp8((int)(8 + 32 * t) + tn[0] + pulse),
                  clamp8((int)(8 + 4 * t)  + tn[1]),
                  clamp8((int)(22 + 38 * t) + tn[2]), 255);
    }
#endif

#if BG_STYLE == 2
    /* Grille discrète : lignes violettes très transparentes */
    for (int x = 0; x <= FIELD_W; x += GRID_STEP)
        fill_rect(r, x, 0, 1, FIELD_H, 130, 100, 255, 26);
    for (int y = 0; y <= FIELD_H; y += GRID_STEP)
        fill_rect(r, 0, y, FIELD_W, 1, 130, 100, 255, 26);
#endif

#if BG_STYLE == 3
    /* Étoiles : positions fixes, générées une seule fois (même ciel à chaque lancement) */
    static int  sx[NB_STARS], sy[NB_STARS], ss[NB_STARS], sa[NB_STARS];
    static bool pret = false;
    if (!pret) {
        unsigned int seed = 12345u;
        for (int i = 0; i < NB_STARS; i++) {
            seed = seed * 1103515245u + 12345u; sx[i] = (int)((seed >> 8) % FIELD_W);
            seed = seed * 1103515245u + 12345u; sy[i] = (int)((seed >> 8) % FIELD_H);
            seed = seed * 1103515245u + 12345u; ss[i] = 1 + (int)((seed >> 8) % 2);          /* taille : 1 ou 2 px */
            seed = seed * 1103515245u + 12345u; sa[i] = 50 + (int)((seed >> 8) % 90);       /* opacité : 50 à 139 */
        }
        pret = true;
    }
    for (int i = 0; i < NB_STARS; i++)
        fill_rect(r, sx[i], sy[i], ss[i], ss[i], sc[0], sc[1], sc[2], (Uint8)sa[i]);
#if FLYER_ON
    for (int i = 0; i < FLYER_NB; i++)
        draw_flyer(r, FLYER_TEMPS(), i);
#endif
#endif
}

/* ------------------------------------------------------------------ HUD (score, briques, aide) */
/* Petite police "pixel" 5 x 7 (majuscules, chiffres, quelques signes) : une ligne = 5 bits. */
typedef struct { char c; Uint8 l[7]; } Glyphe;
static const Glyphe POLICE[] = {
    {'0',{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}}, {'1',{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
    {'2',{0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}}, {'3',{0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}},
    {'4',{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}}, {'5',{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
    {'6',{0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}}, {'7',{0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
    {'8',{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}}, {'9',{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
    {'A',{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'B',{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
    {'C',{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}}, {'D',{0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}},
    {'E',{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}}, {'I',{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
    {'J',{0x07,0x02,0x02,0x02,0x02,0x12,0x0C}}, {'L',{0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
    {'M',{0x11,0x1B,0x15,0x15,0x11,0x11,0x11}}, {'N',{0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
    {'O',{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'P',{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
    {'Q',{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}}, {'R',{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
    {'S',{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}}, {'T',{0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
    {'U',{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'V',{0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
    {'!',{0x04,0x04,0x04,0x04,0x04,0x00,0x04}}, {':',{0x00,0x04,0x00,0x00,0x00,0x04,0x00}},
};

static int largeur_texte(const char *s, int t) { return (int)strlen(s) * 6 * t - t; }

/* Texte néon : un halo léger derrière, puis le texte plein. 't' = taille d'un "pixel" de la police. */
static void draw_texte(SDL_Renderer *r, const char *s, int x, int y, int t,
                       Uint8 R, Uint8 G, Uint8 B, Uint8 A)
{
    for (int passe = 0; passe < 2; passe++) {
        int cx = x;
        for (const char *p = s; *p; p++, cx += 6 * t) {
            for (size_t g = 0; g < sizeof(POLICE) / sizeof(POLICE[0]); g++) {
                if (POLICE[g].c != *p) continue;
                for (int ly = 0; ly < 7; ly++)
                    for (int lx = 0; lx < 5; lx++) {
                        if (!(POLICE[g].l[ly] & (0x10 >> lx))) continue;
                        if (passe == 0) fill_rect(r, cx + lx * t - 1, y + ly * t - 1, t + 2, t + 2, R, G, B, (Uint8)(A / 5));
                        else            fill_rect(r, cx + lx * t, y + ly * t, t, t, R, G, B, A);
                    }
                break;
            }
        }
    }
}

static void draw_hud(SDL_Renderer *r, const Game *g, bool paused)
{
    char buf[32];
    const int MARGE = 30;

    /* Score à gauche, façon borne d'arcade : libellé en petit, valeur sur 6 chiffres */
    draw_texte(r, "SCORE", MARGE, 10, 2, 150, 160, 205, 255);
    snprintf(buf, sizeof buf, "%06d", g->score);
    draw_texte(r, buf, MARGE, 28, 4, 90, 230, 255, 255);

    /* Briques restantes à droite (aligné à droite) */
    snprintf(buf, sizeof buf, "%d", g->bricks_remaining);
    draw_texte(r, "BRIQUES", FIELD_W - MARGE - largeur_texte("BRIQUES", 2), 10, 2, 150, 160, 205, 255);
    draw_texte(r, buf, FIELD_W - MARGE - largeur_texte(buf, 4), 28, 4, 255, 120, 225, 255);

    /* Rappel des touches, discret, en bas à droite */
    const char *aide = "P : PAUSE   R : REJOUER";
    draw_texte(r, aide, FIELD_W - MARGE - largeur_texte(aide, 2), FIELD_H - 26, 2, 150, 160, 205, 150);

    /* Message central : pause ou fin de partie (le sous-titre clignote) */
    const char *titre = NULL, *sous = "R : REJOUER";
    Uint8 cr = 255, cg = 255, cb = 255;
    if (g->status == GAME_WON)          { titre = "VICTOIRE !"; cr = 110; cg = 255; cb = 140; }
    else if (g->status == GAME_LOST)    { titre = "PERDU";      cr = 255; cg = 90;  cb = 90;  }
    else if (g->status == GAME_TIMEOUT) { titre = "TEMPS ECOULE"; cr = 255; cg = 90; cb = 90; }
    else if (paused)                    { titre = "PAUSE"; sous = "P : REPRENDRE"; }
    if (titre) {
        draw_texte(r, titre, (FIELD_W - largeur_texte(titre, 8)) / 2, FIELD_H / 2 - 50, 8, cr, cg, cb, 255);
        if ((SDL_GetTicks() / 500) % 2 == 0)
            draw_texte(r, sous, (FIELD_W - largeur_texte(sous, 3)) / 2, FIELD_H / 2 + 30, 3, 230, 230, 240, 255);
    }
}

/* Taille de la fenêtre = FIELD_W x FIELD_H multipliés par ce facteur (1.0 = taille d'origine).
 * Le jeu reste calculé en 960 x 720 : seul l'affichage est agrandi. */
#ifndef WINDOW_SCALE
#define WINDOW_SCALE 1.25f
#endif

/* Le jeu est dessiné en 960 x 720 dans cette texture, puis agrandie d'un bloc à la taille de la fenêtre
 * (évite les rayures que donnerait un dessin direct à une échelle non entière). */
static SDL_Texture *scene = NULL;

bool render_init(Display *d)
{
    d->window = SDL_CreateWindow("Casse-Brique", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                 (int)(FIELD_W * WINDOW_SCALE), (int)(FIELD_H * WINDOW_SCALE),
                                 SDL_WINDOW_RESIZABLE);
    if (!d->window) return false;
    d->renderer = SDL_CreateRenderer(d->window, -1, SDL_RENDERER_ACCELERATED);
    if (!d->renderer)   /* repli sur le rendu logiciel */
        d->renderer = SDL_CreateRenderer(d->window, -1, SDL_RENDERER_SOFTWARE);
    if (!d->renderer) return false;
    SDL_SetRenderDrawBlendMode(d->renderer, SDL_BLENDMODE_BLEND);
    /* Toutes les coordonnées de dessin restent en 960 x 720 ; SDL les met à l'échelle de la fenêtre
     * (et garde les proportions, avec des bandes noires si la fenêtre est redimensionnée). */
    SDL_RenderSetLogicalSize(d->renderer, FIELD_W, FIELD_H);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");        /* agrandissement lissé */
    scene = SDL_CreateTexture(d->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, FIELD_W, FIELD_H);
    if (!scene) fprintf(stderr, "Texture de scene indisponible (%s) : affichage direct\n", SDL_GetError());
#if FLYER_ON
    flyer_charger(d->renderer);
#endif
    return true;
}

void render_draw(Display *d, const Game *g, bool paused)
{
    SDL_Renderer *r = d->renderer;

    if (scene) SDL_SetRenderTarget(r, scene);      /* on dessine dans la texture 960 x 720 */

    /* Fond */
    draw_background(r, g->lives);

    /* Briques (1 px d'écart visuel, la collision utilise la cellule entière) */
    for (int row = 0; row < BRICK_ROWS; row++) {
        for (int col = 0; col < BRICK_COLS; col++) {
            if (!g->bricks[row][col]) continue;
            draw_brick_neon(r, BRICK_OFFSET_X + col * BRICK_W + 1,
                   BRICK_OFFSET_Y + row * BRICK_H + 1,
                   BRICK_W - 2, BRICK_H - 2,
                   NEON_COLORS[row][0], NEON_COLORS[row][1], NEON_COLORS[row][2]);
        }
    }

    /* Raquette */
    const Uint8 *pc = PADDLE_COLORS[g->paddle_bounces % PADDLE_NB_COLORS];   /* couleur selon le nombre de rebonds */
    draw_paddle_neon(r, (int)g->paddle_x, PADDLE_Y, PADDLE_W, PADDLE_H, pc);

    /* Balle */
    draw_ball_neon(r, g);

    /* Vies : un cœur par vie restante, en bas à gauche */
    for (int i = 0; i < g->lives; i++)
        draw_heart(r, 10 + i * 28, FIELD_H - 28);

    /* Voile coloré en fin de partie / pause */
    if (g->status == GAME_WON)
        fill_rect(r, 0, 0, FIELD_W, FIELD_H, 60, 220, 90, 70);
    else if (g->status == GAME_LOST || g->status == GAME_TIMEOUT)
        fill_rect(r, 0, 0, FIELD_W, FIELD_H, 220, 60, 60, 70);
    else if (paused)
        fill_rect(r, 0, 0, FIELD_W, FIELD_H, 0, 0, 0, 120);

    draw_hud(r, g, paused);                        /* score, briques restantes, aide, messages */

    if (scene) {                                   /* puis on l'affiche agrandie dans la fenêtre */
        SDL_SetRenderTarget(r, NULL);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        SDL_RenderCopy(r, scene, NULL, NULL);
    }

    SDL_RenderPresent(r);
}

void render_destroy(Display *d)
{
    if (flyer_tex)   { SDL_DestroyTexture(flyer_tex); flyer_tex = NULL; }
    if (scene)       { SDL_DestroyTexture(scene); scene = NULL; }
    IMG_Quit();
    if (d->renderer) SDL_DestroyRenderer(d->renderer);
    if (d->window)   SDL_DestroyWindow(d->window);
    d->renderer = NULL;
    d->window = NULL;
}
