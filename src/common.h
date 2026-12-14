#ifndef COMMON_H
#define COMMON_H

#include <psptypes.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define SCR_W 480
#define SCR_H 272

/* GU vertex colors are 0xAABBGGRR */
#define RGBA(r, g, b, a) \
    ((u32)(((u32)(a) << 24) | ((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r)))

#define PI_F 3.14159265f

static inline float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline float randf(void)
{
    return (float)rand() / (float)RAND_MAX;
}

static inline float randf_range(float lo, float hi)
{
    return lo + randf() * (hi - lo);
}

#endif
