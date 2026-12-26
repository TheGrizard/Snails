/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the picture. A shell seen from its mouth, coiled on a logarithmic spiral: the curve a snail grows, the curve
 * of the hearing organ (cochlea: Latin, snail), and, by the way the eye is wired to the brain, a straight line drawn
 * on the visual cortex. Pitch runs along the coil as it does in the ear, low at the middle: what sounds, glows there.
 * Its ribs are plane waves in the same coordinates, which in the eye are the shapes people see in trance: tunnels,
 * spirals, lattices, cobwebs (docs/SCIENCE.md).
 * Nothing flashes: every light here takes a third of a second or more to change, and the beat is never shown. */
#include "look.h"
#include "fastmath.h"
#if defined(PLAT_HOST) || defined(SNAIL_TOOL) || defined(SNAIL_WEB)
#define LK_POOL
#else
#define LK_POOL __attribute__((section(".pool")))
#endif

#define HALF LOOK_HALF
#define TURN16 65536                                /* one turn of the coil, one octave-and-a-bit */
#define NGLOW 512u                                  /* 64 places a turn, 8 turns */
#define GROW 1.2f                                   /* log2 of how much wider each whorl is: x 2.3 */

static LK_POOL uint16_t lu[HALF * HALF], la[HALF * HALF];   /* a quarter of the screen: how far out (1/8192 turn), which way */
static LK_POOL uint16_t lut[64 * 64];               /* colour: hue, light; bytes in the screen's order */
static LK_POOL uint8_t round_[128 * 64];            /* a round tube lit from the upper left: which way, how far across */
static LK_POOL uint16_t ribs[64 * 64];              /* the two waves of ribs met: light (low byte, 128 = as is), hue (high) */
static struct {
    float energy[NGLOW], open, rot, zoom, flow1, flow2, tide, idle, hue, lit;
    uint8_t glow[NGLOW * 4u];
    int8_t sn[256];
    int32_t n1, n2, s1, s2, d1, d2, warp, irot, izoom, if1, if2;
    uint32_t seed, row, rib, sat, span_;
    float form, rest;                               /* rest: 1 asleep, drawn into the last small whorls */
} K;

static float arc(float y, float x)                  /* atan2 for x, y > 0, in quarter turns 0..1 */
{
    float t = y < x ? y / x : x / y, a;
    a = t * (0.5f + (1.0f - t) * (0.15578f + 0.04220f * t));       /* within 0.1 degree */
    return y < x ? a : 1.0f - a;
}

void look_init(void)
{
    uint32_t x, y, i;
    for (y = 0; y < HALF; y++)
        for (x = 0; x < HALF; x++) {
            float fx = ((float)x + 0.5f) * (120.0f / (float)HALF), fy = ((float)y + 0.5f) * (120.0f / (float)HALF), u;
            u = (0.5f * fm_log2f(fx * fx + fy * fy) - 0.35f) * (1.0f / GROW);
            lu[y * HALF + x] = (uint16_t)(int32_t)(fm_clampf(u, 0.0f, 7.9f) * 8192.0f);
            la[y * HALF + x] = (uint16_t)(int32_t)fm_minf(arc(fy, fx) * 16384.0f, 16383.0f);
        }
    for (i = 0; i < 256u; i++)
        K.sn[i] = (int8_t)(int32_t)(127.0f * sn_sin[i * 2u]);
    for (i = 0; i < 64u; i++) {
        float b = ((float)i + 0.5f) * (1.0f / 32.0f) - 1.0f, z = fm_sqrtf(1.0f - b * b), up_, side;
        up_ = 16.0f + 200.0f * z * fm_sqrtf(z);                   /* how much of the tube faces us */
        side = 96.0f * b * (0.35f + 0.65f * z);                    /* and how much of it leans to one side */
        for (x = 0; x < 128u; x++)
            round_[x * 64u + i] = (uint8_t)(int32_t)fm_clampf(up_ + side * sn_sin[(x * 4u + 322u) & 511u], 0.0f, 255.0f);
    }
    K.seed = 0xFFFFFFFFu;
}

static inline int32_t clamp_(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline uint32_t swap(uint32_t c) { return ((c >> 8) | (c << 8)) & 0xFFFFu; }
static float cosine(float t) { t -= fm_floorf(t); return sn_sin[((uint32_t)(int32_t)(t * 512.0f) + 128u) & 511u]; }

static uint32_t nacre(float h, float v)      /* mother of pearl: soft colours, pale where the light is */
{
    float sat = (float)K.sat * (1.0f / 255.0f), pale = v * v * v, r, g, b;
    float a = K.hue + h * (float)K.span_ * (1.0f / 255.0f), l = v * (0.62f + 0.38f * v);
    r = 0.5f + 0.5f * cosine(a);
    g = 0.5f + 0.5f * cosine(a + 0.36f);
    b = 0.5f + 0.5f * cosine(a + 0.64f);
    r = (0.52f + (r - 0.52f) * sat) * 0.96f;
    g = (0.48f + (g - 0.48f) * sat) * 0.90f;
    b = (0.58f + (b - 0.58f) * sat) * 1.06f + 0.05f;
    r = l * (r + (0.96f - r) * pale * 0.75f);
    g = l * (g + (0.94f - g) * pale * 0.75f);
    b = l * (b + (0.98f - b) * pale * 0.75f);
    return (uint32_t)(int32_t)(fm_clampf(r, 0.0f, 1.0f) * 31.0f + 0.5f) << 11
         | (uint32_t)(int32_t)(fm_clampf(g, 0.0f, 1.0f) * 63.0f + 0.5f) << 5
         | (uint32_t)(int32_t)(fm_clampf(b, 0.0f, 1.0f) * 31.0f + 0.5f);
}
static void colours(uint32_t rows)
{
    uint32_t v;
    while (rows--) {
        for (v = 0; v < 64u; v++)
            lut[K.row * 64u + v] = (uint16_t)swap(nacre(0.5f + 0.5f * sn_sin[K.row * 8u], (float)v * (1.0f / 63.0f)));
        K.row = (K.row + 1u) & 63u;
    }
}
static void rib_rows(uint32_t rows)                 /* the ribs change over minutes: a few rows of their table a frame */
{
    uint32_t j;
    while (rows--) {
        int32_t q2 = K.sn[(K.rib * 4u + 2u) & 255u], q1, v, h;
        for (j = 0; j < 64u; j++) {
            q1 = K.sn[(j * 4u + 2u + (uint32_t)((q2 * K.warp) >> 7)) & 255u];
            v = 128 + ((q1 * K.d1 + q2 * K.d2) >> 8);
            h = (q1 >> 3) + (q2 >> 4);
            ribs[K.rib * 64u + j] = (uint16_t)((uint32_t)clamp_(v, 0, 255) | ((uint32_t)h & 63u) << 8);
        }
        K.rib = (K.rib + 1u) & 63u;
    }
}
uint32_t look_text(float bright)
{
    uint32_t c = lut[24u * 64u + (uint32_t)(int32_t)(fm_clampf(bright, 0.0f, 1.0f) * 58.0f)];
    return swap(c);
}

void look_frame(const view_t *v, float dt)
{
    static float hz[96], amp[96], hear[NGLOW];
    const shell_t *s = v->shell;
    uint32_t i, j, n, fresh = 0;
    float last = 0.0f, want, reach, wave, k, tide, still;
    if (dt > 0.15f)
        dt = 0.15f;
    K.rest += ((snail_playing() ? 0.0f : 1.0f) - K.rest) * fm_minf(1.0f, dt * 2.2f);
    if (s->seed != K.seed && (K.rest + v->vol < 0.05f || K.seed == 0xFFFFFFFFu)) {   /* another shell: its own colours, taken in the dark */
        K.seed = s->seed;
        K.hue = (float)s->hue * (1.0f / 256.0f);
        K.form = (float)(s->seed & 255u) * (1.0f / 256.0f);
        K.n1 = (int32_t)s->ridge[0];
        K.n2 = (int32_t)s->ridge[1];
        K.s1 = s->slant[0];
        K.s2 = s->slant[1];
        K.sat = s->sat;
        K.span_ = s->hue_span;
        colours(64);
        fresh = 1;
    }
    /* the breath: the music's; asleep, the snail's own, five a minute */
    K.idle += dt * (5.0f / 60.0f);
    K.idle -= fm_floorf(K.idle);
    still = 1.0f - v->vol;
    tide = v->tide * v->vol + still * (0.5f - 0.5f * cosine(K.idle));
    K.tide += (tide - K.tide) * fm_minf(1.0f, dt * 5.0f);
    /* it grows along its own coil as the sound comes, and draws in as it goes */
    want = 0.2f + 6.4f * v->vol + 3.1f * still * K.rest;
    K.open += (want - K.open) * fm_minf(1.0f, dt * 1.3f);
    /* the turning: always inwards; it follows the breath out */
    K.rot += dt * (float)s->turn * (0.018f + 0.040f * (1.0f - K.tide) * v->vol) * (1.0f - 0.3f * v->depth);
    K.rot -= fm_floorf(K.rot);
    K.zoom = 0.13f * K.tide;
    K.flow1 += dt * (0.045f + 0.03f * v->sync);
    K.flow2 -= dt * 0.031f;
    K.flow1 -= fm_floorf(K.flow1);
    K.flow2 -= fm_floorf(K.flow2);
    K.hue += dt * 0.0035f;
    K.hue -= fm_floorf(K.hue);
    K.form += dt * (1.0f / 95.0f);                   /* the ribs go from one trance shape to the next in minutes */
    K.form -= fm_floorf(K.form);
    colours(6);

    /* what sounds, laid along the coil */
    for (i = 0; i < NGLOW; i++)
        hear[i] = 0.0f;
    n = snail_partials(hz, amp, 96);
    for (i = 0; i < n; i++) {
        float p = (1.0f + 0.80f * fm_log2f(hz[i] / s->root)) * 64.0f, a = fm_sqrtf(amp[i]) * 1.5f;
        int32_t q, c = (int32_t)p;
        for (q = c - 9; q <= c + 9; q++)
            if (q >= 0 && q < (int32_t)NGLOW) {
                float d = ((float)q - p) * (1.0f / 8.0f), e = a * fm_maxf(0.0f, 1.0f - d * d);
                hear[q] += e * e;
            }
    }
    wave = K.tide * 4.6f + 0.2f;                     /* and a wave of light that goes out with the breath in, and back */
    reach = K.open;
    k = fm_minf(1.0f, dt * 2.6f);
    K.lit += ((v->vol + 0.42f * still * K.rest) - K.lit) * fm_minf(1.0f, dt * 1.5f);
    for (i = 0; i < NGLOW; i++) {
        float p = (float)i * (1.0f / 64.0f), d = p - wave, g, e = fm_sqrtf(hear[i]) * v->vol;
        K.energy[i] += (e - K.energy[i]) * k;
        g = 0.50f + 0.20f * K.tide + 0.34f * fm_expf(-d * d * 1.1f) + 0.60f * K.energy[i];
        g *= (1.0f - 0.22f * v->depth);
        g *= fm_clampf((reach - p) * 1.1f, 0.0f, 1.0f);              /* the growing end */
        g *= 1.0f - 0.25f * fm_clampf((p - 3.6f) * 0.7f, 0.0f, 1.0f);   /* darker to the rim: the eye rests in the middle */
        g = fm_clampf(g * K.lit, 0.0f, 1.0f) * 255.0f;
        if (!i)
            last = g;
        for (j = 0; j < 4u; j++)                     /* four steps between two places: no facets */
            K.glow[i * 4u + j] = (uint8_t)(int32_t)(last + (g - last) * (float)(j + 1u) * 0.25f);
        last = g;
    }
    {   /* which ribs: each pair of waves strong in its own part of the round */
        float a = 0.5f + 0.5f * cosine(K.form), b = 0.5f + 0.5f * cosine(K.form + 0.38f);
        K.d1 = (int32_t)(20.0f + 60.0f * a);
        K.d2 = (int32_t)(14.0f + 56.0f * b);
        K.warp = (int32_t)(10.0f + 38.0f * (1.0f - a) + 20.0f * v->depth);
        rib_rows(fresh ? 64u : 8u);
    }
    K.irot = (int32_t)(K.rot * 65536.0f);
    K.izoom = (int32_t)(K.zoom * 65536.0f);
    K.if1 = (int32_t)(K.flow1 * 256.0f * 256.0f);
    K.if2 = (int32_t)(K.flow2 * 256.0f * 256.0f);
}

/* A pixel: how far out it is and which way (from the quarter's tables) give how far across the tube (c) and where along
 * the coil (p); those give the round of the tube, the light at that pitch and the ribs; and those a colour. */
void look_band(uint16_t *px, uint32_t y0, uint32_t rows, uint32_t pairs)
{
    static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    const uint8_t *glow = K.glow;
    uint32_t y, h;
    /* a wave of ribs is n p + s c, with p = u - c: n u + (s - n) c, in 64ths of a turn once shifted down */
    int32_t n1 = K.n1, n2 = K.n2, m1 = K.s1 - K.n1, m2 = K.s2 - K.n2, if1 = K.if1, if2 = K.if2;
    for (y = y0; y < y0 + rows; y++) {
        uint32_t qy = y < HALF ? HALF - 1u - y : y - HALF, low = y >= HALF;
        const uint8_t *by = BAYER[y & 3u];
        for (h = 0; h < 2u; h++) {                   /* the left half, from the middle out; then the right */
            const uint16_t *pu = lu + qy * HALF, *pa = la + qy * HALF;
            uint16_t *o = px + (y - y0) * LOOK_W + (h ? HALF : HALF - 1u);
            int32_t step = h ? 1 : -1, k;
            uint32_t flip = h ? (low ? 0u : 0xFFFFFFFFu) : (low ? 0xFFFFFFFFu : 0u), base = h ? 0u : 32768u;
            uint32_t turn = (uint32_t)(K.izoom - K.irot);
            for (k = 0; k < (int32_t)HALF; k += pairs ? 2 : 1) {
                uint32_t a = base + (((uint32_t)pa[k]) ^ flip), u = ((uint32_t)pu[k] << 3), c, g, w, v, hue;
                c = (u + turn - a) & 0xFFFFu;         /* across the tube */
                u += (uint32_t)K.izoom;
                g = (u - c + 65536u) >> 8;            /* along the coil; the middle's first turn starts below nothing */
                g = g < 256u ? 0u : glow[g - 256u];
                w = ribs[(((uint32_t)((int32_t)u * n2 + (int32_t)c * m2 + if2) >> 4) & 0xFC0u)
                         | (((uint32_t)((int32_t)u * n1 + (int32_t)c * m1 + if1) >> 10) & 63u)];
                v = (((uint32_t)round_[((a >> 3) & 0x1FC0u) | c >> 10] * g >> 8) * (w & 255u) >> 5);                      /* 0..1023 */
                hue = (w >> 8) + ((u - c) >> 12) + (c >> 12);
                v = v > 1007u ? 1007u : v;
                hue = (hue & 63u) << 6;
                *o = lut[hue | (v + by[k & 3]) >> 4];
                o += step;
                if (pairs) {                          /* its neighbour the same, but for the grain */
                    *o = lut[hue | (v + by[(k + 1) & 3]) >> 4];
                    o += step;
                }
            }
        }
    }
}
