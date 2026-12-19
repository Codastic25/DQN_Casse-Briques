/*
 * game.c - Implémentation du moteur de casse-brique.
 * Pas de SDL ici : uniquement de la logique et de la physique.
 */
#include "game.h"
#include <math.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Utilitaires internes                                                */
/* ------------------------------------------------------------------ */

static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* Place la balle au-dessus de la raquette et lance le compte à rebours. */
static void place_ball_on_paddle(Game *g)
{
    g->ball_x = g->paddle_x + PADDLE_W / 2.0f;
    g->ball_y = PADDLE_Y - BALL_RADIUS;
    g->ball_vx = 0.0f;
    g->ball_vy = 0.0f;
    g->serve_timer = SERVE_DELAY;
}

/* Lancement : direction fixe pour le moment (modifiable plus tard). */
static void launch_ball(Game *g)
{
    g->ball_vx = LAUNCH_VX;
    g->ball_vy = LAUNCH_VY;
}

/* Renvoie true si la balle (carré) chevauche le rectangle donné. */
static bool ball_overlaps_rect(const Game *g, float rx, float ry, float rw, float rh)
{
    return g->ball_x + BALL_RADIUS > rx && g->ball_x - BALL_RADIUS < rx + rw &&
           g->ball_y + BALL_RADIUS > ry && g->ball_y - BALL_RADIUS < ry + rh;
}

/* Cherche une brique touchée par la balle. Si trouvée : la détruit,
 * met à jour score/compteurs/résultat et renvoie true. */
static bool hit_brick(Game *g, StepResult *res)
{
    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            if (!g->bricks[r][c]) continue;
            float bx = (float)(BRICK_OFFSET_X + c * BRICK_W);
            float by = (float)(BRICK_OFFSET_Y + r * BRICK_H);
            if (ball_overlaps_rect(g, bx, by, BRICK_W, BRICK_H)) {
                g->bricks[r][c] = false;
                g->bricks_remaining--;
                g->score += POINTS_PER_BRICK;
                res->bricks_destroyed++;
                res->reward += REWARD_BRICK;
                return true;
            }
        }
    }
    return false;
}

/* Rebond sur la raquette : l'angle dépend du point d'impact.
 * Centre -> vertical, bords -> jusqu'à ±MAX_BOUNCE_ANGLE. */
static void bounce_on_paddle(Game *g)
{
    float center = g->paddle_x + PADDLE_W / 2.0f;
    float rel = clampf((g->ball_x - center) / (PADDLE_W / 2.0f), -1.0f, 1.0f);
    float angle = rel * MAX_BOUNCE_ANGLE;
    g->ball_vx =  BALL_SPEED * sinf(angle);
    g->ball_vy = -BALL_SPEED * cosf(angle);
    g->ball_y = PADDLE_Y - BALL_RADIUS;
}

/* Déplacement de la balle + collisions.
 * On traite l'axe X puis l'axe Y séparément : on sait ainsi toujours
 * de quel côté la balle a touché (rebond horizontal ou vertical). */
static void update_ball(Game *g, StepResult *res)
{
    /* ----- Axe X ----- */
    g->ball_x += g->ball_vx;
    if (g->ball_x - BALL_RADIUS < 0) {
        g->ball_x = (float)BALL_RADIUS;
        g->ball_vx = -g->ball_vx;
    } else if (g->ball_x + BALL_RADIUS > FIELD_W) {
        g->ball_x = (float)(FIELD_W - BALL_RADIUS);
        g->ball_vx = -g->ball_vx;
    }
    if (hit_brick(g, res)) {
        g->ball_x -= g->ball_vx;    /* on annule le déplacement */
        g->ball_vx = -g->ball_vx;
    }

    /* ----- Axe Y ----- */
    float prev_bottom = g->ball_y + BALL_RADIUS;
    g->ball_y += g->ball_vy;
    if (g->ball_y - BALL_RADIUS < 0) {
        g->ball_y = (float)BALL_RADIUS;
        g->ball_vy = -g->ball_vy;
    }
    if (hit_brick(g, res)) {
        g->ball_y -= g->ball_vy;
        g->ball_vy = -g->ball_vy;
    }

    /* Raquette : la balle descend et traverse le haut de la raquette. */
    if (g->ball_vy > 0 && prev_bottom <= PADDLE_Y &&
        ball_overlaps_rect(g, g->paddle_x, PADDLE_Y, PADDLE_W, PADDLE_H)) {
        bounce_on_paddle(g);
        g->paddle_bounces++;
    }

    /* Balle perdue : elle est sortie par le bas. */
    if (g->ball_y - BALL_RADIUS > FIELD_H) {
        g->lives--;
        res->life_lost = true;
        if (g->lives <= 0) {
            g->status = GAME_LOST;
            res->reward += REWARD_GAME_OVER;
        } else {
            res->reward += REWARD_LIFE_LOST;
            place_ball_on_paddle(g);
        }
    }

    /* Victoire */
    if (g->bricks_remaining == 0 && g->status == GAME_PLAYING) {
        g->status = GAME_WON;
        res->reward += REWARD_WIN;
    }
}

/* ------------------------------------------------------------------ */
/* Interface publique                                                  */
/* ------------------------------------------------------------------ */

void game_init(Game *g, int max_ticks)
{
    memset(g, 0, sizeof(*g));
    g->paddle_bounces = 0;
    g->paddle_x = (FIELD_W - PADDLE_W) / 2.0f;
    g->lives = START_LIVES;
    g->bricks_remaining = BRICK_TOTAL;
    g->max_ticks = max_ticks;
    g->status = GAME_PLAYING;
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            g->bricks[r][c] = true;
    place_ball_on_paddle(g);
}

StepResult game_step(Game *g, Action action)
{
    StepResult res = {0.0f, false, 0, false};

    if (g->status != GAME_PLAYING) {
        res.done = true;
        return res;
    }
    g->ticks++;

    /* Raquette */
    float centre_avant = g->paddle_x + PADDLE_W / 2.0f;
    if (action == ACTION_LEFT)       g->paddle_x -= PADDLE_SPEED;
    else if (action == ACTION_RIGHT) g->paddle_x += PADDLE_SPEED;
    g->paddle_x = clampf(g->paddle_x, 0.0f, (float)(FIELD_W - PADDLE_W));
    /* Récompense dense : +1 si la raquette se rapproche de la balle qui descend, -1 si elle s'en éloigne */
    if (g->serve_timer == 0 && g->ball_vy > 0.0f) {
        float centre_apres = g->paddle_x + PADDLE_W / 2.0f;
        res.reward += REWARD_SHAPING * (fabsf(g->ball_x - centre_avant) - fabsf(g->ball_x - centre_apres)) / PADDLE_SPEED;
    }

    /* Balle */
    if (g->serve_timer > 0) {
        /* La balle suit la raquette en attendant le lancement. */
        g->ball_x = g->paddle_x + PADDLE_W / 2.0f;
        g->serve_timer--;
        if (g->serve_timer == 0) launch_ball(g);
    } else {
        update_ball(g, &res);
    }

    /* Pénalité de temps si rien ne s'est passé ce tick */
    if (res.bricks_destroyed == 0 && !res.life_lost && g->status == GAME_PLAYING)
        res.reward += REWARD_STEP;

    /* Limite de ticks (épisode trop long) */
    if (g->status == GAME_PLAYING && g->max_ticks > 0 && g->ticks >= g->max_ticks)
        g->status = GAME_TIMEOUT;

    res.done = (g->status != GAME_PLAYING);
    return res;
}

void game_get_state(const Game *g, float out[STATE_SIZE])
{
    out[0] = g->ball_x / FIELD_W;
    out[1] = clampf(g->ball_y / FIELD_H, 0.0f, 1.0f); /* la balle peut sortir par le bas */
    out[2] = g->ball_vx / BALL_SPEED;
    out[3] = g->ball_vy / BALL_SPEED;
    out[4] = (g->paddle_x + PADDLE_W / 2.0f) / FIELD_W;
    out[5] = (float)g->bricks_remaining / BRICK_TOTAL;
    /* écart horizontal balle - centre raquette, dans [-1,1] (remplace le score, redondant avec bricks_remaining) */
    out[6] = clampf((g->ball_x - (g->paddle_x + PADDLE_W / 2.0f)) / (FIELD_W / 2.0f), -1.0f, 1.0f);
    out[7] = (float)g->lives / START_LIVES;
}
