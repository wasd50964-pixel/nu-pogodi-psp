#ifndef GAME_H
#define GAME_H

#include "common.h"

enum {
    ST_TITLE = 0,
    ST_PLAY,
    ST_PAUSE,
    ST_OVER
};

typedef struct {
    int active;
    float x, y, vx, vy;
    float life, max_life;
    float size;
    u32 color;
    float gravity;
    int kind; /* 0 circle, 1 shard (square), 2 dust */
} Particle;

typedef struct {
    int active;
    float x, y;
    float t, dur;
    char text[24];
    float scale;
    u32 color;
} Popup;

typedef struct {
    int active;
    float x;
    float t;
} Splat;

typedef struct {
    int active;
    float x, y, vy;
    int golden;
    int resolved;
} Egg;

typedef struct {
    int state;
    float t;
    int score, best, lives;
    float diff;

    /* wolf */
    float wolf_x, wolf_vx, wolf_leg, catch_pop;
    float dust_t;

    /* chicken */
    float chick_x, chick_hop_p, chick_hop_from, chick_hop_to, chick_hop_wait;
    float chick_lay_t, chick_lay_anim;

    /* eggs */
    Egg eggs[8];

    /* fx */
    Particle parts[160];
    Popup pops[8];
    Splat splats[8];

    float shake;
    float over_timer;
} Game;

extern Game g;

void game_init(void);
void game_update(u32 pressed, u32 held, float analog_x, float dt);
void game_draw(void);

#endif
