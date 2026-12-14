#ifndef RENDER_H
#define RENDER_H

#include "common.h"

void render_init(void);
void render_frame_begin(void);
void render_frame_end(void);

/* Global pixel offset applied to every primitive (used for screen shake). */
void render_set_offset(float x, float y);

void r_rect(float x, float y, float w, float h, u32 color);
void r_rect_grad(float x, float y, float w, float h, u32 top, u32 bottom);
void r_circle(float cx, float cy, float r, u32 color, int segs);
void r_ellipse(float cx, float cy, float rx, float ry, u32 color, int segs);
void r_round_rect(float x, float y, float w, float h, float radius, u32 color);
void r_line(float x0, float y0, float x1, float y1, float thickness, u32 color);
void r_triangle(float x0, float y0, float x1, float y1, float x2, float y2, u32 color);

void r_text(const char *text, float x, float y, float scale, u32 color);
float r_text_width(const char *text, float scale);
void r_text_center(const char *text, float cx, float y, float scale, u32 color);

/* TEMPORARY: atlas texture diagnostics. */
void r_debug_atlas(void);
int r_debug_find(u32 cp);

#endif
