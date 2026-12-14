#include "render.h"
#include "font_data.h"

#include <pspgu.h>
#include <pspdisplay.h>
#include <pspkernel.h>

#define BUF_WIDTH 512
#define FRAME_SIZE (BUF_WIDTH * SCR_H * 4)

typedef struct {
    u32 color;
    float x, y, z;
} Vtx;

typedef struct {
    float u, v;
    u32 color;
    float x, y, z;
} TexVtx;

static unsigned int __attribute__((aligned(16))) gu_list[65536]; /* 256 KiB */

static float off_x = 0.0f;
static float off_y = 0.0f;

void render_set_offset(float x, float y)
{
    off_x = x;
    off_y = y;
}

void render_init(void)
{
    sceGuInit();

    sceGuStart(GU_DIRECT, gu_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_WIDTH);
    sceGuDispBuffer(SCR_W, SCR_H, (void *)FRAME_SIZE, BUF_WIDTH);
    sceGuDepthBuffer((void *)(FRAME_SIZE * 2), BUF_WIDTH);
    sceGuOffset(2048 - (SCR_W / 2), 2048 - (SCR_H / 2));
    sceGuViewport(2048, 2048, SCR_W, SCR_H);
    sceGuScissor(0, 0, SCR_W, SCR_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);

    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, FONT_ATLAS_W, FONT_ATLAS_H, FONT_ATLAS_W, font_atlas);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuTexScale(1.0f, 1.0f);
    sceGuTexOffset(0.0f, 0.0f);
    sceGuTexFlush();

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    sceKernelDcacheWritebackAll();
}

void render_frame_begin(void)
{
    off_x = 0.0f;
    off_y = 0.0f;

    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
}

void render_frame_end(void)
{
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

static Vtx *v_alloc(int count)
{
    return (Vtx *)sceGuGetMemory(count * sizeof(Vtx));
}

void r_rect(float x, float y, float w, float h, u32 color)
{
    Vtx *v = v_alloc(2);
    if (!v)
        return;
    v[0].color = color;
    v[0].x = x + off_x;
    v[0].y = y + off_y;
    v[0].z = 0.0f;
    v[1].color = color;
    v[1].x = x + w + off_x;
    v[1].y = y + h + off_y;
    v[1].z = 0.0f;

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, v);
}

void r_rect_grad(float x, float y, float w, float h, u32 top, u32 bottom)
{
    Vtx *v = v_alloc(6);
    if (!v)
        return;

    float x0 = x + off_x;
    float y0 = y + off_y;
    float x1 = x + w + off_x;
    float y1 = y + h + off_y;

    v[0].color = top;
    v[0].x = x0;
    v[0].y = y0;
    v[0].z = 0.0f;
    v[1].color = top;
    v[1].x = x1;
    v[1].y = y0;
    v[1].z = 0.0f;
    v[2].color = bottom;
    v[2].x = x0;
    v[2].y = y1;
    v[2].z = 0.0f;
    v[3].color = bottom;
    v[3].x = x0;
    v[3].y = y1;
    v[3].z = 0.0f;
    v[4].color = top;
    v[4].x = x1;
    v[4].y = y0;
    v[4].z = 0.0f;
    v[5].color = bottom;
    v[5].x = x1;
    v[5].y = y1;
    v[5].z = 0.0f;

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
}

void r_circle(float cx, float cy, float r, u32 color, int segs)
{
    if (segs < 3)
        segs = 3;

    Vtx *v = v_alloc(segs + 2);
    if (!v)
        return;

    v[0].color = color;
    v[0].x = cx + off_x;
    v[0].y = cy + off_y;
    v[0].z = 0.0f;

    for (int i = 0; i <= segs; i++) {
        float a = (float)i * (2.0f * PI_F / (float)segs);
        v[i + 1].color = color;
        v[i + 1].x = cx + cosf(a) * r + off_x;
        v[i + 1].y = cy + sinf(a) * r + off_y;
        v[i + 1].z = 0.0f;
    }

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_TRIANGLE_FAN, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, segs + 2, 0, v);
}

void r_ellipse(float cx, float cy, float rx, float ry, u32 color, int segs)
{
    if (segs < 3)
        segs = 3;

    Vtx *v = v_alloc(segs + 2);
    if (!v)
        return;

    v[0].color = color;
    v[0].x = cx + off_x;
    v[0].y = cy + off_y;
    v[0].z = 0.0f;

    for (int i = 0; i <= segs; i++) {
        float a = (float)i * (2.0f * PI_F / (float)segs);
        v[i + 1].color = color;
        v[i + 1].x = cx + cosf(a) * rx + off_x;
        v[i + 1].y = cy + sinf(a) * ry + off_y;
        v[i + 1].z = 0.0f;
    }

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_TRIANGLE_FAN, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, segs + 2, 0, v);
}

void r_round_rect(float x, float y, float w, float h, float radius, u32 color)
{
    if (radius > w * 0.5f)
        radius = w * 0.5f;
    if (radius > h * 0.5f)
        radius = h * 0.5f;

    const int seg = 6;
    int perimeter = 4 * (seg + 1);

    Vtx *v = v_alloc(perimeter + 1);
    if (!v)
        return;

    v[0].color = color;
    v[0].x = x + w * 0.5f + off_x;
    v[0].y = y + h * 0.5f + off_y;
    v[0].z = 0.0f;

    float ccx[4] = { x + w - radius, x + w - radius, x + radius, x + radius };
    float ccy[4] = { y + radius, y + h - radius, y + h - radius, y + radius };
    float a0[4] = { -PI_F * 0.5f, 0.0f, PI_F * 0.5f, PI_F };

    int idx = 1;
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= seg; i++) {
            float a = a0[c] + (PI_F * 0.5f) * (float)i / (float)seg;
            v[idx].color = color;
            v[idx].x = ccx[c] + cosf(a) * radius + off_x;
            v[idx].y = ccy[c] + sinf(a) * radius + off_y;
            v[idx].z = 0.0f;
            idx++;
        }
    }

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_TRIANGLE_FAN, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, idx, 0, v);
}

void r_line(float x0, float y0, float x1, float y1, float thickness, u32 color)
{
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.0001f)
        return;

    float nx = -dy / len * thickness * 0.5f;
    float ny = dx / len * thickness * 0.5f;

    Vtx *v = v_alloc(6);
    if (!v)
        return;

    v[0].color = color;
    v[0].x = x0 + nx + off_x;
    v[0].y = y0 + ny + off_y;
    v[0].z = 0.0f;
    v[1].color = color;
    v[1].x = x0 - nx + off_x;
    v[1].y = y0 - ny + off_y;
    v[1].z = 0.0f;
    v[2].color = color;
    v[2].x = x1 + nx + off_x;
    v[2].y = y1 + ny + off_y;
    v[2].z = 0.0f;
    v[3].color = color;
    v[3].x = x1 + nx + off_x;
    v[3].y = y1 + ny + off_y;
    v[3].z = 0.0f;
    v[4].color = color;
    v[4].x = x0 - nx + off_x;
    v[4].y = y0 - ny + off_y;
    v[4].z = 0.0f;
    v[5].color = color;
    v[5].x = x1 - nx + off_x;
    v[5].y = y1 - ny + off_y;
    v[5].z = 0.0f;

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
}

void r_triangle(float x0, float y0, float x1, float y1, float x2, float y2, u32 color)
{
    Vtx *v = v_alloc(3);
    if (!v)
        return;

    v[0].color = color;
    v[0].x = x0 + off_x;
    v[0].y = y0 + off_y;
    v[0].z = 0.0f;
    v[1].color = color;
    v[1].x = x1 + off_x;
    v[1].y = y1 + off_y;
    v[1].z = 0.0f;
    v[2].color = color;
    v[2].x = x2 + off_x;
    v[2].y = y2 + off_y;
    v[2].z = 0.0f;

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 3, 0, v);
}

static u32 utf8_next(const char **ps)
{
    const unsigned char *s = (const unsigned char *)*ps;

    if (s[0] < 0x80) {
        *ps = (const char *)(s + 1);
        return s[0];
    }
    if ((s[0] & 0xE0) == 0xC0 && s[1]) {
        u32 cp = ((u32)(s[0] & 0x1F) << 6) | (u32)(s[1] & 0x3F);
        *ps = (const char *)(s + 2);
        return cp;
    }
    if ((s[0] & 0xF0) == 0xE0 && s[1] && s[2]) {
        u32 cp = ((u32)(s[0] & 0x0F) << 12) | ((u32)(s[1] & 0x3F) << 6) | (u32)(s[2] & 0x3F);
        *ps = (const char *)(s + 3);
        return cp;
    }

    *ps = (const char *)(s + 1);
    return s[0];
}

static const FontGlyph *find_glyph(u32 cp)
{
    for (int i = 0; i < FONT_GLYPH_COUNT; i++) {
        if (font_glyphs[i].cp == cp)
            return &font_glyphs[i];
    }
    return 0;
}

float r_text_width(const char *text, float scale)
{
    float w = 0.0f;
    const char *s = text;

    while (*s) {
        u32 cp = utf8_next(&s);
        if (cp == ' ') {
            w += FONT_SPACE_ADV * scale;
            continue;
        }
        const FontGlyph *gl = find_glyph(cp);
        if (gl)
            w += gl->adv * scale;
    }

    return w;
}

void r_text(const char *text, float x, float y, float scale, u32 color)
{
    int count = 0;
    const char *s = text;

    while (*s) {
        u32 cp = utf8_next(&s);
        if (cp == ' ')
            continue;
        if (find_glyph(cp))
            count++;
    }
    if (count == 0)
        return;

    TexVtx *v = (TexVtx *)sceGuGetMemory(sizeof(TexVtx) * 2 * count);
    if (!v)
        return;

    sceGuEnable(GU_TEXTURE_2D);

    float pen = x + off_x;
    float baseline = y + FONT_BASELINE * scale + off_y;
    int idx = 0;

    s = text;
    while (*s) {
        u32 cp = utf8_next(&s);
        if (cp == ' ') {
            pen += FONT_SPACE_ADV * scale;
            continue;
        }
        const FontGlyph *gl = find_glyph(cp);
        if (!gl) {
            pen += 8.0f * scale;
            continue;
        }

        float gx = pen;
        float gy = baseline + gl->dy * scale;
        float gw = gl->w * scale;
        float gh = gl->h * scale;

        v[idx].u = gl->u0 / (float)FONT_ATLAS_W;
        v[idx].v = gl->v0 / (float)FONT_ATLAS_H;
        v[idx].color = color;
        v[idx].x = gx;
        v[idx].y = gy;
        v[idx].z = 0.0f;
        idx++;

        v[idx].u = gl->u1 / (float)FONT_ATLAS_W;
        v[idx].v = gl->v1 / (float)FONT_ATLAS_H;
        v[idx].color = color;
        v[idx].x = gx + gw;
        v[idx].y = gy + gh;
        v[idx].z = 0.0f;
        idx++;

        pen += gl->adv * scale;
    }

    sceGuDrawArray(GU_SPRITES,
                   GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                   idx, 0, v);
}

void r_text_center(const char *text, float cx, float y, float scale, u32 color)
{
    float w = r_text_width(text, scale);
    r_text(text, cx - w * 0.5f, y, scale, color);
}

/* ---- TEMPORARY DIAGNOSTICS ---- */

static void dbg_quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 color)
{
    TexVtx *v = (TexVtx *)sceGuGetMemory(sizeof(TexVtx) * 4);
    if (!v)
        return;
    v[0].u = u0; v[0].v = v0; v[0].color = color; v[0].x = x;     v[0].y = y;     v[0].z = 0.0f;
    v[1].u = u1; v[1].v = v0; v[1].color = color; v[1].x = x + w; v[1].y = y;     v[1].z = 0.0f;
    v[2].u = u0; v[2].v = v1; v[2].color = color; v[2].x = x;     v[2].y = y + h; v[2].z = 0.0f;
    v[3].u = u1; v[3].v = v1; v[3].color = color; v[3].x = x + w; v[3].y = y + h; v[3].z = 0.0f;
    sceGuDrawArray(GU_TRIANGLE_STRIP,
                   GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                   4, 0, v);
}

static void dbg_sprite(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 color)
{
    TexVtx *v = (TexVtx *)sceGuGetMemory(sizeof(TexVtx) * 2);
    if (!v)
        return;
    v[0].u = u0; v[0].v = v0; v[0].color = color; v[0].x = x;     v[0].y = y;     v[0].z = 0.0f;
    v[1].u = u1; v[1].v = v1; v[1].color = color; v[1].x = x + w; v[1].y = y + h; v[1].z = 0.0f;
    sceGuDrawArray(GU_SPRITES,
                   GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                   2, 0, v);
}

void r_debug_atlas(void)
{
    /* untextured controls */
    r_rect(20.0f, 120.0f, 60.0f, 60.0f, RGBA(255, 0, 0, 255));
    r_rect(370.0f, 120.0f, 60.0f, 60.0f, RGBA(255, 255, 255, 255));

    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);

    /* normalized UVs, scale 1 */
    sceGuTexScale(1.0f, 1.0f);
    dbg_quad(90.0f, 120.0f, 60.0f, 60.0f, 0.0f, 0.0f, 0.25f, 0.25f, 0xFFFFFFFF);

    /* texel coords, scale 1/512 */
    sceGuTexScale(1.0f / 512.0f, 1.0f / 512.0f);
    dbg_quad(160.0f, 120.0f, 60.0f, 60.0f, 0.0f, 0.0f, 128.0f, 128.0f, 0xFFFFFFFF);

    /* sprite primitive with texel coords */
    dbg_sprite(230.0f, 120.0f, 60.0f, 60.0f, 0.0f, 0.0f, 128.0f, 128.0f, 0xFFFFFFFF);

    /* flipped V */
    dbg_quad(300.0f, 120.0f, 60.0f, 60.0f, 0.0f, 128.0f, 128.0f, 0.0f, 0xFFFFFFFF);

    sceGuTexScale(1.0f, 1.0f);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);

    /* multi-sprite draw replicating r_text's math: draws "012" at (100, 190) */
    {
        const FontGlyph *gs[3];
        gs[0] = find_glyph('0');
        gs[1] = find_glyph('1');
        gs[2] = find_glyph('2');
        if (gs[0] && gs[1] && gs[2]) {
            float sc = 1.2f;
            TexVtx *v = (TexVtx *)sceGuGetMemory(sizeof(TexVtx) * 6);
            if (v) {
                float pen = 100.0f;
                float base = 190.0f + FONT_BASELINE * sc;
                int i = 0;
                for (int k = 0; k < 3; k++) {
                    const FontGlyph *gl = gs[k];
                    float gx = pen;
                    float gy = base + gl->dy * sc;
                    v[i].u = gl->u0 / (float)FONT_ATLAS_W;
                    v[i].v = gl->v0 / (float)FONT_ATLAS_H;
                    v[i].color = 0xFFFFFFFF;
                    v[i].x = gx; v[i].y = gy; v[i].z = 0.0f;
                    i++;
                    v[i].u = gl->u1 / (float)FONT_ATLAS_W;
                    v[i].v = gl->v1 / (float)FONT_ATLAS_H;
                    v[i].color = 0xFFFFFFFF;
                    v[i].x = gx + gl->w * sc; v[i].y = gy + gl->h * sc; v[i].z = 0.0f;
                    i++;
                    pen += gl->adv * sc;
                }
                sceGuEnable(GU_TEXTURE_2D);
                sceGuDrawArray(GU_SPRITES,
                               GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                               6, 0, v);
            }
        }
    }
}

int r_debug_find(u32 cp)
{
    return find_glyph(cp) != 0;
}
