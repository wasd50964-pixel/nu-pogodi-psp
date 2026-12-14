#include "game.h"
#include "draw.h"
#include "render.h"
#include "sound.h"
#include "save.h"

#include <pspkernel.h>
#include <pspctrl.h>

#include <stdio.h>

Game g;

static const float LANES[4] = { 90.0f, 190.0f, 290.0f, 390.0f };

#define GROUND_Y    246.0f
#define BASKET_Y    202.0f
#define BASKET_HALF 30.0f
#define WOLF_MIN    52.0f
#define WOLF_MAX    428.0f
#define WOLF_SPEED  300.0f
#define WOLF_ACCEL  1800.0f

/* ---- helpers ---------------------------------------------------------- */

static Particle *free_particle(void)
{
    for (int i = 0; i < 160; i++) {
        if (!g.parts[i].active)
            return &g.parts[i];
    }
    return 0;
}

static void spawn_particle(float x, float y, float vx, float vy,
                           float life, float size, u32 color, float gravity, int kind)
{
    Particle *p = free_particle();
    if (!p)
        return;

    p->active = 1;
    p->x = x;
    p->y = y;
    p->vx = vx;
    p->vy = vy;
    p->life = life;
    p->max_life = life;
    p->size = size;
    p->color = color;
    p->gravity = gravity;
    p->kind = kind;
}

static void spawn_catch_fx(float x, float y, int golden)
{
    int n = golden ? 16 : 10;
    for (int i = 0; i < n; i++) {
        float a = randf_range(0.0f, 2.0f * PI_F);
        float sp = randf_range(40.0f, golden ? 170.0f : 120.0f);
        u32 c = golden
            ? ((rand() & 1) ? RGBA(255, 235, 59, 255) : RGBA(255, 255, 255, 255))
            : RGBA(255, 255, 255, 230);
        spawn_particle(x, y, cosf(a) * sp, sinf(a) * sp - 40.0f,
                       randf_range(0.3f, 0.6f), randf_range(1.5f, 3.5f),
                       c, 180.0f, 0);
    }
}

static void spawn_miss_fx(float x)
{
    for (int i = 0; i < 10; i++) {
        spawn_particle(x + randf_range(-6.0f, 6.0f), 240.0f,
                       randf_range(-110.0f, 110.0f), randf_range(-170.0f, -60.0f),
                       randf_range(0.4f, 0.7f), randf_range(2.5f, 5.0f),
                       RGBA(255, 179, 0, 255), 520.0f, 0);
    }
    for (int i = 0; i < 8; i++) {
        spawn_particle(x + randf_range(-10.0f, 10.0f), 241.0f,
                       randf_range(-140.0f, 140.0f), randf_range(-150.0f, -40.0f),
                       randf_range(0.35f, 0.6f), randf_range(2.0f, 4.0f),
                       RGBA(255, 253, 231, 240), 600.0f, 1);
    }
    for (int i = 0; i < 5; i++) {
        spawn_particle(x + randf_range(-12.0f, 12.0f), 242.0f,
                       randf_range(-40.0f, 40.0f), randf_range(-40.0f, -10.0f),
                       randf_range(0.3f, 0.5f), randf_range(3.0f, 5.0f),
                       RGBA(207, 216, 220, 150), 40.0f, 2);
    }
}

static void spawn_splat(float x)
{
    int slot = -1;
    for (int i = 0; i < 8; i++) {
        if (!g.splats[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = 0;
        for (int i = 1; i < 8; i++) {
            if (g.splats[i].t < g.splats[slot].t)
                slot = i;
        }
    }
    g.splats[slot].active = 1;
    g.splats[slot].x = x;
    g.splats[slot].t = 6.0f;
}

static void spawn_popup(float x, float y, const char *text, u32 color, float scale, float dur)
{
    for (int i = 0; i < 8; i++) {
        Popup *p = &g.pops[i];
        if (p->active)
            continue;

        p->active = 1;
        p->x = x;
        p->y = y;
        p->t = 0.0f;
        p->dur = dur;
        strncpy(p->text, text, sizeof(p->text) - 1);
        p->text[sizeof(p->text) - 1] = 0;
        p->scale = scale;
        p->color = color;
        return;
    }
}

static void spawn_egg(void)
{
    for (int i = 0; i < 8; i++) {
        Egg *e = &g.eggs[i];
        if (e->active)
            continue;

        e->active = 1;
        e->x = g.chick_x + randf_range(-5.0f, 5.0f);
        e->y = 100.0f;
        e->vy = 135.0f * g.diff + randf_range(-8.0f, 12.0f);
        e->golden = randf() < 0.08f;
        e->resolved = 0;
        return;
    }
}

static void update_particles(float dt)
{
    for (int i = 0; i < 160; i++) {
        Particle *p = &g.parts[i];
        if (!p->active)
            continue;

        p->life -= dt;
        if (p->life <= 0.0f) {
            p->active = 0;
            continue;
        }

        p->vy += p->gravity * dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;

        if (p->kind == 1 && p->y > 250.0f) {
            p->y = 250.0f;
            p->vy *= -0.3f;
            p->vx *= 0.7f;
        }
    }
}

static void update_popups(float dt)
{
    for (int i = 0; i < 8; i++) {
        Popup *p = &g.pops[i];
        if (!p->active)
            continue;

        p->t += dt;
        p->y -= 26.0f * dt;
        if (p->t >= p->dur)
            p->active = 0;
    }
}

static void update_splats(float dt)
{
    for (int i = 0; i < 8; i++) {
        Splat *s = &g.splats[i];
        if (!s->active)
            continue;

        s->t -= dt;
        if (s->t <= 0.0f)
            s->active = 0;
    }
}

static void start_game(void)
{
    memset(&g, 0, sizeof(g));

    g.state = ST_PLAY;
    g.t = (float)0.0;
    g.score = 0;
    g.lives = 3;
    g.diff = 1.0f;

    g.wolf_x = 240.0f;

    g.chick_x = LANES[2];
    g.chick_hop_p = -1.0f;
    g.chick_hop_from = g.chick_x;
    g.chick_hop_to = g.chick_x;
    g.chick_hop_wait = 2.6f;
    g.chick_lay_t = 1.2f;

    g.best = save_load_best();
}

/* ---- update ----------------------------------------------------------- */

static void update_play(u32 held, float analog_x, float dt)
{
    /* wolf movement */
    float axis = analog_x;
    if (held & PSP_CTRL_LEFT)
        axis -= 1.0f;
    if (held & PSP_CTRL_RIGHT)
        axis += 1.0f;
    axis = clampf(axis, -1.0f, 1.0f);

    float target = axis * WOLF_SPEED;
    float dv = WOLF_ACCEL * dt;
    if (axis == 0.0f)
        dv *= 1.3f;

    if (g.wolf_vx < target)
        g.wolf_vx = fminf(g.wolf_vx + dv, target);
    else
        g.wolf_vx = fmaxf(g.wolf_vx - dv, target);

    g.wolf_x += g.wolf_vx * dt;
    if (g.wolf_x < WOLF_MIN) {
        g.wolf_x = WOLF_MIN;
        g.wolf_vx = 0.0f;
    }
    if (g.wolf_x > WOLF_MAX) {
        g.wolf_x = WOLF_MAX;
        g.wolf_vx = 0.0f;
    }

    g.wolf_leg += fabsf(g.wolf_vx) * dt * 0.09f;
    if (g.catch_pop > 0.0f)
        g.catch_pop = fmaxf(0.0f, g.catch_pop - dt * 3.0f);

    /* dust while running */
    if (fabsf(g.wolf_vx) > 60.0f) {
        g.dust_t -= dt;
        if (g.dust_t <= 0.0f) {
            g.dust_t = 0.07f;
            spawn_particle(g.wolf_x - g.wolf_vx * 0.04f + randf_range(-6.0f, 6.0f), 244.0f,
                           -g.wolf_vx * 0.08f + randf_range(-10.0f, 10.0f),
                           randf_range(-35.0f, -10.0f),
                           0.45f, randf_range(2.0f, 4.5f),
                           RGBA(222, 210, 190, 140), -15.0f, 2);
        }
    } else {
        g.dust_t = 0.0f;
    }

    /* chicken hopping between lanes */
    if (g.chick_hop_p >= 0.0f) {
        g.chick_hop_p += dt / 0.55f;
        if (g.chick_hop_p >= 1.0f) {
            g.chick_hop_p = -1.0f;
            g.chick_x = g.chick_hop_to;
        } else {
            float p = g.chick_hop_p;
            float e = p * p * (3.0f - 2.0f * p);
            g.chick_x = lerpf(g.chick_hop_from, g.chick_hop_to, e);
        }
    } else {
        g.chick_hop_wait -= dt;
        if (g.chick_hop_wait <= 0.0f) {
            int lane = rand() & 3;
            if (fabsf(LANES[lane] - g.chick_x) < 1.0f)
                lane = (lane + 1 + (rand() % 3)) & 3;

            g.chick_hop_from = g.chick_x;
            g.chick_hop_to = LANES[lane];
            g.chick_hop_p = 0.0f;
            g.chick_hop_wait = randf_range(2.6f, 4.2f);
        }
    }

    /* laying eggs */
    if (g.chick_lay_anim > 0.0f)
        g.chick_lay_anim -= dt;

    if (g.over_timer <= 0.0f && g.chick_hop_p < 0.0f) {
        g.chick_lay_t -= dt;
        if (g.chick_lay_t <= 0.0f) {
            g.chick_lay_t = fmaxf(0.55f, 1.55f / g.diff) + randf_range(-0.05f, 0.10f);
            g.chick_lay_anim = 0.35f;
            spawn_egg();
        }
    }

    /* eggs */
    for (int i = 0; i < 8; i++) {
        Egg *e = &g.eggs[i];
        if (!e->active)
            continue;

        if (g.over_timer > 0.0f) {
            e->active = 0;
            continue;
        }

        e->y += e->vy * dt;

        if (!e->resolved && e->y >= BASKET_Y) {
            if (fabsf(e->x - g.wolf_x) <= BASKET_HALF) {
                int pts = e->golden ? 3 : 1;
                int old_score = g.score;

                g.score += pts;
                if (g.score > g.best)
                    g.best = g.score;
                g.diff = 1.0f + fminf(g.score * 0.035f, 1.35f);
                g.catch_pop = 1.0f;

                char txt[8];
                snprintf(txt, sizeof(txt), "+%d", pts);
                spawn_popup(e->x, 186.0f, txt,
                            e->golden ? RGBA(255, 213, 79, 255) : RGBA(255, 255, 255, 255),
                            0.6f, 0.8f);
                spawn_catch_fx(e->x, BASKET_Y, e->golden);
                sound_catch(e->golden);

                if ((g.score / 10) > (old_score / 10))
                    spawn_popup(240.0f, 116.0f, "БЫСТРЕЕ!", RGBA(255, 112, 67, 255), 0.75f, 1.1f);

                e->active = 0;
                continue;
            }
            e->resolved = 1;
        }

        if (e->resolved && e->y >= GROUND_Y - 2.0f) {
            e->active = 0;
            g.lives--;
            g.shake = 6.0f;
            spawn_splat(e->x);
            spawn_miss_fx(e->x);
            sound_miss();

            if (g.lives <= 0) {
                g.lives = 0;
                g.over_timer = 1.0f;
            }
        }
    }

    if (g.over_timer > 0.0f) {
        g.over_timer -= dt;
        if (g.over_timer <= 0.0f) {
            g.state = ST_OVER;
            if (g.score > g.best)
                g.best = g.score;
            save_store_best(g.best);
            sound_over();
        }
    }
}

void game_init(void)
{
    memset(&g, 0, sizeof(g));
    srand((unsigned int)sceKernelGetSystemTimeLow());

    g.state = ST_TITLE;
    g.t = 0.0f;
    g.best = save_load_best();
}

void game_update(u32 pressed, u32 held, float analog_x, float dt)
{
    g.t += dt;

    if (g.shake > 0.0f)
        g.shake = fmaxf(0.0f, g.shake - dt * 18.0f);

    update_particles(dt);
    update_popups(dt);
    update_splats(dt);

    switch (g.state) {
    case ST_TITLE:
        if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_START)) {
            sound_start();
            start_game();
        }
        break;

    case ST_PLAY:
        if (pressed & PSP_CTRL_START) {
            g.state = ST_PAUSE;
            sound_pause();
            break;
        }
        update_play(held, analog_x, dt);
        break;

    case ST_PAUSE:
        if (pressed & PSP_CTRL_START) {
            g.state = ST_PLAY;
            sound_pause();
        }
        break;

    case ST_OVER:
        if (pressed & PSP_CTRL_CROSS) {
            sound_start();
            start_game();
        } else if (pressed & PSP_CTRL_START) {
            g.state = ST_TITLE;
        }
        break;

    default:
        break;
    }
}

/* ---- draw ------------------------------------------------------------- */

static int blink_now(float t, float phase, float period)
{
    float v = fmodf(t + phase, period);
    if (v < 0.0f)
        v += period;
    return v < 0.11f;
}

void game_draw(void)
{
    draw_background(g.t);

    if (g.state == ST_TITLE) {
        draw_title();
        return;
    }

    if (g.shake > 0.2f)
        render_set_offset(randf_range(-g.shake, g.shake), randf_range(-g.shake, g.shake));

    draw_lanes();
    draw_rail();
    draw_splats();

    /* chicken */
    float bob = sinf(g.t * 3.0f) * 2.0f;
    if (g.chick_hop_p >= 0.0f)
        bob = -sinf(g.chick_hop_p * PI_F) * 26.0f;

    float squash = 1.0f;
    float flap = 0.0f;
    if (g.chick_lay_anim > 0.0f) {
        float p = 1.0f - g.chick_lay_anim / 0.35f;
        squash = 1.0f - 0.16f * sinf(p * PI_F);
        flap = sinf(p * PI_F);
    }

    draw_chicken(g.chick_x, 78.0f + bob, squash, flap, blink_now(g.t, 0.7f, 3.7f));

    /* eggs */
    for (int i = 0; i < 8; i++) {
        Egg *e = &g.eggs[i];
        if (e->active)
            draw_egg(e->x, e->y, e->golden, g.t);
    }

    /* wolf */
    float face = clampf(g.wolf_vx / 200.0f, -1.0f, 1.0f);
    draw_wolf(g.wolf_x, 246.0f, g.wolf_leg, g.catch_pop, face, blink_now(g.t, 2.1f, 4.3f));

    draw_particles();
    draw_popups();

    render_set_offset(0.0f, 0.0f);
    draw_hud();

    if (g.state == ST_PAUSE)
        draw_pause();
    if (g.state == ST_OVER)
        draw_gameover();
}
