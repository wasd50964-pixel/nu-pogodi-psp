#include "draw.h"
#include "render.h"
#include "game.h"

#include <stdio.h>

/* ---- palette ---------------------------------------------------------- */
#define C_SKY_TOP    RGBA(79, 195, 247, 255)
#define C_SKY_BOT    RGBA(224, 247, 250, 255)
#define C_SUN        RGBA(255, 213, 79, 255)
#define C_CLOUD      RGBA(255, 255, 255, 255)
#define C_HILL       RGBA(165, 214, 167, 255)
#define C_HILL2      RGBA(129, 199, 132, 255)
#define C_GRASS_TOP  RGBA(139, 195, 74, 255)
#define C_GRASS_BOT  RGBA(85, 139, 47, 255)
#define C_GRASS_LINE RGBA(174, 213, 129, 255)
#define C_WOOD       RGBA(141, 110, 99, 255)
#define C_WOOD_DARK  RGBA(109, 76, 65, 255)
#define C_WOOD_LIGHT RGBA(188, 170, 164, 255)
#define C_FENCE      RGBA(215, 204, 200, 185)
#define C_FENCE_POST RGBA(188, 170, 164, 205)
#define C_LANE       RGBA(255, 255, 255, 26)
#define C_WHITE      RGBA(255, 255, 255, 255)
#define C_YELLOW     RGBA(255, 213, 79, 255)
#define C_ORANGE     RGBA(251, 140, 0, 255)
#define C_RED        RGBA(229, 57, 53, 255)
#define C_PANEL      RGBA(38, 50, 56, 235)
#define C_GOLD       RGBA(255, 193, 7, 255)
#define C_TEXT_DIM   RGBA(176, 190, 197, 255)
#define C_TEXT_DIM2  RGBA(144, 164, 174, 255)
#define C_FUR        RGBA(144, 164, 174, 255)
#define C_FUR_DARK   RGBA(120, 144, 156, 255)
#define C_FUR_LIGHT  RGBA(207, 216, 220, 255)
#define C_INK        RGBA(38, 50, 56, 255)
#define C_BEAK       RGBA(251, 140, 0, 255)

static int blink_now(float t, float phase, float period)
{
    float v = fmodf(t + phase, period);
    if (v < 0.0f)
        v += period;
    return v < 0.11f;
}

/* ---- background ------------------------------------------------------- */

static void cloud(float cx, float cy, float s)
{
    r_ellipse(cx - 26.0f * s, cy + 4.0f * s, 24.0f * s, 10.0f * s, C_CLOUD, 14);
    r_ellipse(cx + 22.0f * s, cy + 5.0f * s, 22.0f * s, 9.0f * s, C_CLOUD, 14);
    r_ellipse(cx, cy, 30.0f * s, 15.0f * s, C_CLOUD, 16);
    r_rect(cx - 30.0f * s, cy + 5.0f * s, 60.0f * s, 10.0f * s, C_CLOUD);
}

void draw_background(float t)
{
    /* sky */
    r_rect_grad(0.0f, 0.0f, (float)SCR_W, 214.0f, C_SKY_TOP, C_SKY_BOT);

    /* sun with soft glow */
    r_circle(398.0f, 54.0f, 46.0f, RGBA(255, 245, 157, 22), 22);
    r_circle(398.0f, 54.0f, 36.0f, RGBA(255, 245, 157, 38), 22);
    r_circle(398.0f, 54.0f, 27.0f, C_SUN, 24);
    r_circle(396.0f, 52.0f, 18.0f, RGBA(255, 241, 118, 90), 18);

    /* drifting clouds (wrap around the screen) */
    cloud(fmodf(t * 7.0f, 620.0f) - 70.0f, 46.0f, 1.0f);
    cloud(fmodf(t * 11.0f + 260.0f, 620.0f) - 70.0f, 74.0f, 0.7f);
    cloud(fmodf(t * 5.0f + 430.0f, 620.0f) - 70.0f, 34.0f, 1.15f);

    /* distant hills */
    r_ellipse(90.0f, 232.0f, 190.0f, 70.0f, C_HILL, 26);
    r_ellipse(390.0f, 236.0f, 210.0f, 78.0f, C_HILL2, 26);

    /* grass */
    r_rect_grad(0.0f, 210.0f, (float)SCR_W, 62.0f, C_GRASS_TOP, C_GRASS_BOT);
    r_rect(0.0f, 208.0f, (float)SCR_W, 3.0f, C_GRASS_LINE);

    /* picket fence behind the wolf */
    r_rect(0.0f, 224.0f, (float)SCR_W, 6.0f, C_FENCE);
    r_rect(0.0f, 238.0f, (float)SCR_W, 6.0f, C_FENCE);
    for (int i = 0; i < 8; i++) {
        float px = 14.0f + (float)i * 64.0f;
        r_rect(px, 218.0f, 8.0f, 30.0f, C_FENCE_POST);
        r_round_rect(px - 2.0f, 214.0f, 12.0f, 6.0f, 2.5f, C_FENCE_POST);
    }
}

void draw_lanes(void)
{
    static const float lanes[4] = { 90.0f, 190.0f, 290.0f, 390.0f };
    for (int i = 0; i < 4; i++)
        r_round_rect(lanes[i] - 21.0f, 88.0f, 42.0f, 122.0f, 12.0f, C_LANE);
}

void draw_rail(void)
{
    r_round_rect(24.0f, 96.0f, 432.0f, 7.0f, 3.0f, C_WOOD);
    r_rect(30.0f, 97.0f, 420.0f, 2.0f, C_WOOD_LIGHT);
    r_circle(24.0f, 99.5f, 4.5f, C_WOOD_DARK, 10);
    r_circle(456.0f, 99.5f, 4.5f, C_WOOD_DARK, 10);
}

/* ---- chicken ---------------------------------------------------------- */

void draw_chicken(float cx, float cy, float squash, float flap, int blink)
{
    float feet = cy + 19.0f;

    /* legs */
    r_line(cx - 7.0f, cy + 12.0f, cx - 7.0f, feet, 3.0f, C_BEAK);
    r_line(cx + 7.0f, cy + 12.0f, cx + 7.0f, feet, 3.0f, C_BEAK);
    r_line(cx - 7.0f, feet, cx - 11.0f, feet + 2.0f, 2.0f, C_BEAK);
    r_line(cx - 7.0f, feet, cx - 4.0f, feet + 2.0f, 2.0f, C_BEAK);
    r_line(cx + 7.0f, feet, cx + 4.0f, feet + 2.0f, 2.0f, C_BEAK);
    r_line(cx + 7.0f, feet, cx + 11.0f, feet + 2.0f, 2.0f, C_BEAK);

    /* wings */
    float wy = cy + 2.0f - flap * 3.0f;
    r_ellipse(cx - 15.0f - flap * 5.0f, wy, 7.0f, 11.0f, RGBA(238, 238, 238, 255), 14);
    r_ellipse(cx + 15.0f + flap * 5.0f, wy, 7.0f, 11.0f, RGBA(238, 238, 238, 255), 14);

    /* body + head */
    r_ellipse(cx, cy, 19.0f, 16.0f * squash, C_WHITE, 22);
    r_ellipse(cx + 2.0f, cy + 3.0f, 12.0f, 10.0f * squash, RGBA(245, 245, 245, 255), 16);
    r_circle(cx, cy - 9.0f, 10.0f, C_WHITE, 18);

    /* comb */
    r_circle(cx - 5.0f, cy - 21.0f, 3.2f, C_RED, 10);
    r_circle(cx, cy - 24.0f, 3.6f, C_RED, 10);
    r_circle(cx + 5.0f, cy - 21.0f, 3.2f, C_RED, 10);

    /* beak + wattle */
    r_triangle(cx - 4.0f, cy - 7.0f, cx + 4.0f, cy - 7.0f, cx, cy - 1.0f, C_BEAK);
    r_ellipse(cx, cy - 1.5f, 2.5f, 3.5f, C_RED, 10);

    /* cheeks */
    r_circle(cx - 9.0f, cy - 6.0f, 2.6f, RGBA(255, 138, 128, 110), 10);
    r_circle(cx + 9.0f, cy - 6.0f, 2.6f, RGBA(255, 138, 128, 110), 10);

    /* eyes */
    if (blink) {
        r_line(cx - 8.0f, cy - 12.0f, cx - 3.0f, cy - 12.0f, 1.6f, C_INK);
        r_line(cx + 3.0f, cy - 12.0f, cx + 8.0f, cy - 12.0f, 1.6f, C_INK);
    } else {
        r_circle(cx - 5.5f, cy - 12.0f, 1.9f, C_INK, 8);
        r_circle(cx + 5.5f, cy - 12.0f, 1.9f, C_INK, 8);
    }
}

/* ---- wolf ------------------------------------------------------------- */

void draw_wolf(float cx, float feet_y, float leg_phase, float basket_pop, float face_dir, int blink)
{
    float b = basket_pop * 8.0f;

    /* shadow */
    r_ellipse(cx, feet_y + 1.0f, 30.0f, 6.0f, RGBA(0, 0, 0, 60), 14);

    /* tail (behind body) */
    r_ellipse(cx + 27.0f, feet_y - 40.0f + sinf(leg_phase * 0.7f) * 2.0f, 9.0f, 13.0f, C_FUR_DARK, 12);

    /* legs + feet */
    r_rect(cx - 13.0f, feet_y - 27.0f, 10.0f, 26.0f, C_FUR_DARK);
    r_rect(cx + 3.0f, feet_y - 27.0f, 10.0f, 26.0f, C_FUR_DARK);
    r_ellipse(cx - 8.0f, feet_y - 2.0f, 9.0f, 4.0f, RGBA(84, 110, 122, 255), 10);
    r_ellipse(cx + 8.0f, feet_y - 2.0f, 9.0f, 4.0f, RGBA(84, 110, 122, 255), 10);

    /* body */
    r_ellipse(cx, feet_y - 44.0f, 23.0f, 29.0f, C_FUR, 20);
    r_ellipse(cx, feet_y - 38.0f, 14.0f, 19.0f, C_FUR_LIGHT, 16);

    /* arms */
    r_ellipse(cx - 21.0f, feet_y - 54.0f, 6.0f, 14.0f, C_FUR_DARK, 12);
    r_ellipse(cx + 21.0f, feet_y - 54.0f, 6.0f, 14.0f, C_FUR_DARK, 12);

    /* ears (behind head) */
    r_triangle(cx - 16.0f, feet_y - 93.0f, cx - 30.0f, feet_y - 115.0f, cx - 2.0f, feet_y - 99.0f, C_FUR);
    r_triangle(cx + 16.0f, feet_y - 93.0f, cx + 30.0f, feet_y - 115.0f, cx + 2.0f, feet_y - 99.0f, C_FUR);
    r_triangle(cx - 16.0f, feet_y - 95.0f, cx - 25.0f, feet_y - 110.0f, cx - 7.0f, feet_y - 99.0f, C_FUR_DARK);
    r_triangle(cx + 16.0f, feet_y - 95.0f, cx + 25.0f, feet_y - 110.0f, cx + 7.0f, feet_y - 99.0f, C_FUR_DARK);

    /* head */
    r_circle(cx, feet_y - 77.0f, 23.0f, C_FUR, 22);

    /* muzzle, nose, mouth */
    r_ellipse(cx, feet_y - 69.0f, 13.0f, 9.0f, C_FUR_LIGHT, 16);
    r_ellipse(cx, feet_y - 73.0f, 5.0f, 4.0f, RGBA(55, 71, 79, 255), 12);
    r_line(cx - 4.0f, feet_y - 64.0f, cx, feet_y - 62.0f, 1.4f, RGBA(96, 125, 139, 255));
    r_line(cx + 4.0f, feet_y - 64.0f, cx, feet_y - 62.0f, 1.4f, RGBA(96, 125, 139, 255));

    /* eyebrows */
    r_line(cx - 15.0f, feet_y - 92.0f, cx - 4.0f, feet_y - 95.0f, 2.0f, RGBA(96, 125, 139, 255));
    r_line(cx + 15.0f, feet_y - 92.0f, cx + 4.0f, feet_y - 95.0f, 2.0f, RGBA(96, 125, 139, 255));

    /* eyes */
    if (blink) {
        r_line(cx - 12.0f, feet_y - 84.0f, cx - 6.0f, feet_y - 84.0f, 1.6f, C_INK);
        r_line(cx + 6.0f, feet_y - 84.0f, cx + 12.0f, feet_y - 84.0f, 1.6f, C_INK);
    } else {
        r_ellipse(cx - 9.0f, feet_y - 84.0f, 5.5f, 6.5f, C_WHITE, 12);
        r_ellipse(cx + 9.0f, feet_y - 84.0f, 5.5f, 6.5f, C_WHITE, 12);
        r_circle(cx - 9.0f + face_dir * 2.0f, feet_y - 83.0f, 2.6f, C_INK, 8);
        r_circle(cx + 9.0f + face_dir * 2.0f, feet_y - 83.0f, 2.6f, C_INK, 8);
    }

    /* basket */
    r_round_rect(cx - 28.0f, feet_y - 49.0f - b, 56.0f, 7.0f, 3.0f, C_WOOD_DARK);
    r_round_rect(cx - 25.0f, feet_y - 44.0f - b, 50.0f, 17.0f, 6.0f, RGBA(161, 136, 127, 255));
    r_line(cx - 12.0f, feet_y - 42.0f - b, cx - 12.0f, feet_y - 29.0f - b, 2.0f, RGBA(109, 76, 65, 120));
    r_line(cx, feet_y - 42.0f - b, cx, feet_y - 29.0f - b, 2.0f, RGBA(109, 76, 65, 120));
    r_line(cx + 12.0f, feet_y - 42.0f - b, cx + 12.0f, feet_y - 29.0f - b, 2.0f, RGBA(109, 76, 65, 120));
    r_line(cx - 25.0f, feet_y - 37.0f - b, cx + 25.0f, feet_y - 37.0f - b, 2.0f, RGBA(109, 76, 65, 110));
}

/* ---- eggs ------------------------------------------------------------- */

void draw_egg(float x, float y, int golden, float t)
{
    if (golden) {
        r_ellipse(x, y, 14.0f, 17.0f, RGBA(255, 235, 59, 45), 16);
        r_ellipse(x, y, 9.5f, 12.5f, C_GOLD, 16);
        r_ellipse(x + 2.5f, y + 3.0f, 5.5f, 8.0f, RGBA(255, 160, 0, 120), 12);
        r_ellipse(x - 3.0f, y - 5.0f, 3.0f, 4.5f, RGBA(255, 249, 196, 230), 10);

        float p = 0.5f + 0.5f * sinf(t * 9.0f);
        u32 sa = (u32)(70.0f + 150.0f * p);
        r_line(x - 9.0f, y - 9.0f, x - 3.0f, y - 9.0f, 1.4f, RGBA(255, 255, 255, sa));
        r_line(x - 6.0f, y - 12.0f, x - 6.0f, y - 6.0f, 1.4f, RGBA(255, 255, 255, sa));
    } else {
        r_ellipse(x, y, 9.5f, 12.5f, RGBA(255, 253, 231, 255), 16);
        r_ellipse(x + 2.5f, y + 3.0f, 5.5f, 8.0f, RGBA(255, 224, 130, 140), 12);
        r_ellipse(x - 3.0f, y - 5.0f, 3.0f, 4.5f, RGBA(255, 255, 255, 230), 10);
    }
}

/* ---- particles / decals / popups -------------------------------------- */

void draw_particles(void)
{
    for (int i = 0; i < 160; i++) {
        Particle *p = &g.parts[i];
        if (!p->active)
            continue;

        float k = clampf(p->life / p->max_life, 0.0f, 1.0f);
        u32 a = (u32)(((p->color >> 24) & 0xFF) * k);
        u32 c = (p->color & 0x00FFFFFF) | (a << 24);

        if (p->kind == 1) {
            r_rect(p->x - p->size * 0.5f, p->y - p->size * 0.5f, p->size, p->size, c);
        } else {
            r_circle(p->x, p->y, p->size * k + 0.5f, c, p->kind == 2 ? 8 : 10);
        }
    }
}

void draw_splats(void)
{
    for (int i = 0; i < 8; i++) {
        Splat *s = &g.splats[i];
        if (!s->active)
            continue;

        float a = clampf(s->t / 2.0f, 0.0f, 1.0f);
        u32 yolk = RGBA(255, 179, 0, (u32)(200.0f * a));
        u32 white = RGBA(255, 253, 231, (u32)(180.0f * a));

        r_ellipse(s->x, 243.0f, 16.0f, 4.5f, yolk, 14);
        r_ellipse(s->x - 10.0f, 244.0f, 4.5f, 2.5f, white, 10);
        r_ellipse(s->x + 8.0f, 244.5f, 3.5f, 2.0f, white, 10);
        r_ellipse(s->x + 2.0f, 241.5f, 2.5f, 1.5f, white, 8);
    }
}

void draw_popups(void)
{
    for (int i = 0; i < 8; i++) {
        Popup *p = &g.pops[i];
        if (!p->active)
            continue;

        float k = clampf(1.0f - p->t / p->dur, 0.0f, 1.0f);
        u32 a = (u32)(((p->color >> 24) & 0xFF) * k);
        u32 c = (p->color & 0x00FFFFFF) | (a << 24);
        r_text_center(p->text, p->x, p->y, p->scale, c);
    }
}

/* ---- HUD -------------------------------------------------------------- */

static void draw_life_icon(float x, float y, int alive)
{
    if (alive) {
        r_ellipse(x, y, 5.5f, 7.5f, C_WHITE, 12);
        r_ellipse(x - 1.5f, y - 2.5f, 1.8f, 2.5f, RGBA(224, 224, 224, 255), 8);
    } else {
        r_ellipse(x, y, 5.5f, 7.5f, RGBA(255, 255, 255, 55), 12);
        r_line(x - 4.0f, y - 6.0f, x + 2.0f, y, 1.4f, RGBA(0, 0, 0, 130));
        r_line(x + 2.0f, y, x - 2.0f, y + 6.0f, 1.4f, RGBA(0, 0, 0, 130));
    }
}

void draw_hud(void)
{
    char buf[32];

    r_round_rect(6.0f, 6.0f, 142.0f, 26.0f, 10.0f, RGBA(0, 0, 0, 55));
    r_round_rect(332.0f, 6.0f, 142.0f, 26.0f, 10.0f, RGBA(0, 0, 0, 55));
    r_round_rect(206.0f, 6.0f, 68.0f, 26.0f, 10.0f, RGBA(0, 0, 0, 55));

    snprintf(buf, sizeof(buf), "СЧЁТ %d", g.score);
    r_text(buf, 15.0f, 12.0f, 0.5f, RGBA(0, 0, 0, 120));
    r_text(buf, 14.0f, 11.0f, 0.5f, C_WHITE);

    snprintf(buf, sizeof(buf), "РЕКОРД %d", g.best);
    float w = r_text_width(buf, 0.5f);
    r_text(buf, 465.0f - w, 12.0f, 0.5f, RGBA(0, 0, 0, 120));
    r_text(buf, 464.0f - w, 11.0f, 0.5f, C_WHITE);

    for (int i = 0; i < 3; i++)
        draw_life_icon(222.0f + (float)i * 18.0f, 19.0f, i < g.lives);
}

/* ---- screens ---------------------------------------------------------- */

void draw_title(void)
{
    draw_rail();

    float bob = sinf(g.t * 2.4f) * 2.0f;
    draw_chicken(42.0f, 78.0f + bob, 1.0f, 0.0f, blink_now(g.t, 0.7f, 3.7f));
    draw_wolf(380.0f, 246.0f, g.t * 2.0f, 0.0f, 0.0f, blink_now(g.t, 2.1f, 4.3f));

    const char *title = "НУ, ПОГОДИ!";
    float sc = 1.45f;
    float tw = r_text_width(title, sc);
    float tx = 240.0f - tw * 0.5f;

    u32 outline = RGBA(62, 39, 35, 255);
    r_text(title, tx - 2.0f, 26.0f, sc, outline);
    r_text(title, tx + 2.0f, 26.0f, sc, outline);
    r_text(title, tx, 24.0f, sc, outline);
    r_text(title, tx, 28.0f, sc, outline);
    r_text(title, tx + 3.0f, 29.0f, sc, RGBA(0, 0, 0, 90));
    r_text(title, tx, 26.0f, sc, C_YELLOW);

    if (fmodf(g.t, 1.25f) < 0.8f) {
        r_text_center("НАЖМИ X", 240.0f, 197.0f, 0.8f, RGBA(0, 0, 0, 110));
        r_text_center("НАЖМИ X", 240.0f, 195.0f, 0.8f, RGBA(255, 255, 255, 235));
    }

    char buf[32];
    snprintf(buf, sizeof(buf), "РЕКОРД %d", g.best);
    r_text_center(buf, 240.0f, 226.0f, 0.5f, RGBA(0, 0, 0, 110));
    r_text_center(buf, 240.0f, 225.0f, 0.5f, RGBA(255, 255, 255, 225));

    r_text_center("СТРЕЛКИ — ДВИГАТЬ ВОЛКА", 240.0f, 249.0f, 0.4f, RGBA(62, 39, 35, 150));
    r_text_center("СТРЕЛКИ — ДВИГАТЬ ВОЛКА", 240.0f, 248.0f, 0.4f, RGBA(255, 255, 255, 200));

    r_debug_atlas();

    /* DIAG2: runtime glyph lookup + direct r_text calls */
    r_rect(446.0f, 120.0f, 14.0f, 14.0f, r_debug_find('0') ? RGBA(0, 255, 0, 255) : RGBA(255, 0, 0, 255));
    r_rect(446.0f, 140.0f, 14.0f, 14.0f, r_debug_find(0x41D) ? RGBA(0, 255, 0, 255) : RGBA(255, 0, 0, 255));
    r_text("ABC123", 10.0f, 186.0f, 1.2f, RGBA(255, 255, 255, 255));
    r_text("НУ", 10.0f, 222.0f, 1.2f, RGBA(255, 255, 0, 255));
}

void draw_gameover(void)
{
    char buf[32];

    r_rect(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, RGBA(0, 0, 0, 130));
    r_round_rect(108.0f, 62.0f, 264.0f, 152.0f, 18.0f, RGBA(255, 213, 79, 40));
    r_round_rect(110.0f, 64.0f, 260.0f, 148.0f, 16.0f, C_PANEL);

    r_text_center("ИГРА ОКОНЧЕНА", 240.0f, 74.0f, 0.62f, C_YELLOW);

    snprintf(buf, sizeof(buf), "СЧЁТ %d", g.score);
    r_text_center(buf, 240.0f, 112.0f, 0.62f, C_WHITE);

    snprintf(buf, sizeof(buf), "РЕКОРД %d", g.best);
    r_text_center(buf, 240.0f, 141.0f, 0.5f, C_TEXT_DIM);

    if (fmodf(g.t, 1.1f) < 0.75f) {
        r_text_center("X — ЕЩЁ РАЗ", 240.0f, 167.0f, 0.55f, C_WHITE);
    }

    r_text_center("START — МЕНЮ", 240.0f, 191.0f, 0.4f, C_TEXT_DIM2);
}

void draw_pause(void)
{
    r_rect(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, RGBA(0, 0, 0, 110));
    r_round_rect(150.0f, 92.0f, 180.0f, 84.0f, 14.0f, C_PANEL);
    r_text_center("ПАУЗА", 240.0f, 98.0f, 0.85f, C_YELLOW);
    r_text_center("START — ПРОДОЛЖИТЬ", 240.0f, 148.0f, 0.4f, C_WHITE);
}
