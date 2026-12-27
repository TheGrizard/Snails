/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the picture. Seven small worlds, one to a shell; each is a thing that behaves, not a pattern that repeats, so
 * nobody (its maker included) knows what it will do next.
 *   FUR     a hide of fine hairs, each an oscillator leaning towards its neighbours as the drone's do; something you
 *           never see goes about underneath, and the nap closes behind it
 *   TRAILS  snails, each a voice of the drone, writing it down as they go: the width of a trail is how loud that voice
 *           was as it passed. They follow one another's trails, as snails do. The old ones dry
 *   SAND    some thousands of grains on a plate shaken by the notes sounding now; they creep to where it is still
 *   LIDS    what is there with the eyes shut: a murk of grain, and faces that nearly come out of it and blur apart
 *   SCRIPT  an alphabet nobody has ever read, grown with the shell; what is said is written down in it. The letters are alive:
 *           they come crawling to spell it, stand there for a while, then get up and go about their business
 *   SLAB    a slab in the dark, and something cutting it: every pluck is a letter cut where it is heard (across is left to right, up is
 *           pitch), with a scratch from the one before in the same line, so that what is drawn in the air can be seen. A low light goes
 *           slowly round it. The slab heals. When all is on its way to one moment (RUNES' knots) it is dragged in, letters and all
 *   MAZE    corridors, from inside, for ever; the walls are slabs too, and things stand about in it that are heard where they stand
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
#define NGRAINS 10900
#define PG 48                                       /* the plate's grid */
#define LG 88                                       /* the lids' */
#define NFEAT 22                                    /* what a face is made of */
#define NLET 54                                     /* letters alive */
enum { LOOSE, CALLED, SET };
typedef struct { float x, y, h, gx, gy, ph, m, wet, stay, slur, k[NJ]; uint8_t c, v, tail, alt, is, row, mark, pad; } letter_t;
#define NDAB 48                                     /* cuts being made, and those a scratch may still start from */
typedef struct { float x, y, t, size, deep, wide, c, s; uint32_t born; int32_t to; uint16_t thread; uint8_t letter, on, wall; } cut_t;
typedef struct { cut_t d[NDAB]; int8_t rx[NLETTER][NJ * 2 + 1], ry[NLETTER][NJ * 2 + 1]; } cuts_t;     /* and the letters, each brought to one size about its middle */
#define TW 128                                      /* the maze: a wall's own slab, so many dots each way */
#define NWALL 2
#define MZ 32                                       /* so many blocks round; what goes out at one side comes in at the other */
typedef struct { float x, y, spin, turn, lit; uint8_t letter, on; } thing_t;
static LK_POOL union {
    struct { float th[HN * HN], own[HN * HN]; int8_t jx[HN * HN], jy[HN * HN]; } fur;
    struct { uint16_t x[NGRAINS], y[NGRAINS]; uint8_t plate[(PG + 1) * (PG + 1)]; } sand;
    struct { uint16_t f[LG * LG], tired[LG * LG]; uint8_t tone[(LG + 1) * (LG + 1)], to[LG * LG]; } lids;
    struct {
        letter_t l[NLET];
        float kap[NLETTER][NJ], ang[NLETTER];                                  /* how each sound's letter bends, joint by joint; which way it starts */
        uint8_t stain[LOOK_W * LOOK_W / 2u];                         /* what letters leave behind where they stood: four bits a dot */
    } script;
    cuts_t marks;                                   /* (its slab is fb itself: how high, 128 where nothing has touched it) */
    struct { cuts_t c; uint8_t wall[NWALL][TW * TW], floor[64 * 64], map[MZ * MZ]; thing_t th[NPLACE]; float z[LOOK_W]; int16_t bot[LOOK_W]; } maze;
} M;
static struct {
    uint16_t lut[256];
    uint32_t seed, world, rng, row, inks;
    float lit, rest, tide, idle, t, dry;
    struct { float x, y, h, turn, sat, w, v, gone; } s[NSNAIL];       /* a creature: where, heading, its turning, tired of trails */
    struct { float kx, ky, ph, a, to, k, dir; } m[6];           /* the plate's waves */
    struct { float t, rise, hold, melt, gap, z, x, y, turn, tip, lean, wide, jaw, brow, mouth, seed, veil, stray, half; float d[NFEAT][2], late[NFEAT], own[NFEAT][3]; int on; } face[2];
    uint32_t lrow;                                              /* the lids' next row */
    struct { uint8_t under[23 * 23]; int32_t x, y, w, h; } cap[NSNAIL];        /* a snail's round front, and what it lies on */
    float px, py, nib, due;                                     /* the script: where the next letter goes, the slant of its pen */
    uint32_t line, dir, srow, over, strung;
    float drag, sun;                                            /* the slab: how far it is dragged in, and where its light stands */
    uint32_t nborn;
    int32_t bx, by, din, dout;                           /* the maze: the block we are in, the way we came and are going (0 along x, 1 y, 2 back, 3 up) */
    float along, head, tilt, blur, pan, mx, my;
    int32_t pick;                                               /* the picture chosen (GLO), or -1: the shell's own */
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
static float smooth_(float t) { return t * t * (3.0f - 2.0f * t); }
static int32_t clamp_(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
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
/* A snail is round in front. The front is laid over the picture and lifted off again before it moves, so what it leaves
 * behind is only the trail */
static void caps_off(void)
{
    int32_t k, x, y;
    for (k = NSNAIL - 1; k >= 0; k--) {
        for (y = 0; y < K.cap[k].h; y++)
            for (x = 0; x < K.cap[k].w; x++)
                fb[(K.cap[k].y + y) * W + K.cap[k].x + x] = K.cap[k].under[y * 23 + x];
        K.cap[k].w = K.cap[k].h = 0;
    }
}
/* slime: round across, wet, and lit low from one side. at: -1 .. 1 across it; nx ny: which way across is; e: how far in from its edge */
#define LX (-0.62f)
#define LY (-0.78f)
static uint32_t wet(float at, float nx, float ny, float e, float beat, int32_t x, int32_t y)
{
    float up, l, tone;
    if (e < 0.0f)
        return 2u;
    at = fm_clampf(at, -1.0f, 1.0f);
    up = fm_sqrtf(1.0f - at * at);
    l = at * (nx * LX + ny * LY) * 0.80f + up * 0.55f;
    tone = 15.0f + 62.0f * fm_maxf(l, 0.0f) + 13.0f * beat;
    if (l > 0.80f)                                          /* where it shines */
        tone += (l - 0.80f) * 260.0f;
    tone += (float)((((uint32_t)x * 7u + (uint32_t)y * 13u) ^ ((uint32_t)x * (uint32_t)y)) & 7u) - 3.5f;      /* and is not quite smooth */
    return (uint32_t)(int32_t)fm_clampf(e < 1.0f ? tone * 0.75f : tone, 6.0f, 126.0f);
}
static void cap_on(uint32_t i, float w, uint32_t second)
{
    float c = cosine(K.s[i].h), s = sine(K.s[i].h), r = fm_minf(w + 1.6f, 10.5f), cx = K.s[i].x, cy = K.s[i].y;
    int32_t x0 = (int32_t)(cx - r), y0 = (int32_t)(cy - r), x1 = (int32_t)(cx + r) + 1, y1 = (int32_t)(cy + r) + 1, x, y;
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > W ? W : x1;
    y1 = y1 > W ? W : y1;
    if (x1 <= x0 || y1 <= y0 || x1 - x0 > 23 || y1 - y0 > 23)
        return;
    K.cap[i].x = x0;
    K.cap[i].y = y0;
    K.cap[i].w = x1 - x0;
    K.cap[i].h = y1 - y0;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) {
            uint8_t *p = fb + y * W + x;
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, a = dx * c + dy * s, e = w - fm_sqrtf(dx * dx + dy * dy + 1e-6f);
            K.cap[i].under[(y - y0) * 23 + x - x0] = *p;
            if (a > -0.6f && e > -1.6f)
            {
                float q = fm_sqrtf(dx * dx + dy * dy + 1e-6f);
                *p = (uint8_t)(wet(q / w, dx / q, dy / q, e, 1.0f, x, y) | second);
            }
        }
}
static void trails(const view_t *v, float dt)
{
    static float hz[96], amp[96];
    float each[NSNAIL], full[NSNAIL], beat = 0.5f + 0.5f * cosine(K.t * v->beat);
    uint32_t n = snail_partials(hz, amp, 96), i, k;
    int32_t j;
    for (i = 0; i < NSNAIL; i++)
        each[i] = 0.0f;
    for (i = 0; i < n; i++) {                       /* who hears what: a snail to an octave or so */
        float o = 1.15f * fm_log2f(hz[i] / v->shell->root) + 0.3f;
        k = o < 0.0f ? 0u : (uint32_t)(int32_t)o;
        each[k < NSNAIL ? k : NSNAIL - 1u] += amp[i];
    }
    caps_off();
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
        w = fm_minf(1.4f + K.s[i].w, 8.0f);
        full[i] = w;
        K.s[i].gone += sp * dt * v->vol;
        if (K.s[i].gone < w) {                           /* and round where it set out */
            q = 1.0f - K.s[i].gone / w;
            w *= fm_sqrtf(fm_maxf(1.0f - q * q, 0.02f));
        }
        w *= 0.55f + 0.45f * beat;
        for (step = 1.0f; step < 4.5f; step += 0.7f) {       /* its shadow, on whatever lies there, away from the light */
            float far_ = w * (fm_fabsf(s * LX - c * LY)) + step, x = K.s[i].x - LX * far_, y = K.s[i].y - LY * far_;
            int32_t ix = (int32_t)x, iy = (int32_t)y;
            if (x >= 0.0f && y >= 0.0f && ix < W && iy < W) {
                uint8_t *p = fb + iy * W + ix;
                uint32_t v_ = *p & 127u;
                if (v_ > 12u)
                    *p = (uint8_t)((*p & 128u) | (v_ - ((v_ - 8u) >> (step < 2.6f ? 2 : 3))));
            }
        }
        for (step = -w - 1.6f; step <= w + 1.6f; step += 0.5f) {       /* laid over what is there, a dark line down each side */
            float e = w - fm_fabsf(step), x = K.s[i].x - s * step, y = K.s[i].y + c * step;
            int32_t ix = (int32_t)x, iy = (int32_t)y;
            if (x >= 0.0f && y >= 0.0f && ix < W && iy < W) {
                uint8_t *p = fb + iy * W + ix;
                if (e >= 0.0f || (*p & 127u) < 100u || *p >> 7 != ((i % 3u) == 1u))
                    *p = (uint8_t)(wet(step / w, -s, c, e, beat, ix, iy) | ((i % 3u) == 1u ? 128u : 0u));
            }
        }
    }
    for (i = 0; i < NSNAIL; i++)
        if (K.s[i].gone > 1.0f)
            cap_on(i, fm_minf(full[i], 1.0f + K.s[i].gone), (i % 3u) == 1u ? 128u : 0u);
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
static void sand_light(void);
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
        int32_t st = (int32_t)(shake * (float)(a + 34u) * 0.036f);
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
            uint32_t in = i % 9u ? 0u : 128u;
            t = t ? t + 15u : 24u + (i & 15u);
            *p = (uint8_t)((t > 127u ? 127u : t) | (*p & 128u) | in);
            if (p + W + 1 < fb + W * W) {            /* and the dust round it: a grain is a little more than a dot */
                p[1] = (uint8_t)((p[1] & 127u) < 100u ? p[1] + 9u : p[1]);
                p[W] = (uint8_t)((p[W] & 127u) < 100u ? p[W] + 7u : p[W]);
                p[W + 1] = (uint8_t)((p[W + 1] & 127u) < 100u ? p[W + 1] + 5u : p[W + 1]);
            }
        }
    }
    sand_light();
}

/* the heaps in a low light: a grain with none beyond it is lit, one behind a heap is in its shade; and heaps throw shade on the plate */
static void sand_light(void)
{
    static uint8_t above[W];
    uint32_t x, y;
    for (x = 0; x < W; x++)
        above[x] = 0u;
    for (y = 0; y < W; y++) {
        uint8_t *p = fb + y * W, corner = 0u, left = 0u;
        for (x = 0; x < W; x++) {
            uint32_t c = p[x], t = c & 127u, b = (uint32_t)((above[x] & 127u) + (corner & 127u) + (left & 127u));
            corner = above[x];
            above[x] = (uint8_t)c;
            left = (uint8_t)c;
            if (t) {
                int32_t v = (int32_t)t + 26 + ((int32_t)t >> 1) - (int32_t)(b * 5u >> 4);
                p[x] = (uint8_t)((uint32_t)clamp_(v, 14, 127) | (c & 128u));
            } else if (b > 90u)
                p[x] = 5u;
        }
    }
}

/* ------------------------------------------------------------------- LIDS --- */
/* A face is a landscape: soft hills and hollows on a skull, and one low light across them. No outline is ever drawn; it is
 * there only where the light catches it. x, y, how wide, how tall, how high (- a hollow), how far forward it stands */
static const int8_t FEAT[NFEAT][6] = {
    {0, -8, 35, 46, 62, 0}, {0, 42, 23, 25, 24, 4},                             /* the skull, the jaw */
    {-25, -27, 14, 6, 11, 16}, {25, -27, 14, 6, 11, 16},                        /* the brows */
    {-25, -13, 12, 9, -25, 10}, {25, -13, 12, 9, -25, 10},                      /* the sockets */
    {-25, -11, 8, 5, 10, 14}, {25, -11, 8, 5, 10, 14},                          /* the lids, shut */
    {0, -8, 5, 18, 15, 24}, {0, 13, 8, 7, 19, 30}, {-7, 17, 4, 4, 6, 22}, {7, 17, 4, 4, 6, 22},      /* the nose */
    {-34, 9, 13, 11, 12, 8}, {34, 9, 13, 11, 12, 8}, {-28, 35, 9, 13, -11, 6}, {28, 35, 9, 13, -11, 6},      /* the cheeks */
    {0, 25, 7, 5, -6, 22}, {0, 32, 14, 5, 12, 22}, {0, 40, 17, 4, -24, 20}, {0, 48, 12, 5, 14, 20},   /* the mouth */
    {0, 56, 10, 4, -7, 16}, {0, 66, 12, 9, 16, 16},                             /* and the chin */
};
static void face_new(uint32_t k, float gap)
{
    uint32_t i;
    K.face[k].on = 1;
    K.face[k].t = -gap;
    K.face[k].rise = 9.0f + 6.0f * unit();
    K.face[k].hold = 2.5f + 4.0f * unit();
    K.face[k].melt = 10.0f + 8.0f * unit();
    K.face[k].z = 1.05f + 0.85f * unit() * unit();             /* how near: some fill the dark, and don't fit it */
    K.face[k].x = both() * (22.0f + 34.0f * (K.face[k].z - 1.0f));
    K.face[k].y = both() * (14.0f + 30.0f * (K.face[k].z - 1.0f));
    K.face[k].turn = both() * 0.95f;                          /* looking past you, one way or the other */
    K.face[k].tip = both() * 0.095f;
    K.face[k].wide = 0.88f + 0.24f * unit();
    K.face[k].jaw = 0.86f + 0.30f * unit();
    K.face[k].brow = 0.6f + 0.8f * unit();
    K.face[k].mouth = 0.6f + 0.9f * unit();
    K.face[k].lean = both();
    K.face[k].seed = unit();
    K.face[k].veil = unit() * unit() + 0.12f;                                  /* how far from clear it stays, even at its clearest */
    /* It is a shape first, and a face only nearly: its parts never quite find their places, some are missing, and one side of
     * it is hardly there. One in four strays so far that it is only a shape */
    K.face[k].stray = unit() < 0.25f ? 1.6f : 0.75f + 0.45f * unit();
    K.face[k].half = both();
    for (i = 0; i < NFEAT; i++) {
        float side = (float)FEAT[i][0] * (1.0f / 34.0f) * (K.face[k].half < 0.0f ? -1.0f : 1.0f), there = i < 2u ? 1.0f : 1.15f - 0.75f * unit();
        K.face[k].own[i][0] = both() * (i < 2u ? 9.0f : 11.0f) * K.face[k].stray;
        K.face[k].own[i][1] = both() * (i < 2u ? 8.0f : 9.0f) * K.face[k].stray;
        K.face[k].own[i][2] = there * (1.0f - 0.55f * fm_clampf(side, 0.0f, 1.0f)) * (i > 1u && unit() < 0.16f * K.face[k].stray ? 0.1f : 1.0f);
    }
    for (i = 0; i < NFEAT; i++) {                             /* where each part goes when it comes apart, and when */
        K.face[k].d[i][0] = both() * 46.0f + K.face[k].lean * 26.0f;
        K.face[k].d[i][1] = both() * 34.0f + 12.0f;
        K.face[k].late[i] = unit();
    }
}
static void lids_born(void)
{
    uint32_t i;
    for (i = 0; i < LG * LG; i++) {
        M.lids.f[i] = M.lids.tired[i] = 60u << 8;
        M.lids.to[i] = 60u;
    }
    K.lrow = 0;
    face_new(0, 3.0f);
    face_new(1, 24.0f);
}
/* a face as it is this moment: every part of it placed, spread and weighed, ready for the light. 0: nothing of it to see */
typedef struct { float x, y, ax, ay, h, rx; } part_t;
static float face_now(uint32_t k, part_t *p)
{
    float t = K.face[k].t, up_ = fm_clampf(t / K.face[k].rise, 0.0f, 1.0f),
          off = fm_clampf((t - K.face[k].rise - K.face[k].hold) / K.face[k].melt, 0.0f, 1.0f);
    float ca = cosine(K.face[k].tip + 0.012f * sine(K.t * 0.019f + K.face[k].seed)), sa = sine(K.face[k].tip + 0.012f * sine(K.t * 0.019f + K.face[k].seed));
    float turn = K.face[k].turn + 0.22f * sine(K.t * 0.014f + K.face[k].seed), z = K.face[k].z * (1.0f + 0.04f * K.tide + 0.10f * off);
    uint32_t i;
    if (t <= 0.0f || off >= 1.0f)
        return 0.0f;
    for (i = 0; i < NFEAT; i++) {
        const int8_t *f = FEAT[i];
        /* each part comes into focus in its own time, and goes out of it in its own time */
        float in = fm_clampf(up_ * 1.7f - 0.7f * K.face[k].late[i], 0.0f, 1.0f), out = fm_clampf(off * 1.6f - 0.6f * (1.0f - K.face[k].late[i]), 0.0f, 1.0f);
        float blur, x = (float)f[0] * K.face[k].wide, y = (float)f[1], rx = (float)f[2], ry = (float)f[3], h = (float)f[4], bx, by, px;
        in = in * in * (3.0f - 2.0f * in);
        out *= out * (2.0f - out);
        blur = 4.6f + 5.0f * K.face[k].veil + 34.0f * (1.0f - in) + 40.0f * out;
        if (i == 1u || i > 19u)
            y = 20.0f + (y - 20.0f) * K.face[k].jaw;
        if (i == 2u || i == 3u)
            h *= K.face[k].brow;
        if (i > 15u && i < 20u)
            rx *= 0.7f + 0.3f * K.face[k].mouth;
        if (i == 18u)
            ry *= 0.7f + 0.8f * K.face[k].mouth;
        x = x * (1.0f - 0.16f * turn * turn) + turn * (float)f[5] * 0.62f;          /* turned: what stands forward goes further */
        h *= K.face[k].own[i][2];
        x += K.face[k].own[i][0];
        y += K.face[k].own[i][1];
        x += K.face[k].d[i][0] * out + (1.0f - in) * K.face[k].d[i][0] * -0.35f;
        y += K.face[k].d[i][1] * out + (1.0f - in) * 10.0f;
        bx = fm_sqrtf(rx * rx + blur * blur);
        by = fm_sqrtf(ry * ry + blur * blur * (1.0f + 1.2f * out));                  /* (it runs downwards as it goes) */
        h *= rx * ry / (bx * by) * (1.0f + 0.5f * out);
        px = x * ca - y * sa;
        p[i].x = WF * 0.5f + K.face[k].x + px * z;
        p[i].y = WF * 0.5f + K.face[k].y + (x * sa + y * ca) * z;
        p[i].ax = 1.0f / (bx * bx * z * z);
        p[i].ay = 1.0f / (by * by * z * z);
        p[i].h = h * z;
        p[i].rx = 2.0f * by * z;
    }
    return up_ * up_ * (3.0f - 2.0f * up_) * (1.0f - off * off * off) * (0.88f - 0.20f * K.face[k].veil);
}
static void lids(const view_t *v, float dt)
{
    static part_t part[2][NFEAT];
    float show[2], lx, ly, spread[2];
    int32_t x, y, k, i, row;
    uint32_t r, n;
    for (k = 0; k < 2; k++) {
        K.face[k].t += dt;
        if (K.face[k].t > K.face[k].rise + K.face[k].hold + K.face[k].melt)
            face_new((uint32_t)k, 2.0f + 11.0f * unit());    /* nothing for a while; or the other, coming up through it */
        show[k] = face_now((uint32_t)k, part[k]);
        spread[k] = 6.0f + 8.0f * K.face[k].veil + 2.0f * sine(K.t * 0.037f + K.face[k].seed) + 40.0f * fm_clampf((K.face[k].t - K.face[k].rise - K.face[k].hold) / K.face[k].melt, 0.0f, 1.0f)
                    + 16.0f * (1.0f - fm_clampf(K.face[k].t / K.face[k].rise, 0.0f, 1.0f));
    }
    for (k = 0; k < 4; k++)
        wander((uint32_t)k, dt, 8.0f, 84.0f);
    lx = cosine(0.56f + 0.10f * sine(K.t * 0.0113f));         /* the light goes slowly from one side to over the brow */
    ly = sine(0.56f + 0.10f * sine(K.t * 0.0113f));
    for (row = 0; row < 6; row++) {                          /* a few rows a frame: all of it moves slowly */
        y = (int32_t)K.lrow;
        K.lrow = K.lrow + 1u >= LG ? 0u : K.lrow + 1u;
        for (x = 0; x < LG; x++) {
            float px = ((float)x + 0.5f) * (WF / LG), py = ((float)y + 0.5f) * (WF / LG), z = 0.0f, tone;
            for (k = 0; k < 4; k++) {                        /* the murk: long soft things, turning as they go */
                float dx = px - K.s[k].x, dy = py - K.s[k].y, c = cosine(K.s[k].h), s = sine(K.s[k].h);
                float u = dx * c + dy * s, w = dy * c - dx * s + 0.006f * u * u * (k & 1 ? 1.0f : -1.0f);
                float q = u * u * 0.00020f + w * w * (k & 1 ? 0.0026f : 0.0011f);
                z += q < 4.0f ? (1.0f - q * 0.25f) * (1.0f - q * 0.25f) * (k == 2 ? -0.7f : 1.0f) : 0.0f;
            }
            tone = 0.25f + 0.17f * z;
            for (k = 0; k < 2; k++) {
                float h = 0.0f, gx = 0.0f, gy = 0.0f, m, l, wx, wy, e;
                if (show[k] <= 0.004f)
                    continue;
                /* seen as through moving water; the more it goes, the more it runs. And seen twice, the two drawing apart */
                wx = px + spread[k] * sine(py * 0.0061f + K.t * 0.031f + K.face[k].seed) * 0.8f;
                wy = py + spread[k] * sine(px * 0.0052f - K.t * 0.024f + K.face[k].seed * 2.0f) * 0.6f;
                for (e = -1.0f; e < 2.0f; e += 2.0f) {
                    float ex = wx + e * spread[k] * 0.52f, ey = wy + e * spread[k] * 0.20f * K.face[k].lean;
                    for (i = 0; i < NFEAT; i++) {
                        const part_t *p = &part[k][i];
                        float dy = ey - p->y, dx, q;
                        if (dy > p->rx || dy < -p->rx)
                            continue;
                        dx = ex - p->x;
                        q = 1.0f - 0.25f * (dx * dx * p->ax + dy * dy * p->ay);
                        if (q > 0.0f) {
                            h += q * q * p->h;
                            gx -= q * dx * p->ax * p->h;
                            gy -= q * dy * p->ay * p->h;
                        }
                    }
                }
                h *= 0.5f;
                gx *= 0.5f;
                gy *= 0.5f;
                l = (gx * lx + gy * ly) * -1.0f;             /* turned to the light, or from it */
                l = 0.35f + 0.56f * l / fm_sqrtf(1.0f + 0.75f * l * l) + 0.0032f * (h - 40.0f);
                m = fm_clampf(h * 0.032f - 0.12f, 0.0f, 1.0f);
                m = m * m * (3.0f - 2.0f * m) * show[k];
                tone += (fm_clampf(l, 0.04f, 0.98f) - tone) * m * 0.88f;
            }
            M.lids.to[y * LG + x] = (uint8_t)(int32_t)(fm_clampf(tone, 0.0f, 1.0f) * 255.0f);
        }
    }
    r = (uint32_t)(int32_t)(fm_minf(dt * 2.2f, 1.0f) * 256.0f);
    n = (uint32_t)(int32_t)(fm_minf(dt * 0.13f, 1.0f) * 65536.0f);
    for (i = 0; i < LG * LG; i++) {
        int32_t f = (int32_t)M.lids.f[i], g = (int32_t)M.lids.tired[i], a;
        f += (((int32_t)M.lids.to[i] << 8) - f) * (int32_t)r >> 8;
        g += ((f - g) >> 2) * (int32_t)(n >> 2) >> 12;       /* an eye tires of what it looks at: then sees its ghost */
        M.lids.f[i] = (uint16_t)f;
        M.lids.tired[i] = (uint16_t)g;
        a = (f - ((g - (62 << 8)) * 3 >> 3)) >> 8;
        M.lids.tone[(i / LG) * (LG + 1) + i % LG] = (uint8_t)clamp_(a, 0, 255);
    }
    for (y = 0; y < LG; y++)
        M.lids.tone[y * (LG + 1) + LG] = M.lids.tone[y * (LG + 1) + LG - 1];
    for (x = 0; x <= LG; x++)
        M.lids.tone[LG * (LG + 1) + x] = M.lids.tone[(LG - 1) * (LG + 1) + x];
    /* the grain: each speck comes or goes by itself, now and then, by how light it is there: nothing moves, all of it does */
    r = rnd() | 1u;
    for (k = 0; k < (int32_t)(220000.0f * dt); k++) {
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
            uint32_t q = rnd(), dark = (q >> 5) & 255u, d = (dark * dark) >> 8;          /* (more dark than light) */
            /* (no two flecks quite one shade: the screen has so few this dark that they would all change tint at once) */
            uint32_t val = (d < t ? 9u + ((t * t * (30u + (dark >> 2))) >> 14) : 0u) + ((q >> 22) & 7u);
            fb[at] = (uint8_t)((val > 127u ? 127u : val) | (t + ((q >> 14) & 63u) < 124u ? 128u : 0u));
        }
    }
    (void)v;
}

/* ----------------------------------------------------------------- outside --- */
/* ----------------------------------------------------------------- SCRIPT --- */
static void script_line(uint32_t n)                 /* the pen goes to the head of a line; whoever still stands there gets up */
{
    uint32_t i;
    K.line = n;
    for (i = 0; i < NLET; i++)
        if (M.script.l[i].is == SET && M.script.l[i].row == n)
            M.script.l[i].stay = 0.4f * unit();
    if (K.dir == 2u) {                              /* columns, from the right */
        K.px = WF - 28.0f - (float)n * 37.0f;
        K.py = 24.0f;
    } else {
        K.px = K.dir == 1u || (K.dir == 3u && (n & 1u)) ? WF - 24.0f : 24.0f;
        K.py = 28.0f + (float)n * 37.0f;
    }
}
static void script_born(void)
{
    uint32_t i, j;
    shell_letters(K.seed, M.script.kap, M.script.ang);      /* (the same letters RUNES' strings are bent into) */
    for (i = 0; i < sizeof M.script.stain; i++)
        M.script.stain[i] = 0u;
    for (i = 0; i < NLET; i++) {
        letter_t *l = &M.script.l[i];
        l->x = WF * unit();
        l->y = WF * unit();
        l->h = unit();
        l->ph = unit();
        l->m = 1.0f;
        l->wet = l->stay = l->slur = 0.0f;
        l->c = (uint8_t)(8u + (rnd() >> 9) % 12u);
        l->v = (uint8_t)((rnd() >> 9) & 7u);
        l->alt = (uint8_t)(8u + (rnd() >> 9) % 12u);
        l->tail = l->row = l->mark = 0u;
        l->is = LOOSE;
        for (j = 0; j < NJ; j++)
            l->k[j] = M.script.kap[l->c][j];
    }
    K.nib = 0.08f + 0.22f * unit();
    K.dir = (rnd() >> 9) & 3u;                      /* left to right, right to left, down in columns, or there and back as an ox ploughs */
    K.due = 0.0f;
    K.srow = K.over = K.strung = 0;
    script_line((rnd() >> 9) % 4u);
    {
        said_t q;
        while (snail_said(&q))                       /* (what was said while nobody was writing is gone) */
            ;
    }
}
static void script_write(const said_t *q)
{
    uint32_t i, best = 0;
    float lo = 1.0e9f;
    letter_t *l;
    if (q->again) {                                  /* the same thing again: nothing new is written, but what is there is misread a little more each time */
        uint32_t found = 0;
        for (i = 0; i < NLET; i++) {
            l = &M.script.l[i];
            if (l->is != LOOSE && l->c == (q->c < 20u ? q->c : q->v) && l->v == q->v && l->mark) {
                if (q->again == 1u)
                    l->slur += 0.085f;
                l->wet = fm_minf(l->wet + 0.12f, 0.8f);
                l->stay = fm_maxf(l->stay, 9.0f);
                if (l->slur >= 1.0f) {
                    l->slur = 0.0f;
                    l->alt = (uint8_t)(8u + (rnd() >> 9) % 12u);
                }
                found = 1;
            }
        }
        if (found) {
            K.over = 1u;
            return;
        }
    }
    for (i = 0; i < NLET; i++) {                     /* who comes? the nearest, but one that was this letter before will come from further */
        float dx, dy, c;
        l = &M.script.l[i];
        if (l->is == CALLED || l->row >= 90u)
            continue;
        dx = l->x - K.px;
        dy = l->y - K.py;
        c = fm_sqrtf(dx * dx + dy * dy) - (l->c == q->c ? 70.0f : 0.0f) + (l->is == SET ? 400.0f + 12.0f * l->stay : 0.0f);
        if (c < lo) {
            lo = c;
            best = i;
        }
    }
    if (lo > 1.0e8f)
        return;
    l = &M.script.l[best];
    l->is = CALLED;
    l->c = q->c < 20u ? q->c : q->v;                 /* (a bare vowel has a letter of its own) */
    l->v = q->v;
    l->tail = q->k < 20u;
    l->alt = (uint8_t)(8u + (rnd() >> 9) % 12u);
    l->slur = 0.0f;
    if (!q->again && K.over)                         /* something new is being said: what was repeated is let be */
        for (i = 0; i < NLET; i++)
            M.script.l[i].mark = 0u;
    K.over = 0u;
    l->mark = 1u;
    l->gx = K.px;
    l->gy = K.py;
    if (K.dir == 2u)
        l->gx += 4.0f * sine(K.py * 0.0035f + (float)K.line * 0.17f);
    else
        l->gy += 4.0f * sine(K.px * 0.0035f + (float)K.line * 0.17f);
    l->row = (uint8_t)K.line;
    l->stay = 15.0f + 9.0f * unit();
    l->wet = 1.0f;
    {   /* the pen moves on */
        float on = 24.0f + (q->end ? 11.0f : 0.0f);
        if (K.dir == 2u)
            K.py += on + 3.0f;
        else
            K.px += K.dir == 1u || (K.dir == 3u && (K.line & 1u)) ? -on : on;
        if (K.px < 18.0f || K.px > WF - 18.0f || K.py > WF - 18.0f)
            script_line(K.line >= 5u ? 0u : K.line + 1u);
    }
}
static void blot(float cx, float cy, float r, float tone, uint32_t second)
{
    int32_t x0 = (int32_t)(cx - r - 0.5f), y0 = (int32_t)(cy - r - 0.5f), x1 = (int32_t)(cx + r + 1.5f), y1 = (int32_t)(cy + r + 1.5f), x, y;
    if (cx < -4.0f || cy < -4.0f || cx > WF + 4.0f || cy > WF + 4.0f)
        return;
    {   /* (how far in from the edge, near enough, without a root) */
        float R = r + 0.5f, k = 0.5f / R * tone;
        x0 = x0 < 0 ? 0 : x0;
        y0 = y0 < 0 ? 0 : y0;
        x1 = x1 > W - 1 ? W - 1 : x1;
        y1 = y1 > W - 1 ? W - 1 : y1;
        for (y = y0; y <= y1; y++) {
            float dy = (float)y + 0.5f - cy, rest = R * R - dy * dy;
            uint8_t *p = fb + y * W;
            if (rest <= 0.0f)
                continue;
            for (x = x0; x <= x1; x++) {
                float dx = (float)x + 0.5f - cx, e = (rest - dx * dx) * k;
                if (e > 0.0f) {
                    uint32_t t = (uint32_t)(int32_t)fm_minf(e, tone);
                    if (t > (p[x] & 127u))
                        p[x] = (uint8_t)(t | second);
                }
            }
        }
    }
}
/* the four strings the letters make when a word has become a chord: how high, and how steep */
static float string_y(uint32_t n, float x, float *slope)
{
    float k = 0.0016f * (float)(n + 2u), t = x * k + K.t * 0.045f * (float)(n + 1u) * (n & 1u ? -1.0f : 1.0f), a = 15.0f - 2.2f * (float)n;
    *slope = a * k * cosine(t);                      /* (in turns, near enough, for a slope so small) */
    return 46.0f + 49.0f * (float)n + a * sine(t);
}
static float turn_to(float from, float to)           /* the shorter way round, in turns */
{
    float d = to - from;
    return d - fm_floorf(d + 0.5f);
}
static void letter(letter_t *l, const view_t *v, int leave)          /* drawn; or, leaving, pressed into the page */
{
    float x[NJ + 1], y[NJ + 1], th[NJ + 1], a, cx = 0.0f, cy = 0.0f, m = l->m, step = (2.55f + 0.65f * m) * (1.0f + 0.22f * v->melt * (1.0f - m)), flat = 0.80f * v->melt * (1.0f - m);
    float slope = 0.0f, ox, oy, tone = (44.0f + 6.0f * (1.0f - m) + 26.0f * (1.0f - m) * (1.0f - m)) + 26.0f * l->wet * (1.0f - m) * (1.0f - m);
    uint32_t second = m > 0.5f ? 128u : 0u;
    int32_t j, q;
    if (l->row >= 90u)
        (void)string_y(l->row - 90u, l->x, &slope);
    a = M.script.ang[l->c] * (1.0f - flat) + slope * flat;
    a = l->h + 0.5f + turn_to(l->h + 0.5f, a) * (1.0f - m);        /* (a crawler is drawn from its head back) */
    x[0] = y[0] = 0.0f;
    for (j = 0; j < NJ; j++) {
        float crawl = 0.092f * sine(l->ph - (float)j * 0.115f), bend = l->k[j] * (1.0f - 0.82f * m) * (1.0f - flat) + crawl * m
                    ;
        if (l->tail && j > NJ - 4)
            bend += 0.16f * (1.0f - m) * (1.0f - flat);
        a += bend;
        th[j] = a;
        x[j + 1] = x[j] + cosine(a) * step;
        y[j + 1] = y[j] + sine(a) * step;
        cx += x[j + 1];
        cy += y[j + 1];
    }
    th[NJ] = a;
    ox = l->x - cx * (1.0f / (float)NJ) * (1.0f - m);
    oy = l->y - cy * (1.0f / (float)NJ) * (1.0f - m);
    if (leave) {
        for (j = 0; j <= NJ; j++) {
            int32_t ix = (int32_t)(ox + x[j]), iy = (int32_t)(oy + y[j]);
            for (q = 0; q < 9; q++) {
                int32_t px = ix + q % 3 - 1, py = iy + q / 3 - 1;
                if (px >= 0 && py >= 0 && px < W && py < W) {
                    uint8_t *s = &M.script.stain[(py * W + px) >> 1];
                    *s = (uint8_t)(px & 1 ? (*s & 15u) | 0x90u : (*s & 0xF0u) | 0x09u);
                }
            }
        }
        return;
    }
    for (j = 0; j < NJ; j++) {
        float nib = 0.80f + 1.75f * fm_fabsf(sine(th[j] - K.nib)), body = (j == 1 ? 3.0f : 2.6f) - 0.16f * (float)j, r = nib + (body - nib) * m;
        blot(ox + x[j], oy + y[j], r, tone, second);
        blot(ox + 0.5f * (x[j] + x[j + 1]), oy + 0.5f * (y[j] + y[j + 1]), r, tone, second);
    }
    /* its vowel rides on it: over it, under it, beside it; on a crawler it runs along behind */
    if (l->c > 7u) {
        static const int8_t AT[8][4] = {{0, -16, 0, 0}, {-4, -16, 4, -16}, {0, 16, 0, 0}, {-4, 16, 4, 16}, {-4, -15, 3, -18}, {13, -10, 0, 0}, {-13, 10, 0, 0}, {0, -16, 0, 16}};
        float f = 1.0f - m, bx = ox + x[NJ] + cosine(a) * 4.0f, by = oy + y[NJ] + sine(a) * 4.0f;
        for (q = 0; q < 2; q++) {
            float qx = (float)AT[l->v & 7u][q * 2], qy = (float)AT[l->v & 7u][q * 2 + 1];
            if (q && qx == 0.0f && qy == 0.0f)
                break;
            blot(bx + (l->x + qx - bx) * f + (float)q * m * 3.0f, by + (l->y + qy - by) * f, 1.75f - 0.5f * m, tone * (1.0f - flat), second);
        }
    }
}
/* the page, with what is left on it of everything that was ever put there; it wears away, some rows a frame */
static void page(uint8_t *stain, uint32_t rows, uint32_t slow)
{
    uint32_t i, j;
    for (i = 0; i < LOOK_W * LOOK_W / 2u; i++) {
        uint32_t s = stain[i];
        fb[2u * i] = (uint8_t)((s & 15u) * 2u);
        fb[2u * i + 1u] = (uint8_t)((s >> 4) * 2u);
    }
    for (j = 0; j < rows; j++) {
        uint8_t *p = stain + K.srow * (LOOK_W / 2u);
        for (i = 0; i < LOOK_W / 2u; i++) {
            uint32_t s = p[i], r = s ? rnd() : 1u;
            if ((s & 15u) && !(r & slow & 0xFFu)) s -= 1u;
            if ((s >> 4) && !(r & slow & 0xFF00u)) s -= 16u;
            p[i] = (uint8_t)s;
        }
        K.srow = K.srow + 1u >= LOOK_W ? 0u : K.srow + 1u;
    }
}
static void script(const view_t *v, float dt)
{
    said_t q;
    uint32_t i, j;
    page(M.script.stain, 2u, 0xC30u);
    if (v->melt > 0.30f && !K.strung) {              /* a word has become a chord: everybody, end to end, into its strings */
        K.strung = 1u;
        for (i = 0; i < NLET; i++) {
            letter_t *l = &M.script.l[i];
            l->is = CALLED;
            l->row = (uint8_t)(90u + (i & 3u));
            l->gx = 9.0f + (float)(i >> 2) * (WF - 18.0f) / (float)((NLET - 1u) >> 2);
            l->stay = 1000.0f;
            l->mark = 0u;
        }
    } else if (v->melt < 0.22f && K.strung) {
        K.strung = 0u;
        for (i = 0; i < NLET; i++)
            if (M.script.l[i].row >= 90u)
                M.script.l[i].stay = 5.0f * unit();
    }
    for (i = 0; i < NLET; i++)
        if (M.script.l[i].row >= 90u && M.script.l[i].is != LOOSE) {
            float slope;
            M.script.l[i].gy = string_y(M.script.l[i].row - 90u, M.script.l[i].gx, &slope);
        }
    K.due -= dt;
    if (K.due <= 0.0f && snail_said(&q)) {
        script_write(&q);
        K.due = q.again ? 0.0f : 0.10f;
        if (v->sound != SOUND_BABEL) {              /* notes come thicker than words: some of them written down, the rest let go */
            K.due = 0.42f + 0.5f * unit();
            while (snail_said(&q))
                ;
        }
    }
    for (i = 0; i < NLET; i++) {
        letter_t *l = &M.script.l[i];
        const float *a = M.script.kap[l->c], *b = M.script.kap[l->alt];
        float to = l->is == SET ? 0.0f : 1.0f, slur = smooth_(l->slur);
        for (j = 0; j < NJ; j++)
            l->k[j] += (a[j] + (b[j] - a[j]) * slur - l->k[j]) * fm_minf(dt * 3.0f, 1.0f);
        l->wet += (0.0f - l->wet) * fm_minf(dt * 0.35f, 1.0f);
        if (l->is == CALLED) {                       /* it hurries over */
            float dx = l->gx - l->x, dy = l->gy - l->y, d = fm_sqrtf(dx * dx + dy * dy + 1e-3f), sp = fm_minf(30.0f + 2.6f * d, 150.0f);
            if (d < 9.0f)
                l->is = SET;
            else {
                float want = 0.0f, e, best = -2.0f;
                for (j = 0; j < 16u; j++) {          /* (which way is that? of sixteen, the nearest) */
                    e = (cosine((float)j * 0.0625f) * dx + sine((float)j * 0.0625f) * dy) / d;
                    if (e > best) { best = e; want = (float)j * 0.0625f; }
                }
                l->h += turn_to(l->h, want) * fm_minf(dt * 9.0f, 1.0f);
                l->x += cosine(l->h) * sp * dt;
                l->y += sine(l->h) * sp * dt;
                l->ph += dt * (0.6f + sp * 0.022f);
            }
        } else if (l->is == SET) {
            l->x += (l->gx - l->x) * fm_minf(dt * 6.0f, 1.0f);
            l->y += (l->gy - l->y) * fm_minf(dt * 6.0f, 1.0f);
            if (v->melt < 0.3f)
                l->stay -= dt * (1.0f + 5.0f * v->crowd);
            if (l->stay <= 0.0f) {                   /* it has stood long enough: its mark stays, it goes */
                if (l->row < 90u)
                    letter(l, v, 1);
                l->row = 0u;
                l->is = LOOSE;
                l->mark = 0u;
                l->h = M.script.ang[l->c] + 0.5f + 0.2f * both();
            }
        } else {                                     /* about its own business: with others of its kind, if any are near */
            float sp = (7.0f + 6.0f * v->crowd + 5.0f * (1.0f - K.tide)) * (0.55f + 0.09f * (float)(i & 7u)), near_ = 3600.0f, wx = 0.0f, wy = 0.0f;
            letter_t *o = &M.script.l[(i * 7u + (rnd() >> 20)) % NLET];          /* (one other looked at, each time) */
            float dx = o->x - l->x, dy = o->y - l->y, d2 = dx * dx + dy * dy, c = cosine(l->h), s = sine(l->h);
            if (o != l && d2 < near_) {
                if (o->c == l->c && o->is == LOOSE)
                    l->h += turn_to(l->h, o->h) * fm_minf(dt * 6.0f, 1.0f);
                else if (d2 < 200.0f) { wx = -dx; wy = -dy; }
            }
            if (l->x < 12.0f || l->x > WF - 12.0f || l->y < 12.0f || l->y > WF - 12.0f) {
                wx = WF * 0.5f - l->x;
                wy = WF * 0.5f - l->y;
            }
            if (wx != 0.0f || wy != 0.0f)
                l->h += (c * wy - s * wx > 0.0f ? 0.35f : -0.35f) * dt;
            l->h += 0.10f * sine(K.t * (0.021f + 0.003f * (float)(i % 11u)) + (float)i * 0.37f) * dt;
            l->x += c * sp * dt;
            l->y += s * sp * dt;
            l->ph += dt * sp * 0.045f;
        }
        l->m += (to - l->m) * fm_minf(dt * (to > l->m ? 1.1f : 3.2f), 1.0f);
        letter(l, v, 0);
    }
}

/* ------------------------------------------------------------------- SLAB --- */
static void cuts_born(cuts_t *u)
{
    mark_t q;
    float kap[NLETTER][NJ], ang[NLETTER];
    uint32_t i, j;
    shell_letters(K.seed, kap, ang);
    for (i = 0; i < NDAB; i++)
        u->d[i].on = 0u;
    for (i = 0; i < NLETTER; i++) {
        float x[NJ * 2 + 1], y[NJ * 2 + 1], a = ang[i], x0 = 0.0f, x1 = 0.0f, y0 = 0.0f, y1 = 0.0f, big;
        x[0] = y[0] = 0.0f;
        for (j = 0; j < NJ * 2u; j++) {
            a += kap[i][j >> 1] * 0.5f;
            x[j + 1u] = x[j] + cosine(a);
            y[j + 1u] = y[j] + sine(a);
            x0 = fm_minf(x0, x[j + 1u]);
            x1 = fm_maxf(x1, x[j + 1u]);
            y0 = fm_minf(y0, y[j + 1u]);
            y1 = fm_maxf(y1, y[j + 1u]);
        }
        big = 240.0f / fm_maxf(fm_maxf(x1 - x0, y1 - y0), 1.0f);
        for (j = 0; j <= NJ * 2u; j++) {
            u->rx[i][j] = (int8_t)(int32_t)((x[j] - 0.5f * (x0 + x1)) * big);
            u->ry[i][j] = (int8_t)(int32_t)((y[j] - 0.5f * (y0 + y1)) * big);
        }
    }
    K.srow = 0u;
    K.nborn = 0u;
    K.drag = 0.0f;
    K.sun = unit();
    while (snail_mark(&q))
        ;
}
static void marks_born(void)
{
    uint32_t i;
    cuts_born(&M.marks);
    for (i = 0; i < LOOK_W * LOOK_W; i++)
        fb[i] = 128u;
}
static int cut_new(cuts_t *u, const mark_t *q, float big, float w, uint32_t nwall)     /* a letter to be cut, on a slab w wide (or one of a few) */
{
    float x = w * (0.5f + (float)q->x * (0.417f / 126.0f)), y = w * (0.5f - (float)q->y * (0.392f / 126.0f)), low = 0.5f - (float)q->y * (0.5f / 126.0f), amp = (float)q->amp * (1.0f / 255.0f), tilt, old = -1.0f;
    uint32_t i, best = 0;
    int32_t to = -1;
    cut_t *d;
    for (i = 0; i < NDAB; i++) {
        d = &u->d[i];
        if (!d->on) {
            if (old < 1.0e8f) { old = 1.0e9f; best = i; }
            continue;
        }
        if (!q->thread && !d->thread && fm_fabsf(d->x - x) < 4.0f && fm_fabsf(d->y - y) < 4.0f) {      /* the same thing struck again: the same cut, again */
            d->t = fm_minf(d->t, 0.10f);
            return 0;
        }
        if (q->thread && d->thread == q->thread && (to < 0 || d->born > u->d[to].born))
            to = (int32_t)i;
        if (d->t > old) { old = d->t; best = i; }
    }
    d = &u->d[best];
    d->to = to == (int32_t)best ? -1 : to;
    d->x = x;
    d->y = y;
    d->born = ++K.nborn;
    d->t = 0.0f;
    d->size = (5.0f + 5.0f * low + 24.0f * low * low * low) * (0.65f + 0.50f * amp) * big;
    d->wide = 1.5f + 0.17f * d->size;
    d->deep = 44.0f + 44.0f * amp + 1.2f * d->size;
    tilt = 0.06f * both();
    d->c = cosine(tilt);
    d->s = sine(tilt);
    d->thread = q->thread;
    d->letter = (uint8_t)(q->c < NLETTER ? q->c : NLETTER - 1u);
    d->wall = (uint8_t)(q->thread ? q->thread % nwall : K.nborn % nwall);
    d->on = 1u;
    return 1;
}
static void chisel(uint8_t *slab, int32_t w, float cx, float cy, float rad, float deep)         /* a point pressed in: a small pit with sloping sides, and what it pushes up round it */
{
    float R = rad + 1.5f, k = deep / (rad * rad);
    int32_t x0 = (int32_t)(cx - R), y0 = (int32_t)(cy - R), x1 = (int32_t)(cx + R) + 1, y1 = (int32_t)(cy + R) + 1, x, y;
    if (cx < -8.0f || cy < -8.0f || cx > (float)w + 8.0f || cy > (float)w + 8.0f)
        return;
    x0 = x0 < 1 ? 1 : x0;
    y0 = y0 < 1 ? 1 : y0;
    x1 = x1 > w - 2 ? w - 2 : x1;
    y1 = y1 > w - 2 ? w - 2 : y1;
    for (y = y0; y <= y1; y++) {
        float dy = (float)y + 0.5f - cy, rest = rad * rad - dy * dy;
        uint8_t *p = slab + y * w;
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, e = (rest - dx * dx) * k;
            if (e > 0.0f) {
                int32_t h = 128 - (int32_t)e;
                if (h < (int32_t)p[x])
                    p[x] = (uint8_t)(h < 1 ? 1 : h);
            } else if (e > -14.0f && p[x] >= 126u && p[x] < 140u)
                p[x] = (uint8_t)(p[x] + 1u);
        }
    }
}
static void cut(const cuts_t *u, uint32_t c, uint8_t *slab, int32_t w, float cx, float cy, float ca, float sa, float z, float rad, float deep)      /* one whole letter */
{
    uint32_t j;
    for (j = 0; j < NJ * 2u; j++) {
        float x = (float)u->rx[c][j] * z, y = (float)u->ry[c][j] * z, thin = 1.0f - 0.028f * (float)j;       /* (a cut thins towards its end) */
        float dx = (float)u->rx[c][j + 1u] * z - x, dy = (float)u->ry[c][j + 1u] * z - y, t,
              n = fm_minf(1.0f, 0.42f * rad * thin / fm_maxf(fm_maxf(fm_fabsf(dx), fm_fabsf(dy)), 0.1f));
        for (t = 0.0f; t < 1.0f; t += n) {
            float ex = x + dx * t, ey = y + dy * t, q = thin - 0.028f * t;
            chisel(slab, w, cx + ex * ca - ey * sa, cy + ex * sa + ey * ca, rad * q, deep * q);
        }
    }
}
static void cutting(cuts_t *u, float dt, uint8_t *slab, int32_t w)       /* those being cut now, a little further */
{
    uint32_t i;
    for (i = 0; i < NDAB; i++) {
        cut_t *d = &u->d[i];
        uint8_t *on = slab + (int32_t)d->wall * w * w;
        float g;
        if (!d->on)
            continue;
        d->t += dt;
        if (d->t > 6.0f)
            d->on = 0u;
        if (d->t > 0.42f)                            /* made; only remembered now, for the next one's scratch */
            continue;
        g = smooth_(fm_minf(d->t * 3.0f, 1.0f));
        cut(u, d->letter, on, w, d->x, d->y, d->c, d->s, d->size * (1.0f / 120.0f), d->wide * (0.55f + 0.45f * g), d->deep * g);
        if (d->to >= 0 && u->d[d->to].on && u->d[d->to].born < d->born && u->d[d->to].wall == d->wall) {
            const cut_t *o = &u->d[d->to];
            float dx = d->x - o->x, dy = d->y - o->y, len = fm_sqrtf(dx * dx + dy * dy + 0.01f), t, n = 1.2f / fm_maxf(len, 1.2f), far_ = fm_minf(1.0f, d->t * 5.0f), bow = 0.07f * ((d->born & 1u) ? 1.0f : -1.0f);
            for (t = 0.0f; t < far_; t += n) {
                float b = 4.0f * t * (1.0f - t) * bow;
                chisel(on, w, o->x + dx * t - dy * b, o->y + dy * t + dx * b, 1.5f, 30.0f);
            }
        }
    }
}
static void heal(uint8_t *p, uint32_t w)             /* one row of it: the deeper, the quicker; and what is left wears smooth */
{
    uint32_t i;
    for (i = 1; i < w - 1u; i++) {
        int32_t h = (int32_t)p[i], e = 128 - h, m;
        if (!e)
            continue;
        m = ((int32_t)p[i - 1u] + p[i + 1u] + p[(int32_t)i - (int32_t)w] + p[i + w] - 4 * h) >> 5;            /* (towards what is round it) */
        e = e > 0 ? (e * e >> 9) + (e >> 4) + ((rnd() & 0x300u) != 0u) : -((rnd() & 0x300u) == 0u);
        h += m + e;
        p[i] = (uint8_t)clamp_(h, 1, 250);
    }
}
static void marks(const view_t *v, float dt)
{
    mark_t q;
    while (snail_mark(&q))
        (void)cut_new(&M.marks, &q, v->sound == SOUND_RUNES ? 1.0f : 1.55f, WF, 1u);      /* (where notes are few they are cut larger, and stay) */
    ease(&K.drag, fm_clampf(v->pull, -0.45f, 1.0f), dt * (v->pull > K.drag ? 4.0f : 2.6f));
    K.sun += dt * (0.0065f + 0.004f * v->crowd);
    /* it heals: so many rows a second, not in order, so that nobody sees it done */
    K.dry += dt * (v->sound == SOUND_RUNES ? 420.0f : 130.0f);
    while (K.dry >= 1.0f) {
        uint32_t y = K.srow * 77u % LOOK_W;
        K.dry -= 1.0f;
        K.srow = K.srow + 1u >= LOOK_W ? 0u : K.srow + 1u;
        if (y != 0u && y != LOOK_W - 1u)
            heal(fb + y * LOOK_W, LOOK_W);
    }
    cutting(&M.marks, dt, fb, W);
}
/* the slab as the light finds it: what faces the light in the first ink, what faces away in the second, and lower */
static void marks_band(uint16_t *px, uint32_t y0, uint32_t rows)
{
    float drag = K.drag * 1.12f, lx = cosine(K.sun), ly = sine(K.sun);
    int32_t ax = (int32_t)(lx * 256.0f), ay = (int32_t)(ly * 256.0f), still = fm_fabsf(drag) < 0.004f, x, y;
    for (y = (int32_t)y0; y < (int32_t)(y0 + rows); y++) {
        float dy = (float)y - 119.5f, dy2 = dy * dy;
        for (x = 0; x < W; x++) {
            int32_t gx, gy, l, bowl = 0;
            uint32_t grain = (((uint32_t)x * 374761393u + (uint32_t)y * 668265263u) ^ 0x5bd1e995u) * 1274126177u >> 27, t;
            if (still) {
                const uint8_t *p = fb + clamp_(y, 2, W - 3) * W + clamp_(x, 2, W - 3);
                gx = ((int32_t)p[1] - (int32_t)p[-1]) * 16;
                gy = ((int32_t)p[W] - (int32_t)p[-W]) * 16;
            } else {                                 /* dragged in: every point shows what lay further out */
                float dx = (float)x - 119.5f, u = 1.0f - (dx * dx + dy2) * (1.0f / 27000.0f), k, sx, sy;
                const uint8_t *p;
                int32_t fx, fy, a, b, c, d;
                u = fm_maxf(u, 0.0f);
                k = 1.0f + drag * u * u;
                sx = fm_clampf(119.5f + dx * k, 0.0f, WF - 2.01f);
                sy = fm_clampf(119.5f + dy * k, 0.0f, WF - 2.01f);
                fx = (int32_t)(sx * 16.0f);
                fy = (int32_t)(sy * 16.0f);
                p = fb + (fy >> 4) * W + (fx >> 4);
                fx &= 15;
                fy &= 15;
                a = p[0];
                b = p[1];
                c = p[W];
                d = p[W + 1];
                gx = ((b - a) * (16 - fy) + (d - c) * fy) * 2;
                gy = ((c - a) * (16 - fx) + (d - b) * fx) * 2;
                bowl = (int32_t)(drag * u * (1.0f - u) * (dx * lx + dy * ly) * 0.95f);
            }
            l = ((gx * ax + gy * ay) >> 12) + bowl;
            if (l > 0)
                t = (uint32_t)(l * 3);
            else
                t = (uint32_t)(-l * 7 >> 2) | 0x100u;
            t += grain & 7u;
            {
                uint32_t w = t & 0xFFu;
                if (w > 127u || l > 40 || l < -69)
                    w = 127u;
                *px++ = K.lut[w | (t & 0x100u ? 128u : 0u)];
            }
        }
    }
}

/* ------------------------------------------------------------------- MAZE --- */
/* A maze to be lost in, a new one with each shell. Nobody steers but the music: where the way divides, it goes to the side the last note
 * was on. The walls are slabs, and what is played is cut into them as you go by. Things stand here and there, and sound (snail.c,
 * places): what is far off is far off in the ears too, comes nearer, goes by on one side and is left behind */
static const int8_t DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};
#define AT(x, y) M.maze.map[((uint32_t)(y) & (MZ - 1u)) * MZ + ((uint32_t)(x) & (MZ - 1u))]          /* 0: open */
static float round_(float d) { return d - (float)MZ * fm_floorf(d / (float)MZ + 0.5f); }        /* the shorter way round */
static void thing_put(uint32_t i, float near_, float far_)              /* it stands by a wall, somewhere between so near and so far */
{
    thing_t *t = &M.maze.th[i];
    uint32_t n, k, d;
    for (n = 0; n < 60u; n++) {
        /* (found by going on ahead, one way and another: so it is somewhere we may well come to) */
        int32_t x = K.bx, y = K.by, far = 4 + (int32_t)((rnd() >> 9) % 13u);
        float dx, dy, r;
        for (d = (uint32_t)K.dout; far > 0 || !(x & 1) || !(y & 1); far--) {
            uint32_t w = (d + 3u + (rnd() >> 9) % 3u) & 3u;
            for (k = 0; k < 4u && (AT(x + DX[w], y + DY[w]) || (w == ((d + 2u) & 3u) && k < 3u)); k++)
                w = (w + 1u) & 3u;
            if (k == 4u)
                w = (d + 2u) & 3u;
            d = w;
            x = (x + DX[d]) & (MZ - 1);
            y = (y + DY[d]) & (MZ - 1);
        }
        for (k = 0; k < NPLACE && (k == i || !M.maze.th[k].on || (int32_t)M.maze.th[k].x != x || (int32_t)M.maze.th[k].y != y); k++)
            ;
        if (k < NPLACE)                              /* (two don't stand together) */
            continue;
        dx = round_((float)x + 0.5f - K.mx);
        dy = round_((float)y + 0.5f - K.my);
        r = dx * dx + dy * dy;
        if (r < near_ * near_ || r > far_ * far_)
            continue;
        d = (rnd() >> 9) & 3u;
        for (k = 0; k < 4u && !AT(x + DX[d], y + DY[d]); k++)
            d = (d + 1u) & 3u;
        t->x = (float)x + 0.5f + (float)DX[d] * 0.30f;
        t->y = (float)y + 0.5f + (float)DY[d] * 0.30f;
        t->letter = (uint8_t)(8u + (rnd() >> 9) % 12u);
        t->turn = (0.05f + 0.06f * unit()) * (unit() < 0.5f ? -1.0f : 1.0f);
        t->lit = 0.0f;
        t->on = 1u;
        return;
    }
    t->on = 0u;
}
static void maze_born(void)
{
    uint32_t i, j, k, d, left = (MZ / 2) * (MZ / 2) - 1;
    int32_t x = 1, y = 1;
    float px[9], py[9], tone[9];
    cuts_born(&M.maze.c);
    /* grown like a root: on until it can't, then back along itself to where it can (a block remembers the way it was come into: 8 + d) */
    for (i = 0; i < MZ * MZ; i++)
        M.maze.map[i] = 1u;
    AT(x, y) = 16u;
    while (left) {
        d = (rnd() >> 9) & 3u;
        for (k = 0; k < 4u && AT(x + 2 * DX[d], y + 2 * DY[d]) != 1u; k++)
            d = (d + 1u) & 3u;
        if (k < 4u) {
            AT(x + DX[d], y + DY[d]) = 0u;
            x = (x + 2 * DX[d]) & (MZ - 1);
            y = (y + 2 * DY[d]) & (MZ - 1);
            AT(x, y) = (uint8_t)(8u + d);
            left--;
        } else {
            d = AT(x, y) & 3u;
            x = (x - 2 * DX[d]) & (MZ - 1);
            y = (y - 2 * DY[d]) & (MZ - 1);
        }
    }
    for (i = 0; i < 44u; i++) {                      /* and ways through, so that there is more than one way anywhere */
        x = (int32_t)((rnd() >> 9) % (MZ / 2u)) * 2 + 1;
        y = (int32_t)((rnd() >> 9) % (MZ / 2u)) * 2 + 1;
        d = (rnd() >> 9) & 3u;
        AT(x + DX[d], y + DY[d]) = 0u;
    }
    for (i = 0; i < MZ * MZ; i++)
        M.maze.map[i] = M.maze.map[i] == 1u;
    for (k = 0; k < NWALL; k++) {                    /* the walls: something is written on them already */
        uint8_t *w = M.maze.wall[k];
        for (i = 0; i < TW * TW; i++)
            w[i] = 128u;
        for (i = 0; i < 4u; i++)
            cut(&M.maze.c, 8u + (rnd() >> 9) % 12u, w, TW, 34.0f + 60.0f * (float)(i & 1u), 38.0f + 52.0f * (float)(i >> 1), 1.0f, 0.0f, 0.13f + 0.05f * unit(), 4.0f, 70.0f);
    }
    for (i = 0; i < 9u; i++) {                       /* the floor: stones, no two alike, fitted together */
        px[i] = ((float)(i % 3u) + 0.15f + 0.7f * unit()) * 21.33f;
        py[i] = ((float)(i / 3u) + 0.15f + 0.7f * unit()) * 21.33f;
        tone[i] = 60.0f + 36.0f * unit();
    }
    for (i = 0; i < 64u; i++)
        for (j = 0; j < 64u; j++) {
            float a = 1e9f, b = 1e9f, t = 0.0f, e;
            for (k = 0; k < 9u; k++) {
                float dx = fm_fabsf((float)j - px[k]), dy = fm_fabsf((float)i - py[k]);
                dx = fm_minf(dx, 64.0f - dx);
                dy = fm_minf(dy, 64.0f - dy);
                e = fm_sqrtf(dx * dx + dy * dy + 0.01f);
                if (e < a) { b = a; a = e; t = tone[k]; }
                else if (e < b) b = e;
            }
            e = fm_clampf((b - a) * 0.42f, 0.0f, 1.0f);
            M.maze.floor[i * 64u + j] = (uint8_t)(int32_t)(t * (0.16f + 0.84f * e) + 6.0f * unit());
        }
    K.bx = K.by = 1;
    for (d = 0; d < 3u && AT(1 + DX[d], 1 + DY[d]); d++)
        ;
    K.din = K.dout = (int32_t)d;
    K.along = 0.5f;
    K.blur = 1.0f;
    K.head = 0.25f * (float)d;
    K.mx = K.my = 1.5f;
    K.pan = 0.0f;
    for (i = 0; i < NPLACE; i++)
        M.maze.th[i].on = 0u;
    for (i = 0; i < NPLACE; i++)
        thing_put(i, 1.5f, 5.0f + 0.5f * (float)i);
}
/* one step of the walk: in at the middle of one side of a block, out at the middle of another, round in a curve if it turns */
static void walk(float by)
{
    float in = 0.25f * (float)K.din, x, y, s;
    K.along += by * (K.dout == K.din ? 1.0f : K.dout == ((K.din + 2) & 3) ? 0.42f : 0.95f);
    if (K.along >= 1.0f) {
        int32_t way[3], n = 0, i, best = 0;
        K.along -= 1.0f;
        K.bx = (K.bx + DX[K.dout]) & (MZ - 1);
        K.by = (K.by + DY[K.dout]) & (MZ - 1);
        K.din = K.dout;
        for (i = -1; i <= 1; i++)
            if (!AT(K.bx + DX[(K.din + i) & 3], K.by + DY[(K.din + i) & 3]))
                way[n++] = i;
        if (!n)
            K.dout = (K.din + 2) & 3;                /* nowhere on: round, and back */
        else {
            float hi = -9.0f;
            for (i = 0; i < n; i++) {
                float good = (float)way[i] * K.pan * 1.6f + unit() - (way[i] == 0 ? 0.25f : 0.0f);
                if (good > hi) { hi = good; best = i; }
            }
            K.dout = (K.din + way[best]) & 3;
        }
        in = 0.25f * (float)K.din;
    }
    s = K.along;
    x = (float)K.bx + 0.5f - 0.5f * (float)DX[K.din];
    y = (float)K.by + 0.5f - 0.5f * (float)DY[K.din];
    if (K.dout == K.din) {
        K.mx = x + (float)DX[K.din] * s;
        K.my = y + (float)DY[K.din] * s;
    } else if (K.dout == ((K.din + 2) & 3)) {        /* as far as the middle, and round, and out again */
        float f = 0.5f * smooth_(s < 0.3f ? s / 0.3f : s > 0.7f ? (1.0f - s) / 0.3f : 1.0f);
        K.mx = x + (float)DX[K.din] * f;
        K.my = y + (float)DY[K.din] * f;
        in += 0.5f * smooth_(fm_clampf((s - 0.22f) * 1.79f, 0.0f, 1.0f));
    } else {                                         /* a quarter of a circle about the corner */
        float a = 0.25f * s, turn = K.dout == ((K.din + 1) & 3) ? 1.0f : -1.0f, cx = x + 0.5f * (float)DX[K.dout], cy = y + 0.5f * (float)DY[K.dout], b = 0.25f * (float)K.dout + 0.5f + turn * a;
        K.mx = cx + 0.5f * cosine(b);
        K.my = cy + 0.5f * sine(b);
        in += turn * a;
    }
    K.head = in;                                     /* (the way the feet point; the eyes follow) */
}
static float reach(float x, float y, float rx, float ry, int32_t *side, float *u, uint32_t *which)      /* how far to the first wall that way */
{
    int32_t ix = (int32_t)x, iy = (int32_t)y, sx = rx < 0.0f ? -1 : 1, sy = ry < 0.0f ? -1 : 1, n;
    float ax = fm_fabsf(rx) < 1e-5f ? 1e5f : fm_fabsf(1.0f / rx), ay = fm_fabsf(ry) < 1e-5f ? 1e5f : fm_fabsf(1.0f / ry), d = 0.0f,
          tx = (rx < 0.0f ? x - (float)ix : (float)ix + 1.0f - x) * ax, ty = (ry < 0.0f ? y - (float)iy : (float)iy + 1.0f - y) * ay;
    *side = 0;
    for (n = 0; n < 40; n++) {
        if (tx < ty) { d = tx; tx += ax; ix += sx; *side = 0; }
        else { d = ty; ty += ay; iy += sy; *side = 1; }
        if (AT(ix, iy))
            break;
    }
    *u = *side ? x + d * rx : y + d * ry;
    *u -= fm_floorf(*u);
    if (*side ? sy > 0 : sx < 0)                     /* (so that writing is never seen from behind) */
        *u = 1.0f - *u;
    *which = ((uint32_t)((ix & (MZ - 1)) * 73 + (iy & (MZ - 1)) * 151 + (*side ? 2 : 0) + (*side ? sy : sx)) * 2654435761u) >> 24;       /* (which slab it is, and how) */
    return d;
}
static void ball(float cx, float cy, float r, float z, float tone, uint32_t second)       /* a round thing, where nothing nearer is in the way */
{
    int32_t x0 = (int32_t)(cx - r - 0.5f), y0 = (int32_t)(cy - r - 0.5f), x1 = (int32_t)(cx + r + 1.5f), y1 = (int32_t)(cy + r + 1.5f), x, y;
    float R = r + 0.5f, k = 1.0f / (R * R);
    if (cx < -30.0f || cy < -30.0f || cx > WF + 30.0f || cy > WF + 30.0f)
        return;
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > W - 1 ? W - 1 : x1;
    y1 = y1 > W - 1 ? W - 1 : y1;
    for (x = x0; x <= x1; x++) {
        float dx = (float)x + 0.5f - cx;
        if (M.maze.z[x] < z)
            continue;
        for (y = y0; y <= y1; y++) {
            float dy = (float)y + 0.5f - cy, e = 1.0f - (dx * dx + dy * dy) * k;
            if (e > 0.0f) {
                float l = 0.34f + 0.36f * e - (dx * 0.6f + dy * 0.8f) * 0.42f / R;       /* lit from above, on the left */
                uint8_t *p = fb + y * W + x;
                uint32_t t = (uint32_t)(int32_t)fm_clampf(tone * l, 2.0f, 127.0f);
                if (!(*p & 0x80u) == !second && (*p & 127u) > t && e < 0.3f)
                    continue;
                *p = (uint8_t)(t | second);
            }
        }
    }
}
static void maze(const view_t *v, float dt)
{
    mark_t q;
    float c, s, wide, foc, sh, ch;
    int32_t x, y, hor, first = W;
    uint32_t i, j;
    while (snail_mark(&q)) {
        (void)cut_new(&M.maze.c, &q, v->sound == SOUND_RUNES ? 0.75f : 1.0f, (float)TW, NWALL);
        K.pan += ((float)q.x * (1.0f / 126.0f) - K.pan) * 0.6f;
    }
    K.dry += dt * (v->sound == SOUND_RUNES ? 260.0f : 60.0f);
    while (K.dry >= 1.0f) {
        uint32_t row = K.srow * 77u % (NWALL * TW), yy = row % TW;
        K.dry -= 1.0f;
        K.srow = K.srow + 1u >= NWALL * TW ? 0u : K.srow + 1u;
        if (yy != 0u && yy != TW - 1u)
            heal(M.maze.wall[0] + row * TW, TW);
    }
    cutting(&M.maze.c, dt, M.maze.wall[0], TW);
    ease(&K.drag, fm_clampf(v->pull, -0.45f, 1.0f), dt * (v->pull > K.drag ? 3.0f : 2.0f));
    K.sun += dt * 0.004f;
    walk(fm_minf(dt * v->pace * (0.40f + 0.22f * K.tide) * (1.0f + 0.5f * fm_maxf(K.drag, 0.0f)), 0.2f));
    {
        float was = K.tilt, sw;
        K.tilt += turn_to(K.tilt, K.head) * fm_minf(dt * 3.0f * fm_maxf(v->pace, 1.0f), 1.0f);        /* the eyes, a little after the feet */
        sw = fm_fabsf(K.tilt - was) / fm_maxf(dt, 0.001f);                                            /* (turns a second) */
        ease(&K.blur, 1.0f / (1.0f + 700.0f * sw * sw + 0.5f * fm_maxf(v->pace - 1.0f, 0.0f)), dt * 9.0f);             /* what sweeps past is soft: nothing flickers by */
    }
    K.tilt -= fm_floorf(K.tilt);
    c = cosine(K.tilt) ;
    s = sine(K.tilt);
    {   /* (between the table's steps: a turn of the head is smooth) */
        float f = K.tilt * 6.2831853f;
        c = fm_cosf(f);
        s = fm_sinf(f);
    }
    wide = 0.74f * (1.0f + 0.75f * fm_maxf(K.drag, 0.0f) + 0.5f * fm_minf(K.drag, 0.0f));       /* a knot: the corridors stretch away */
    foc = WF * 0.5f / wide;
    hor = 120 + (int32_t)(4.0f * K.tide - 2.0f);
    sh = cosine(K.sun);
    ch = sine(K.sun);
    /* the walls, a column at a time */
    for (x = 0; x < W; x++) {
        float cam = ((float)x + 0.5f - WF * 0.5f) / foc, u, d, fog;
        float soft_near;
        int32_t side, h, y0, y1, v0, dv, ux, fx, light, lx, ly, mip;
        uint32_t which, second;
        const uint8_t *t;
        d = fm_maxf(reach(K.mx, K.my, c - s * cam, s + c * cam, &side, &u, &which), 0.04f);
        M.maze.z[x] = d;
        h = (int32_t)(foc / d + 0.5f);
        y0 = hor - h / 2;
        y1 = y0 + h;
        M.maze.bot[x] = (int16_t)(y1 > W ? W : y1);
        first = y1 < first ? y1 : first;
        dv = (TW << 16) / (h < 1 ? 1 : h);
        v0 = y0 < 0 ? -y0 * dv : 0;
        y0 = y0 < 0 ? 0 : y0;
        y1 = y1 > W ? W : y1;
        mip = dv > 3 << 16 ? 3 : dv > 3 << 15 ? 2 : 1;            /* far off, only the larger shapes are to be seen */
        ux = (int32_t)(u * (float)(TW * 16 - 1));
        fx = ux & 15;
        ux >>= 4;
        ux = ux > TW - 1 - mip ? TW - 1 - mip : ux;
        ux = which & 4u && ux < TW - 4 ? (ux + TW / 2) & (TW - 1) : ux;          /* (two slabs do for many: moved along, or worn nearly away) */
        ux = ux > TW - 1 - mip ? TW - 1 - mip : ux;
        t = M.maze.wall[which & 1u] + ux;
        fog = 1.0f / (1.0f + 0.20f * d * d);
        light = (int32_t)((side ? 58.0f : 56.0f) * fog * 256.0f);
        if (u < 0.022f || u > 0.978f)                /* where two slabs meet */
            light = (int32_t)((float)light * (1.0f - 0.62f * K.blur));
        soft_near = fm_clampf(d * 1.1f - 0.25f, 0.30f, 1.0f);
        lx = (int32_t)(sh * (which & 0x30u ? 620.0f : 150.0f) * K.blur * soft_near);
        ly = (int32_t)((0.75f + 0.25f * ch) * (which & 0x30u ? 620.0f : 150.0f) * K.blur * soft_near);
        second = side ? 0u : 128u;
        {
            uint8_t *p = fb + y0 * W + x;
            uint32_t gr = ((uint32_t)x * 374761393u) ^ 0x5bd1e995u;
            for (y = y0; y < y1; y++, p += W, v0 += dv) {
                int32_t vy = v0 >> 16, fy = (v0 >> 12) & 15, a, b, e, f, gx, gy, l;
                const uint8_t *k;
                vy = vy > TW - 1 - mip ? TW - 1 - mip : vy;
                k = t + vy * TW;
                a = k[0];
                b = k[mip];
                k += mip * TW;
                e = k[0];
                f = k[mip];
                gx = (b - a) * (16 - fy) + (f - e) * fy;
                gy = (e - a) * (16 - fx) + (f - b) * fx;
                l = 256 + ((gx * lx + gy * ly) >> 9);
                a = vy < 64 ? vy : 127 - vy;             /* darker into the corners */
                l = a < 40 ? l * (88 + a) >> 7 : l;
                l = l < 60 ? 60 : l > 460 ? 460 : l;
                gr = gr * 1103515245u + 12345u;
                l = (light * l >> 8) + (int32_t)(gr >> 24);          /* (a grain, so that the dark has no edges in it) */
                l >>= 8;
                *p = (uint8_t)((uint32_t)(l > 127 ? 127 : l) | second);
            }
        }
    }
    /* the floor, and the same again overhead: a row at a time, wherever there is no wall */
    first = first < hor + 1 ? hor + 1 : first;
    for (y = first; y < W + 4; y++) {
        int32_t up_ = 2 * hor - 1 - y, wx, wy, sx, sy;
        float d = foc * 0.5f / ((float)(y - hor) + 0.5f), k = d / foc, fog = 1.0f / (1.0f + 0.20f * d * d), l = -119.5f;
        uint8_t *p = y < W ? fb + y * W : 0, *o = up_ >= 0 ? fb + up_ * W : 0;
        int32_t lo = (int32_t)(fog * 170.0f), hi = (int32_t)(fog * 104.0f);
        wx = (int32_t)((K.mx + c * d - s * k * l) * 262144.0f);          /* 64 dots to a block, and 12 places after the point */
        wy = (int32_t)((K.my + s * d + c * k * l) * 262144.0f);
        sx = (int32_t)(-s * k * 262144.0f);
        sy = (int32_t)(c * k * 262144.0f);
        for (x = 0; x < W; x++, wx += sx, wy += sy)
            if (y >= M.maze.bot[x]) {
                uint32_t ix = (uint32_t)(wx >> 12) & 63u, iy = (uint32_t)(wy >> 12) & 63u, jx = (ix + 1u) & 63u, jy = (iy + 1u) & 63u;
                int32_t fx = (wx >> 8) & 15, fy = (wy >> 8) & 15, t;
                const uint8_t *f = M.maze.floor;
                t = ((f[iy * 64u + ix] * (16 - fx) + f[iy * 64u + jx] * fx) * (16 - fy) + (f[jy * 64u + ix] * (16 - fx) + f[jy * 64u + jx] * fx) * fy) >> 4;
                if (p)
                    p[x] = (uint8_t)(t * lo >> 12);
                if (o)
                    o[x] = (uint8_t)((uint32_t)(t * hi >> 12) | 128u);
            }
    }
    /* what stands there: a letter, turning slowly; and where it is, for the ears */
    for (i = 0; i < NPLACE; i++) {
        thing_t *t = &M.maze.th[i];
        float dx = round_(t->x - K.mx), dy = round_(t->y - K.my), r = fm_sqrtf(dx * dx + dy * dy + 1e-4f), a = dx * c + dy * s, b = dy * c - dx * s, tone, u, far_, cs, sn;
        int32_t side;
        uint32_t which;
        if (!t->on || r > 8.5f) {                   /* left too far behind: it is somewhere else now */
            thing_put(i, 2.5f, 7.5f);
            snail_place(i, 0.0f, 0.0f, -1.0f);
            continue;
        }
        far_ = reach(K.mx, K.my, dx / r, dy / r, &side, &u, &which);
        ease(&t->lit, 1.0f, dt * 1.5f);
        snail_place(i, b / r, a / r, far_ < r - 0.35f ? r * 1.35f + 1.2f : r);        /* (round a corner it sounds further) */
        t->spin += t->turn * dt;
        t->spin -= fm_floorf(t->spin);
        cs = cosine(t->spin);
        sn = sine(t->spin);
        tone = t->lit * 135.0f / (1.0f + 0.04f * r * r) * (0.35f + 0.65f * fm_clampf(r * 1.3f - 0.5f, 0.0f, 1.0f)) * (0.6f + 0.4f * K.blur);
        for (j = 0; j < NJ * 2u; j++) {
            float n, m, step;
            for (m = 0.0f; m < 1.0f; m += step) {
                float ex = ((float)M.maze.c.rx[t->letter][j] + (float)(M.maze.c.rx[t->letter][j + 1u] - M.maze.c.rx[t->letter][j]) * m) * (0.22f / 120.0f),
                      ey = ((float)M.maze.c.ry[t->letter][j] + (float)(M.maze.c.ry[t->letter][j + 1u] - M.maze.c.ry[t->letter][j]) * m) * (0.24f / 120.0f), px = dx + ex * cs, py = dy + ex * sn, z = px * c + py * s, rad;
                n = 0.030f - 0.0006f * (float)j;
                step = z > 0.1f ? fm_clampf(0.022f / (z * 0.0f + 0.05f), 0.25f, 0.5f) : 1.0f;
                if (z < 0.14f)
                    continue;
                rad = n * foc / z;
                ball(WF * 0.5f + (py * c - px * s) * foc / z, (float)hor + (ey + 0.03f + 0.012f * sine(K.t * 0.11f + (float)i * 0.3f)) * foc / z, fm_minf(rad, 26.0f), z, tone, 0u);
            }
        }
    }
}

uint32_t look_world(uint32_t seed)                  /* (the lids the owner's favourite: twice the chance. The fur only by choice) */
{
    static const uint8_t DEAL[4] = {W_LIDS, W_LIDS, W_TRAILS, W_SAND};
    static const uint8_t ODD[7] = {W_SCRIPT, W_MAZE, W_MAZE, NWORLD, NWORLD, NWORLD, NWORLD};
    uint32_t odd = ODD[(seed * 2654435769u >> 20) % 7u];
    if (odd != NWORLD)
        return odd;
    return DEAL[((seed * 2654435769u) >> 13) & 3u];
}
void look_pick(int world) { K.pick = world; }

static void born(uint32_t seed)
{
    uint32_t i;
    K.seed = seed;
    K.world = K.pick >= 0 ? (uint32_t)K.pick : look_world(seed);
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
        K.s[i].turn = K.s[i].sat = K.s[i].w = K.s[i].v = K.s[i].gone = 0.0f;
        K.cap[i].w = K.cap[i].h = 0;
    }
    wipe();
    if (K.world == W_FUR) fur_born();
    else if (K.world == W_SAND) sand_born();
    else if (K.world == W_LIDS) lids_born();
    else if (K.world == W_SCRIPT) script_born();
    else if (K.world == W_SLAB) marks_born();
    else if (K.world == W_MAZE) maze_born();
    if (K.world != W_MAZE)
        for (i = 0; i < NPLACE; i++)                 /* (nothing stands anywhere but in the maze) */
            snail_place(i, 0.0f, 0.0f, -1.0f);
}
void look_init(void) { K.seed = 0; K.rng = 1u; }   /* (the pick is set by then, and kept) */

void look_frame(const view_t *v, float dt)
{
    float still = 1.0f - v->vol, slow;
    uint32_t want = K.pick >= 0 ? (uint32_t)K.pick : look_world(v->shell->seed), change;
    dt = fm_minf(dt, 0.12f);
    ease(&K.rest, snail_playing() ? 0.0f : 1.0f, dt * 2.2f);
    if (v->shell->seed != K.seed && (K.rest + v->vol < 0.05f || !K.seed))        /* another shell: taken up in the dark */
        born(v->shell->seed);
    change = K.seed == v->shell->seed && want != K.world;      /* another picture chosen: this one goes dark first */
    if (change && K.lit < 0.02f)
        born(K.seed);
    K.idle += dt * (5.0f / 60.0f);
    K.idle -= fm_floorf(K.idle);
    ease(&K.tide, v->tide * v->vol + still * (0.5f - 0.5f * cosine(K.idle)), dt * 5.0f);
    /* light: with the sound; asleep, a third of it, breathing by itself */
    ease(&K.lit, change ? 0.0f : (v->vol * (0.86f + 0.14f * K.tide) + 0.32f * still * K.rest * (0.6f + 0.4f * K.tide)) * (1.0f - 0.12f * v->depth), dt * (change ? 5.0f : 1.8f));
    slow = dt * (0.35f + 0.65f * v->vol);
    K.t += slow;
    if (K.world == W_FUR) fur(v, slow);
    else if (K.world == W_TRAILS) trails(v, slow);
    else if (K.world == W_SAND) sand(v, slow);
    else if (K.world == W_SCRIPT) script(v, slow);
    else if (K.world == W_SLAB) marks(v, slow);
    else if (K.world == W_MAZE) maze(v, slow);
    else lids(v, slow);
    ink();
}

void look_band(uint16_t *px, uint32_t y0, uint32_t rows)
{
    const uint8_t *p = fb + y0 * LOOK_W, *e = p + rows * LOOK_W;
    if (K.world == W_SLAB) {
        marks_band(px, y0, rows);
        return;
    }
    while (p < e)
        *px++ = K.lut[*p++];
}
