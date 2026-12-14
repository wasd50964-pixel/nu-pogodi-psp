#ifndef DRAW_H
#define DRAW_H

#include "common.h"

void draw_background(float t);
void draw_lanes(void);
void draw_rail(void);
void draw_chicken(float cx, float cy, float squash, float flap, int blink);
void draw_wolf(float cx, float feet_y, float leg_phase, float basket_pop, float face_dir, int blink);
void draw_egg(float x, float y, int golden, float t);
void draw_particles(void);
void draw_splats(void);
void draw_popups(void);
void draw_hud(void);
void draw_title(void);
void draw_gameover(void);
void draw_pause(void);

#endif
