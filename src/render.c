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

static void bind_font_texture(void)
{
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, FONT_ATLAS_W, FONT_ATLAS_H, FONT_ATLAS_W, font_atlas);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuTexScale(1.0f, 1.0f);
    sceGuTexOffset(0.0f, 0.0f);
    sceGuTexFlush();
}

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

    bind_font_texture();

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

    /* Re-bind every frame, matching the PSPSDK text sample: the GE keeps
       texture state between lists, but re-sending it is cheap and safe. */
    bind_font_texture();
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

static void text_vertex(TexVtx *v, int *idx, float x, float y, float u, float vv, u32 color)
{
    v[*idx].u = u;
    v[*idx].v = vv;
    v[*idx].color = color;
    v[*idx].x = x;
    v[*idx].y = y;
    v[*idx].z = 0.0f;
    (*idx)++;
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

    /* 6 vertices (2 triangles) per glyph: more reliable than GU_SPRITES. */
    TexVtx *v = (TexVtx *)sceGuGetMemory(sizeof(TexVtx) * 6 * count);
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
        float u0 = gl->u0 / (float)FONT_ATLAS_W;
        float v0 = gl->v0 / (float)FONT_ATLAS_H;
        float u1 = gl->u1 / (float)FONT_ATLAS_W;
        float v1 = gl->v1 / (float)FONT_ATLAS_H;

        /* triangle 1: top-left, top-right, bottom-left */
        text_vertex(v, &idx, gx,      gy,      u0, v0, color);
        text_vertex(v, &idx, gx + gw, gy,      u1, v0, color);
        text_vertex(v, &idx, gx,      gy + gh, u0, v1, color);
        /* triangle 2: top-right, bottom-right, bottom-left */
        text_vertex(v, &idx, gx + gw, gy,      u1, v0, color);
        text_vertex(v, &idx, gx + gw, gy + gh, u1, v1, color);
        text_vertex(v, &idx, gx,      gy + gh, u0, v1, color);

        pen += gl->adv * scale;
    }

    sceGuDrawArray(GU_TRIANGLES,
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

static void dbg_tris(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 color)
{
    TexVtx *v = (TexVtx *)sceGuGetMemory(sizeof(TexVtx) * 6);
    if (!v)
        return;
    v[0].u = u0; v[0].v = v0; v[0].color = color; v[0].x = x;     v[0].y = y;     v[0].z = 0.0f;
    v[1].u = u1; v[1].v = v0; v[1].color = color; v[1].x = x + w; v[1].y = y;     v[1].z = 0.0f;
    v[2].u = u0; v[2].v = v1; v[2].color = color; v[2].x = x;     v[2].y = y + h; v[2].z = 0.0f;
    v[3].u = u1; v[3].v = v0; v[3].color = color; v[3].x = x + w; v[3].y = y;     v[3].z = 0.0f;
    v[4].u = u1; v[4].v = v1; v[4].color = color; v[4].x = x + w; v[4].y = y + h; v[4].z = 0.0f;
    v[5].u = u0; v[5].v = v1; v[5].color = color; v[5].x = x;     v[5].y = y + h; v[5].z = 0.0f;
    sceGuDrawArray(GU_TRIANGLES,
                   GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                   6, 0, v);
}

void r_debug_seq(void)
{
    /* control */
    r_rect(20.0f, 120.0f, 60.0f, 60.0f, RGBA(255, 0, 0, 255));

    /* 1: strip, MODULATE + LINEAR, normalized UV 0..0.25 */
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuTexScale(1.0f, 1.0f);
    dbg_quad(90.0f, 120.0f, 60.0f, 60.0f, 0.0f, 0.0f, 0.25f, 0.25f, 0xFFFFFFFF);

    /* 2: strip, REPLACE + NEAREST */
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    dbg_quad(160.0f, 120.0f, 60.0f, 60.0f, 0.0f, 0.0f, 0.25f, 0.25f, 0xFFFFFFFF);

    /* 3: r_text "012" (REPLACE + NEAREST state) */
    r_text("012", 230.0f, 127.0f, 1.5f, 0xFFFFFFFF);

    /* 4: triangles, MODULATE + LINEAR, normalized UV 0..0.25 */
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    dbg_tris(310.0f, 120.0f, 60.0f, 60.0f, 0.0f, 0.0f, 0.25f, 0.25f, 0xFFFFFFFF);

    /* 5: r_text "ABC" (MODULATE + LINEAR state) */
    r_text("ABC", 380.0f, 127.0f, 1.2f, 0xFFFFFFFF);

    /* 6: triangles sampling glyph 'A' box (420,6)-(447,34) stretched to 60x60 */
    dbg_tris(10.0f, 190.0f, 60.0f, 60.0f, 420.0f / 512.0f, 6.0f / 512.0f, 447.0f / 512.0f, 34.0f / 512.0f, 0xFFFFFFFF);

    /* 7: r_text "НУ" Cyrillic */
    r_text("НУ", 80.0f, 195.0f, 1.5f, 0xFFFFFF00);
}
