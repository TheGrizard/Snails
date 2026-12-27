/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the picture. Four small worlds, one to a shell; each is a thing that behaves, not a pattern that repeats, so
 * nobody (its maker included) knows what it will do next.
 *   FUR     a hide of fine hairs, each an oscillator leaning towards its neighbours as the drone's do; something you
 *           never see goes about underneath, and the nap closes behind it
 *   TRAILS  snails, each a voice of the drone, writing it down as they go: the width of a trail is how loud that voice
 *           was as it passed. They follow one another's trails, as snails do. The old ones dry
 *   SAND    some thousands of grains on a plate shaken by the notes sounding now; they creep to where it is still
 *   LIDS    what is there with the eyes shut: grain, and in it something nearly a shape
 * Flat inks on the dark, no glow. Nothing flashes, and the beat is never shown in time (docs/SCIENCE.md). */
#include "look.h"
#include "fastmath.h"
#if defined(PLAT_HOST) || defined(SNAIL_TOOL) || defined(SNAIL_WEB)
#define LK_POOL
#else
#define LK_POOL __attribute__((section(".pool")))
#endif
#define W ((int32_t)LOOK_W)
#define WF ((float)LOOK_W)

static LK_POOL uint8_t fb[LOOK_W * LOOK_W] __attribute__((aligned(4)));         /* 0 the ground; 1..127 the first ink, 129..255 the second */
/* the worlds' own memory: one lives at a time */
#define HN 34                                       /* hairs a side */
#define NSNAIL 7
#define NGRAINS 7600
#define PG 48                                       /* the plate's grid */
#define LG 32                                       /* the lids' */
static LK_POOL union {
    struct { float th[HN * HN], own[HN * HN]; int8_t jx[HN * HN], jy[HN * HN]; } fur;
    struct { uint16_t x[NGRAINS], y[NGRAINS]; uint8_t plate[(PG + 1) * (PG + 1)]; } sand;
    struct { float f[LG * LG], tired[LG * LG]; uint8_t tone[(LG + 1) * (LG + 1)]; } lids;
} M;
static struct {
    uint16_t lut[256];
    uint32_t seed, world, rng, row, inks;
    float lit, rest, tide, idle, t, dry;
    struct { float x, y, h, turn, sat, w, v; } s[NSNAIL];       /* a creature: where, heading, its turning, tired of trails */
    struct { float kx, ky, ph, a, to, k, dir; } m[6];           /* the plate's waves */
} K;

/* ------------------------------------------------------------- small things --- */
static uint32_t rnd(void)
{
    uint32_t x = K.rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return K.rng = x;
}
static float unit(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static float both(void) { return 2.0f * unit() - 1.0f; }
static float sine(float t) { t -= fm_floorf(t); return sn_sin[(uint32_t)(int32_t)(t * 511.99f) & 511u]; }   /* t in turns */
static float cosine(float t) { return sine(t + 0.25f); }
static float ease(float *v, float to, float k) { return *v += (to - *v) * fm_minf(k, 1.0f); }
static uint32_t swap(uint32_t c) { return ((c >> 8) | (c << 8)) & 0xFFFFu; }

/* ------------------------------------------------------------------- inks --- */
/* a ground and two inks, chosen by hand: earth, slate, lichen, bone, rust, chalk */
static const uint8_t INK[10][9] = {
    {14, 12, 11, 226, 214, 190, 178, 74, 44},       /* bone, rust */
    {12, 16, 14, 176, 184, 132, 206, 150, 58},      /* lichen, mustard */
    {11, 17, 26, 214, 220, 214, 196, 128, 74},      /* chalk on slate, clay */
    {24, 13, 11, 214, 112, 66, 236, 208, 164},      /* oxide, sand */
    {13, 14, 16, 188, 190, 192, 112, 118, 126},     /* graphite */
    {10, 18, 20, 122, 162, 158, 222, 206, 172},     /* verdigris, shell */
    {20, 16, 9, 218, 178, 92, 134, 92, 52},         /* straw, bark */
    {17, 13, 17, 214, 176, 168, 122, 60, 58},       /* skin, liver */
    {8, 15, 24, 98, 138, 176, 226, 220, 200},       /* rain, paper */
    {15, 18, 11, 126, 146, 84, 220, 214, 186},      /* moss, milk */
};
/* the ground stays as it is, whatever the light: so dark, the screen has few colours, and a ground that dimmed would
 * change its tint. Only the inks brighten and fade */
static uint32_t mix3(const uint8_t *a, const uint8_t *b, float t)
{
    float r = (float)a[0] + ((float)b[0] - (float)a[0]) * t, g = (float)a[1] + ((float)b[1] - (float)a[1]) * t,
          l = (float)a[2] + ((float)b[2] - (float)a[2]) * t;
    return (uint32_t)(int32_t)(r * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(g * (63.0f / 255.0f) + 0.5f) << 5
           | (uint32_t)(int32_t)(l * (31.0f / 255.0f) + 0.5f);
}
static void ink(void)                               /* the whole table, each frame: the picture's light is the breath's */
{
    const uint8_t *p = INK[K.inks];
    uint32_t i;
    for (i = 0; i < 128u; i++) {
        float t = (float)i * (1.0f / 127.0f);
        K.lut[i] = (uint16_t)swap(mix3(p, p + 3, t * K.lit));
        K.lut[128u + i] = (uint16_t)swap(mix3(p, p + 6, t * K.lit));
    }
}
uint32_t look_text(float bright)
{
    const uint8_t *p = INK[K.inks];
    return mix3(p, p + 3, fm_clampf(bright, 0.0f, 1.0f));
}

/* -------------------------------------------------------------------- pen --- */
static inline void dot(int32_t x, int32_t y, uint32_t v, uint32_t second)        /* the stronger mark stays */
{
    if ((uint32_t)x < LOOK_W && (uint32_t)y < LOOK_W) {
        uint8_t *p = fb + y * W + x;
        if (v > (*p & 127u))
            *p = (uint8_t)(v | second);
    }
}
static void wipe(void)
{
    uint32_t *p = (uint32_t *)(void *)fb, i;
    for (i = 0; i < LOOK_W * LOOK_W / 4u; i++)
        p[i] = 0u;
}

/* -------------------------------------------------------------- creatures --- */
static void wander(uint32_t i, float dt, float speed, float edge)
{
    float dx, dy, c, s;
    K.s[i].turn += (both() * 0.9f - K.s[i].turn * 0.35f) * dt;
    K.s[i].h += K.s[i].turn * dt * 0.35f;
    c = cosine(K.s[i].h);
    s = sine(K.s[i].h);
    dx = WF * 0.5f - K.s[i].x;
    dy = WF * 0.5f - K.s[i].y;
    if (dx * dx + dy * dy > edge * edge)            /* near the rim it bears round, the shorter way */
        K.s[i].h += (c * dy - s * dx > 0.0f ? 0.11f : -0.11f) * dt;
    K.s[i].x += c * speed * dt;
    K.s[i].y += s * speed * dt;
}

/* -------------------------------------------------------------------- FUR --- */
static void fur_born(void)
{
    int32_t i;
    for (i = 0; i < HN * HN; i++) {
        M.fur.th[i] = unit();
        M.fur.own[i] = both();
        M.fur.jx[i] = (int8_t)(int32_t)(both() * 3.4f);
        M.fur.jy[i] = (int8_t)(int32_t)(both() * 3.4f);
    }
}
static void fur(const view_t *v, float dt)
{
    const float pitch = WF / (float)(HN - 2);
    float couple = (0.10f + 0.5f * v->sync * v->sync + 0.5f * v->depth) * dt, len = 15.0f - 5.0f * K.tide, breeze = K.t * 0.013f;
    float hc[2], hs[2];
    int32_t x, y, k;
    wipe();
    for (k = 0; k < 2; k++) {
        wander((uint32_t)k, dt, 7.0f + 5.0f * (1.0f - K.tide), 78.0f);
        hc[k] = cosine(K.s[k].h);
        hs[k] = sine(K.s[k].h);
    }
    for (y = 0; y < HN; y++)
        for (x = 0; x < HN; x++) {
            int32_t i = y * HN + x;
            float px = ((float)x - 0.5f) * pitch + (float)M.fur.jx[i], py = ((float)y - 0.5f) * pitch + (float)M.fur.jy[i];
            float th = M.fur.th[i], pull = 0.0f, up = 0.0f, l, c, s, bend, nap;
            uint32_t second;
            if (x) pull += sine(M.fur.th[i - 1] - th);
            if (x < HN - 1) pull += sine(M.fur.th[i + 1] - th);
            if (y) pull += sine(M.fur.th[i - HN] - th);
            if (y < HN - 1) pull += sine(M.fur.th[i + HN] - th);
            /* a slow air over it, never twice the same way, and each hair's own mind */
            bend = 0.10f * sine((float)x * 0.021f + breeze + 0.25f * sine((float)y * 0.027f - breeze * 0.7f));
            th += pull * couple * 0.30f + (bend * 0.35f + 0.020f * M.fur.own[i]) * dt;
            for (k = 0; k < 2; k++) {               /* what goes about underneath: it lifts them, then combs them its way */
                float dx = px - K.s[k].x, dy = py - K.s[k].y, a = dx * hc[k] + dy * hs[k], b = dy * hc[k] - dx * hs[k], q;
                b += 0.012f * a * a * (k ? 1.0f : -1.0f);         /* long, and never quite straight */
                q = 1.0f - (a * a * (k ? 0.00060f : 0.00034f) + b * b * (k ? 0.0018f : 0.0011f));
                if (q > 0.0f) {
                    q *= q;
                    th += sine(K.s[k].h - th) * q * 0.60f * dt;
                    up = fm_maxf(up, q);
                }
            }
            th -= fm_floorf(th);
            M.fur.th[i] = th;
            c = cosine(th);
            s = sine(th);
            nap = 0.5f + 0.5f * cosine(th - 0.62f);                    /* how the nap takes a low light from one side */
            l = len * (1.0f - 0.45f * up);
            second = nap < 0.30f ? 128u : 0u;
            {   /* a hair: root to tip, thinning, curling a little the way it leans */
                float t = 0.0f, n = 1.0f / l, tone = 30.0f + 92.0f * (second ? 1.0f - nap * 2.2f : (nap - 0.25f) * 1.33f), hx = px, hy = py;
                float curl = 0.055f * M.fur.own[i] + 0.10f * bend;
                for (; t < 1.0f; t += n) {
                    float w = tone * (0.35f + 0.65f * t) * (1.0f - 0.25f * up);
                    int32_t ix = (int32_t)hx, iy = (int32_t)hy;
                    if (hx >= 0.0f && hy >= 0.0f) {
                        float fx = hx - (float)ix, fy = hy - (float)iy;
                        if (c * c > s * s) {
                            dot(ix, iy, (uint32_t)(int32_t)(w * (1.0f - fy)), second);
                            dot(ix, iy + 1, (uint32_t)(int32_t)(w * fy), second);
                        } else {
                            dot(ix, iy, (uint32_t)(int32_t)(w * (1.0f - fx)), second);
                            dot(ix + 1, iy, (uint32_t)(int32_t)(w * fx), second);
                        }
                    }
                    hx += c;
                    hy += s;
                    {   float c2 = c - s * curl, s2 = s + c * curl; c = c2; s = s2; }
                }
            }
        }
}

/* ----------------------------------------------------------------- TRAILS --- */
static uint32_t smell(float x, float y)
{
    int32_t i = (int32_t)x, j = (int32_t)y;
    if (i < 2 || j < 2 || i >= W - 2 || j >= W - 2)
        return 0;
    return (uint32_t)(fb[j * W + i] & 127u) + (fb[j * W + i + 2] & 127u) + (fb[(j + 2) * W + i] & 127u);
}
static void trails(const view_t *v, float dt)
{
    static float hz[96], amp[96];
    float each[NSNAIL], beat = 0.5f + 0.5f * cosine(K.t * v->beat);
    uint32_t n = snail_partials(hz, amp, 96), i, k;
    int32_t j;
    for (i = 0; i < NSNAIL; i++)
        each[i] = 0.0f;
    for (i = 0; i < n; i++) {                       /* who hears what: a snail to an octave or so */
        float o = 1.15f * fm_log2f(hz[i] / v->shell->root) + 0.3f;
        k = o < 0.0f ? 0u : (uint32_t)(int32_t)o;
        each[k < NSNAIL ? k : NSNAIL - 1u] += amp[i];
    }
    /* drying: a few rows a frame; quick at first, and the last of it hardly ever */
    K.dry += dt * 36.0f;
    while (K.dry >= 1.0f) {
        uint8_t *p = fb + K.row * LOOK_W;
        K.dry -= 1.0f;
        for (j = 0; j < W; j++) {
            uint32_t c = p[j] & 127u;
            if (c > 60u || (c > 9u && (rnd() & 7u) < (c > 26u ? 5u : 2u)))
                p[j] = (uint8_t)(p[j] - (c > 60u ? 1u + (c >> 5) : 1u));
        }
        K.row = K.row + 1u >= LOOK_W ? 0u : K.row + 1u;
    }
    for (i = 0; i < NSNAIL; i++) {
        float sp = (6.0f + 1.3f * (float)i) * (0.45f + 0.9f * (1.0f - K.tide)) * v->vol, c, s, w, step, q;
        /* it smells ahead, to one side and the other: a trail draws it, until it has had enough of trails */
        float l, r, a = K.s[i].h - 0.09f, b = K.s[i].h + 0.09f, reach = 11.0f;
        l = (float)smell(K.s[i].x + cosine(a) * reach, K.s[i].y + sine(a) * reach);
        r = (float)smell(K.s[i].x + cosine(b) * reach, K.s[i].y + sine(b) * reach);
        K.s[i].sat += dt * (K.s[i].sat > 0.0f ? -1.0f : (l + r > 90.0f ? 1.0f : 0.0f));
        if (K.s[i].v > 14.0f) { K.s[i].sat = 9.0f + 9.0f * unit(); K.s[i].v = 0.0f; }
        if (l + r > 90.0f && K.s[i].sat <= 0.0f)
            K.s[i].v += dt;
        q = (r - l) * (1.0f / 300.0f) * (K.s[i].sat > 0.0f ? -0.6f : 1.0f);
        K.s[i].h += fm_clampf(q, -1.0f, 1.0f) * 0.16f * dt * (0.2f + sp * 0.12f);
        wander(i, dt * v->vol, sp, 74.0f + 9.0f * (float)i);
        /* and writes: across its path, as wide as its voice is loud, notched by the beat (in space, never in time) */
        ease(&K.s[i].w, fm_sqrtf(each[i]) * (8.0f + 3.0f * (float)(i & 1u)), dt * 3.0f);
        c = cosine(K.s[i].h);
        s = sine(K.s[i].h);
        w = fm_minf(1.4f + K.s[i].w, 8.0f) * (0.55f + 0.45f * beat);
        for (step = -w - 1.6f; step <= w + 1.6f; step += 0.5f) {       /* laid over what is there, a dark line down each side */
            float e = w - fm_fabsf(step), x = K.s[i].x - s * step, y = K.s[i].y + c * step;
            int32_t ix = (int32_t)x, iy = (int32_t)y;
            if (x >= 0.0f && y >= 0.0f && ix < W && iy < W) {
                uint8_t *p = fb + iy * W + ix;
                float tone = e < 0.0f ? 2.0f : e < 1.3f ? 104.0f : 40.0f + 40.0f * beat - 18.0f * (step > 0.0f ? step / w : 0.0f);
                if (e >= 0.0f || (*p & 127u) < 100u || *p >> 7 != ((i % 3u) == 1u))
                    *p = (uint8_t)((uint32_t)(int32_t)tone | ((i % 3u) == 1u ? 128u : 0u));
            }
        }
    }
}

/* ------------------------------------------------------------------- SAND --- */
static void sand_born(void)
{
    uint32_t i;
    for (i = 0; i < NGRAINS; i++) {
        M.sand.x[i] = (uint16_t)(rnd() >> 16);
        M.sand.y[i] = (uint16_t)(rnd() >> 16);
    }
    for (i = 0; i < 6u; i++) {
        K.m[i].ph = unit();
        K.m[i].a = 0.0f;
        K.m[i].k = 2.0f;
        K.m[i].dir = unit();
    }
}
static void sand(const view_t *v, float dt)
{
    static float hz[96], amp[96];
    uint32_t n = snail_partials(hz, amp, 96), i, j, best;
    float shake, all = 0.0f;
    /* the six loudest things now, each a wave across the plate: the higher, the finer. A new note bends the old wave
     * into its own, so the lines slide rather than jump */
    for (i = 0; i < 6u; i++) {
        best = 0;
        for (j = 0; j < n; j++)
            if (amp[j] > amp[best])
                best = j;
        if (n && amp[best] > 0.002f) {
            float f = hz[best] / v->shell->root, to = 0.9f + 1.15f * fm_log2f(f + 1.0f);
            ease(&K.m[i].a, fm_sqrtf(amp[best]), dt * 0.7f);
            ease(&K.m[i].k, to, dt * 0.35f);
            for (j = 0; j < n; j++)                  /* and its neighbours in pitch are the same voice */
                if (hz[j] > hz[best] * 0.97f && hz[j] < hz[best] * 1.03f && j != best)
                    amp[j] = 0.0f;
            amp[best] = 0.0f;
        } else
            ease(&K.m[i].a, 0.0f, dt * 0.7f);
        K.m[i].dir += dt * 0.0016f * (i & 1u ? 1.0f : -1.0f) * (1.0f + (float)i * 0.3f);
        K.m[i].ph += dt * 0.010f * (i & 2u ? 1.0f : -0.7f);
        all += K.m[i].a;
    }
    for (j = 0; j < 6u; j++) {                      /* the plate, a few rows a frame: how hard it shakes, where */
        uint32_t y = K.row = K.row >= PG ? 0u : K.row + 1u, x;
        for (x = 0; x <= PG; x++) {
            float fx = (float)x / (float)PG - 0.5f, fy = (float)y / (float)PG - 0.5f, z = 0.0f, r;
            fx += 0.10f * sine(fy * 0.9f + 0.13f);   /* a warped plate: no two sides alike */
            fy += 0.08f * sine(fx * 0.7f + 0.41f);
            for (i = 0; i < 6u; i++) {
                float a = K.m[i].dir, u = fx * cosine(a) + fy * sine(a), w = fy * cosine(a) - fx * sine(a);
                z += K.m[i].a * sine(u * K.m[i].k + K.m[i].ph) * cosine(w * K.m[i].k * 0.62f + K.m[i].ph * 0.5f);
            }
            r = fm_fabsf(z) * 2.6f / fm_maxf(all, 0.05f);
            M.sand.plate[y * (PG + 1) + x] = (uint8_t)(int32_t)fm_minf(r * 255.0f, 255.0f);
        }
    }
    wipe();
    shake = (26.0f + 60.0f * (1.0f - K.tide)) * v->vol * fm_minf(dt * 30.0f, 2.0f);
    for (i = 0; i < NGRAINS; i++) {
        uint32_t x = M.sand.x[i], y = M.sand.y[i], r = rnd(), g = ((y * PG) >> 16) * (PG + 1) + ((x * PG) >> 16), a = M.sand.plate[g];
        int32_t dx = (int32_t)M.sand.plate[g + 1] - (int32_t)a, dy = (int32_t)M.sand.plate[g + PG + 1] - (int32_t)a;
        int32_t st = (int32_t)(shake * (float)(a + 16u) * 0.040f);
        int32_t nx = (int32_t)x + (((int32_t)(r & 255u) - 128) * st >> 7) - ((dx * st) >> 9),
                ny = (int32_t)y + (((int32_t)(r >> 8 & 255u) - 128) * st >> 7) - ((dy * st) >> 9);
        if (nx < 0 || nx > 65535 || ny < 0 || ny > 65535) {          /* off the edge: a new one falls anywhere */
            nx = (int32_t)(rnd() >> 16);
            ny = (int32_t)(rnd() >> 16);
        }
        M.sand.x[i] = (uint16_t)nx;
        M.sand.y[i] = (uint16_t)ny;
        {                                            /* where they lie thick it is lighter: a heap, not a line */
            uint8_t *p = fb + ((ny * W) >> 16) * W + ((nx * W) >> 16);
            uint32_t t = *p & 127u;
            t = t ? t + 24u : 44u + (i & 31u);
            *p = (uint8_t)((t > 127u ? 127u : t) | (i % 7u ? *p & 128u : 128u));
        }
    }
}

/* ------------------------------------------------------------------- LIDS --- */
static void lids_born(void)
{
    uint32_t i;
    for (i = 0; i < LG * LG; i++)
        M.lids.f[i] = M.lids.tired[i] = 0.0f;
}
static void lids(const view_t *v, float dt)
{
    int32_t x, y, k;
    uint32_t r;
    for (k = 0; k < 4; k++)
        wander((uint32_t)k, dt, 9.0f, 80.0f);
    for (y = 0; y < LG; y++)
        for (x = 0; x < LG; x++) {
            int32_t i = y * LG + x;
            float px = ((float)x + 0.5f) * (WF / LG), py = ((float)y + 0.5f) * (WF / LG), z = 0.0f, a, b;
            for (k = 0; k < 4; k++) {               /* long things, turning as they go: an arm, a brow, a shoulder */
                float dx = px - K.s[k].x, dy = py - K.s[k].y, c = cosine(K.s[k].h), s = sine(K.s[k].h);
                float u = dx * c + dy * s, w = dy * c - dx * s + 0.006f * u * u * (k & 1 ? 1.0f : -1.0f);
                float q = u * u * 0.00022f + w * w * (k & 1 ? 0.0030f : 0.0013f);
                z += q < 4.0f ? (1.0f - q * 0.25f) * (1.0f - q * 0.25f) * (k == 2 ? -0.7f : 1.0f) : 0.0f;
            }
            ease(&M.lids.f[i], z, dt * 0.9f);
            ease(&M.lids.tired[i], M.lids.f[i], dt * 0.16f);         /* an eye tires of what it looks at: then sees its ghost */
            a = M.lids.f[i] - 0.85f * M.lids.tired[i];
            b = 0.44f + 0.40f * a * (0.75f + 0.5f * K.tide);
            M.lids.tone[y * (LG + 1) + x] = (uint8_t)(int32_t)(fm_clampf(b, 0.0f, 1.0f) * 255.0f);
        }
    for (y = 0; y < LG; y++)
        M.lids.tone[y * (LG + 1) + LG] = M.lids.tone[y * (LG + 1) + LG - 1];
    for (x = 0; x <= LG; x++)
        M.lids.tone[LG * (LG + 1) + x] = M.lids.tone[(LG - 1) * (LG + 1) + x];
    /* the grain: each speck comes or goes by itself, now and then, by how light it is there: nothing moves, all of it does */
    r = rnd() | 1u;
    for (k = 0; k < (int32_t)(150000.0f * dt); k++) {
        uint32_t at, gx, gy, g, tx, ty, t;
        r = r * 1664525u + 1013904223u;
        at = ((r >> 16) * (LOOK_W * LOOK_W)) >> 16;
        gy = at / LOOK_W;
        gx = at - gy * LOOK_W;
        tx = gx * LG * 256u / LOOK_W;
        ty = gy * LG * 256u / LOOK_W;
        g = (ty >> 8) * (LG + 1) + (tx >> 8);
        tx &= 255u;
        ty &= 255u;
        t = (M.lids.tone[g] * (256u - tx) + M.lids.tone[g + 1u] * tx) * (256u - ty)
            + (M.lids.tone[g + LG + 1u] * (256u - tx) + M.lids.tone[g + LG + 2u] * tx) * ty;
        t >>= 16;                                    /* 0..255 */
        {
            uint32_t q = rnd(), n = (q >> 5) & 255u, d = (n * n) >> 8;          /* (more dark than light) */
            uint32_t val = d < t ? 12u + ((t * t * (30u + (n >> 2))) >> 14) : 4u;
            fb[at] = (uint8_t)((val > 127u ? 127u : val) | (t + ((q >> 14) & 63u) < 132u ? 128u : 0u));
        }
    }
    (void)v;
}

/* ----------------------------------------------------------------- outside --- */
uint32_t look_world(uint32_t seed) { return ((seed * 2654435769u) >> 13) % NWORLD; }

static void born(uint32_t seed)
{
    uint32_t i;
    K.seed = seed;
    K.world = look_world(seed);
    K.rng = seed * 747796405u | 1u;
    for (i = 0; i < 4u; i++)
        rnd();
    K.inks = (rnd() >> 9) % 10u;
    K.row = 0;
    K.dry = K.t = 0.0f;
    for (i = 0; i < NSNAIL; i++) {
        K.s[i].x = WF * (0.5f + 0.42f * both());
        K.s[i].y = WF * (0.5f + 0.42f * both());
        K.s[i].h = unit();
        K.s[i].turn = K.s[i].sat = K.s[i].w = K.s[i].v = 0.0f;
    }
    wipe();
    if (K.world == W_FUR) fur_born();
    else if (K.world == W_SAND) sand_born();
    else if (K.world == W_LIDS) lids_born();
}
void look_init(void) { K.seed = 0; K.rng = 1u; }

void look_frame(const view_t *v, float dt)
{
    float still = 1.0f - v->vol, slow;
    dt = fm_minf(dt, 0.12f);
    ease(&K.rest, snail_playing() ? 0.0f : 1.0f, dt * 2.2f);
    if (v->shell->seed != K.seed && (K.rest + v->vol < 0.05f || !K.seed))        /* another shell: taken up in the dark */
        born(v->shell->seed);
    K.idle += dt * (5.0f / 60.0f);
    K.idle -= fm_floorf(K.idle);
    ease(&K.tide, v->tide * v->vol + still * (0.5f - 0.5f * cosine(K.idle)), dt * 5.0f);
    /* light: with the sound; asleep, a third of it, breathing by itself */
    ease(&K.lit, (v->vol * (0.86f + 0.14f * K.tide) + 0.32f * still * K.rest * (0.6f + 0.4f * K.tide)) * (1.0f - 0.12f * v->depth), dt * 1.8f);
    slow = dt * (0.35f + 0.65f * v->vol);
    K.t += slow;
    if (K.world == W_FUR) fur(v, slow);
    else if (K.world == W_TRAILS) trails(v, slow);
    else if (K.world == W_SAND) sand(v, slow);
    else lids(v, slow);
    ink();
}

void look_band(uint16_t *px, uint32_t y0, uint32_t rows)
{
    const uint8_t *p = fb + y0 * LOOK_W, *e = p + rows * LOOK_W;
    while (p < e)
        *px++ = K.lut[*p++];
}
