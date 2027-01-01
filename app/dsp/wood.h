/* SPDX-License-Identifier: MPL-2.0 */
/* WOOD (part of look.c): a path through a wood, at night, walked, and cut in lino. (The owner's: "like maze but like a woodcarving lino carving walk
 * through a winding forest path with the same shadow figure morphing in and out of the shadows round the corner".)
 *
 * There is no shading in a print: only where the gouge went and where it didn't. So everything here is black until it is cut, and every light mark
 * is a cut that belongs to something: rings round a trunk, on the side the moon is; strokes along the ground, long ones on the path; and in the
 * sky the grain of the block itself, that flows round the moon as grain does round a knot. A cut stays where it was made as we walk past: twice as
 * near, there is room between two for another, which starts as a hair and widens (so nothing ever jumps). More light is a wider cut.
 *   Somebody is ahead now and then, where the path bends: a place where the cuts are thinner. It comes out of a trunk's shape, crosses, and is a
 * trunk again. Its shadow lies along the path towards us. */
#define WP 52                                        /* the path is settled so many steps ahead, */
#define WSTEP 0.5f                                   /* of so much each (the eye is 1 above the ground) */
#define WG 60                                        /* where the cuts are thinner: every four dots */
#define EYE 1.0f

typedef uint32_t __attribute__((may_alias)) w32;
#define SKYH 124                                     /* the sky's strip: so many rows, 256 round; it lies in fb after the band */
#define SKYROW(y) (fb + 30 * W + (y) * 256)
#define ROW(y) (fb + ((y) - M.wood.top) * W)
static inline uint32_t mixed(uint32_t h) { h = (h ^ (h >> 15)) * 0x2C1B3C6Du; h = (h ^ (h >> 12)) * 0x297A2D39u; return h ^ (h >> 15); }
static inline float part_of(uint32_t h, uint32_t k) { return (float)(mixed(h + k * 0x9E3779B9u) >> 16) * (1.0f / 65536.0f); }       /* 0..1, always the same for that one */
static inline int32_t rough(int32_t x, int32_t y) { return M.wood.n[(y & 127) * 128 + (x & 127)]; }        /* 0..255, soft; joins up with itself */

static float softly(float x, float y)               /* the same, between: -1 .. 1 */
{
    float ix = fm_floorf(x), iy = fm_floorf(y), fx = x - ix, fy = y - iy, a, b;
    int32_t i = (int32_t)ix, j = (int32_t)iy;
    a = (float)rough(i, j) * (1.0f - fx) + (float)rough(i + 1, j) * fx;
    b = (float)rough(i, j + 1) * (1.0f - fx) + (float)rough(i + 1, j + 1) * fx;
    return (a + (b - a) * fy) * (1.0f / 128.0f) - 1.0f;
}

/* the next step of the path: which way it bends, and what stands either side. The music has a say: it leans to where the last notes were */
static void wood_on(uint32_t i)
{
    uint32_t k = i % WP;
    if (K.w_left == 0u) {
        K.w_left = 8u + (rnd() >> 9) % 9u;
        K.w_to = unit() < 0.16f ? 0.0f : (unit() < 0.5f + 0.35f * K.pan ? 1.0f : -1.0f) * span_(0.13f, 0.25f);
        if (fm_fabsf(K.w_turn + K.w_to * 4.0f) > 0.80f)          /* (it winds, but it is going somewhere: the moon, that stands still, is never lost) */
            K.w_to = K.w_turn > 0.0f ? -fm_fabsf(K.w_to) : fm_fabsf(K.w_to);
    }
    if (fm_fabsf(K.w_turn) > 0.85f && K.w_to * K.w_turn >= 0.0f)
        K.w_to = K.w_turn > 0.0f ? -0.20f : 0.20f;
    K.w_left--;
    K.w_kap += (K.w_to - K.w_kap) * 0.24f;
    K.w_turn += K.w_kap * WSTEP;
    M.wood.kap[k] = K.w_kap;
    M.wood.id[k] = rnd() | 1u;
}
static COLD_FN void wood_born(void)
{
    int32_t x, y;
    uint32_t i, o;
    for (y = 0; y < 128; y++)                        /* noise that joins up with itself, two sizes */
        for (x = 0; x < 128; x++) {
            float v = 0.0f, a = 0.68f;
            for (o = 16u; o <= 32u; o <<= 1, a = 0.32f) {
                float px = (float)x * (float)o * (1.0f / 128.0f), py = (float)y * (float)o * (1.0f / 128.0f), fx = px - fm_floorf(px), fy = py - fm_floorf(py), g[4];
                uint32_t k, ix = (uint32_t)(int32_t)px, iy = (uint32_t)(int32_t)py;
                fx = smooth_(fx);
                fy = smooth_(fy);
                for (k = 0; k < 4u; k++)
                    g[k] = part_of(((ix + (k & 1u)) % o) * 7919u + ((iy + (k >> 1)) % o) * 104729u + o, K.own);
                v += a * (g[0] + (g[1] - g[0]) * fx + (g[2] - g[0] + (g[0] - g[1] - g[2] + g[3]) * fx) * fy);
            }
            M.wood.n[y * 128 + x] = (uint8_t)(int32_t)fm_clampf((v - 0.5f) * 330.0f + 128.0f, 0.0f, 255.0f);
        }
    K.w_at = 0u;
    K.w_s = K.w_kap = K.w_to = K.w_turn = K.w_look = K.w_face = 0.0f;
    K.w_left = (rnd() >> 9) % 7u;                    /* (straight on, a little way; or it bends already) */
    K.w_to = K.w_kap = 0.16f * both();
    for (i = 0; i < WP; i++)
        wood_on(i);
    K.w_moon = both() * 0.35f;
    K.w_bear = 0.0f;
    K.w_sky0 = K.w_sky1 = 0;
    K.w_who = -span_(9.0f, 14.0f);
}
/* a cut's edge, soft over one dot. d: how far from the middle of it, half: half its width, in 1/256 of a dot */
static inline int32_t cut_(int32_t half, int32_t d, int32_t tone)
{
    int32_t c = half - d + 128, m = half * 2 < 256 ? half * 2 : 256;
    return c <= 0 || half < 16 ? 0 : tone * (c < m ? c : m) >> 8;
}
static inline int32_t q16(float v) { return (int32_t)(v * 65536.0f); }
static inline int32_t near_id(int32_t l) { return (l + 0x8000) >> 16; }
static inline int32_t off_id(int32_t l, int32_t id) { l -= id * 65536; return l < 0 ? -l : l; }
/* How cuts are spaced: `per` dots to a unit now; so many cuts to a unit that they are `least` to twice that apart. Every other one is still growing: `t` */
static inline float spaced(float per, float least, float *t, uint32_t *shift)
{
    float f = 1.0f;
    uint32_t s = 12u;
    while (per > 2.0f * least * f && s) { f *= 2.0f; s--; }
    while (per < least * f && s < 20u) { f *= 0.5f; s++; }
    *t = fm_clampf(per / (least * f) - 1.0f, 0.0f, 1.0f);
    *shift = s;
    return f;
}
/* A stroke, thick to thin; dark (0) or light, in dots. They are all worked out once a frame, in the order of their trees, and then each
 * band draws those that cross it, in whole numbers. (Every jump costs this chip eight steps, and every fraction a few: drawn dot by dot, with fractions, this picture
 * came to seven frames a second on the owner's FM-1) */
static void stroke(float x0, float y0, float x1, float y1, float sag, float w0, float w1, uint32_t v)
{
    float dx = x1 - x0, dy = y1 - y0, by = fm_fabsf(sag) + fm_maxf(w0, w1) + 1.5f, lo = fm_minf(y0, y1) - by, hi = fm_maxf(y0, y1) + by;
    stroke_t *o = &M.wood.s[M.wood.ns];
    if (M.wood.ns >= NSTROKE || hi < 0.0f || lo > WF || fm_fabsf(dx) + fm_fabsf(dy) > 420.0f || (x0 < -2.0f && x1 < -2.0f) || (x0 > WF + 2.0f && x1 > WF + 2.0f) || fm_fabsf(x0) > 900.0f || fm_fabsf(y0) > 900.0f)
        return;
    M.wood.ns++;
    o->x = (int16_t)(int32_t)(x0 * 16.0f);
    o->y = (int16_t)(int32_t)(y0 * 16.0f);
    o->dx = (int16_t)(int32_t)(dx * 16.0f);
    o->dy = (int16_t)(int32_t)(dy * 16.0f);
    o->sag = (int16_t)(int32_t)(sag * 16.0f);
    o->w0 = (uint8_t)(int32_t)fm_clampf(w0 * 16.0f, 0.0f, 255.0f);
    o->w1 = (uint8_t)(int32_t)fm_clampf(w1 * 16.0f, 0.0f, 255.0f);
    o->lo = (uint8_t)(int32_t)fm_clampf(lo, 0.0f, 255.0f);
    o->hi = (uint8_t)(int32_t)fm_clampf(hi, 0.0f, 255.0f);
    o->v = (uint8_t)v;
}
static OWN_FN void strokes(uint32_t i, uint32_t end)
{
    const int32_t top = M.wood.top, stop = M.wood.end;
    for (; i < end; i++) {
        const stroke_t *o = &M.wood.s[i];
        int32_t ax, ay, n, px, py, vx, vy, ay2, w, dw, j;
        uint8_t v = o->v;
        if (o->lo >= stop || o->hi < top)
            continue;
        ax = o->dx < 0 ? -o->dx : o->dx;
        ay = (o->dy < 0 ? -o->dy : o->dy) + 2 * (o->sag < 0 ? -o->sag : o->sag);
        n = ((ax > ay ? ax : ay) >> 4) + 1;
        px = o->x * 4096;
        py = o->y * 4096;                            /* 16.16 */
        vx = o->dx * 4096 / n;
        vy = (o->dy + 4 * o->sag) * 4096 / n - 4 * o->sag * 4096 / (n * n);          /* (a line, and a curve on it: each step's step changes evenly) */
        ay2 = -8 * o->sag * 4096 / (n * n);
        w = o->w0 * 8192;                            /* its width, twice what was given */
        dw = (o->w1 - o->w0) * 8192 / n;
        if (ax > ay)                                 /* (a nib held square to the way it goes) */
            for (j = n; j >= 0; j--, px += vx, py += vy, vy += ay2, w += dw) {
                int32_t x = px >> 16, k = (w + 0x8000) >> 16, y;
                k = k < 1 ? 1 : k;
                y = (py >> 16) - (k >> 1);
                k += y;
                y = y < top ? top : y;
                k = k > stop ? stop : k;
                if ((uint32_t)x < LOOK_W && y < k) {
                    uint8_t *p = ROW(y) + x;
                    do { *p = v; p += W; } while (++y < k);
                }
            }
        else
            for (j = n; j >= 0; j--, px += vx, py += vy, vy += ay2, w += dw) {
                int32_t y = py >> 16, k = (w + 0x8000) >> 16, x;
                if (y < top || y >= stop)
                    continue;
                k = k < 1 ? 1 : k;
                x = (px >> 16) - (k >> 1);
                k += x;
                x = x < 0 ? 0 : x;
                k = k > W ? W : k;
                if (x < k) {
                    uint8_t *p = ROW(y) + x;
                    do *p++ = v; while (++x < k);
                }
            }
    }
}
/* so many dots of one ink */
static inline void run(uint8_t *p, int32_t n, uint32_t v)
{
    uint32_t w = v * 0x01010101u;
    for (; n > 0 && ((uint32_t)(uintptr_t)p & 3u); n--)
        *p++ = (uint8_t)v;
    for (; n >= 16; n -= 16, p += 16) {
        ((w32 *)(void *)p)[0] = w;
        ((w32 *)(void *)p)[1] = w;
        ((w32 *)(void *)p)[2] = w;
        ((w32 *)(void *)p)[3] = w;
    }
    for (; n >= 4; n -= 4, p += 4)
        *(w32 *)(void *)p = w;
    for (; n > 0; n--)
        *p++ = (uint8_t)v;
}
/* a trunk's boughs, behind it; side: where the moon is, -1..1 */
static void boughs(const trunk_t *t, float foc, float hor, float side)
{
    float per = foc / t->z, haze = fm_clampf((t->z - 5.0f) * 0.075f, 0.0f, 1.0f), lit = side < 0.0f ? -1.0f : 1.0f;
    uint32_t i, solid = haze < 0.03f ? 0u : 128u + (uint32_t)(int32_t)(haze * 40.0f);
    if (t->z > 12.0f)
        return;
    for (i = 0; i < 5u; i++) {
        float h = t->tall * (0.34f + 0.12f * (float)i + 0.08f * part_of(t->id, 20u + i)), way = (i & 1u) ? 1.0f : -1.0f, len = (0.55f + 1.1f * part_of(t->id, 30u + i)) * (1.25f - h / t->tall), w = t->r * 0.42f * (1.15f - h / t->tall);
        float bx = 120.0f + (t->x + t->lean * h) * per, by = hor - (h - EYE) * per, ex = bx + way * len * per, ey = by - len * per * (0.25f + 0.9f * part_of(t->id, 40u + i));
        if (by < -60.0f)
            break;                                   /* (the rest are higher) */
        stroke(bx, by, ex, ey, 0.12f * len * per, w * per, 0.35f * w * per + 0.3f, solid);
        stroke(bx + 0.55f * (ex - bx), by + 0.55f * (ey - by) + 0.11f * len * per, bx + 0.8f * (ex - bx) - way * 0.1f * len * per, ey - 0.5f * len * per, 0.05f * len * per, 0.45f * w * per, 0.3f, solid);
        if (t->z < 8.0f)
            stroke(ex, ey, ex + way * 0.35f * len * per, ey - 0.15f * len * per, -0.05f * len * per, 0.32f * w * per + 0.2f, 0.25f, solid);
        if (t->z > 2.0f && (way * lit > 0.0f || per > 30.0f))     /* and the moon along the top of it */
            stroke(bx + 0.15f * (ex - bx), by + 0.15f * (ey - by) + (0.06f * len - 0.55f * w) * per, bx + 0.85f * (ex - bx), by + 0.85f * (ey - by) + (0.06f * len - 0.25f * w) * per, 0.05f * len * per, 0.16f * w * per, 0.2f, 84u);
    }
}
/* one trunk, in this band. Its cuts are worked out every fourth dot across, and between those it is a straight line from one to the next */
static void trunk(const trunk_t *t, float foc, float hor, float side, int shows)      /* shows: somebody is in front of it, or may be */
{
    float iz = 1.0f / t->z, per = foc * iz, step = t->z / foc, tt, f, haze = fm_clampf((t->z - 5.0f) * 0.075f, 0.0f, 1.0f), lit = side < 0.0f ? -1.0f : 1.0f, strong, close, itall = 1.0f / t->tall, mid = 120.0f + t->x * per, bend_ = t->r * 0.55f * (1.0f / 128.0f), rk = 0.05f * t->r;
    uint32_t shift, solid = haze < 0.03f ? 0u : 128u + (uint32_t)(int32_t)(haze * 40.0f);
    int32_t y, y1 = (int32_t)(hor + EYE * per), y0 = (int32_t)(hor - (t->tall - EYE) * per), x, from_ = 0, to = 0, dn, grow, full, tone, second, rimw, i1 = (int32_t)(t->id & 127u), i2 = (int32_t)(t->id >> 8 & 127u);
    y0 = y0 < M.wood.top ? M.wood.top : y0;
    y1 = y1 > M.wood.end - 1 ? M.wood.end - 1 : y1;
    if (y1 < y0)
        return;
    f = spaced(per, 5.5f, &tt, &shift);
    close = smooth_(fm_clampf((t->z - 1.25f) * 0.55f, 0.0f, 1.0f));        /* (right beside us it closes up, black: white cuts going by that fast would flicker) */
    strong = (0.80f + 0.20f * fm_fabsf(side)) * close;
    dn = (int32_t)(per / f * 256.0f);
    grow = (int32_t)(tt * 256.0f);
    full = (int32_t)(1130.0f * strong);
    tone = 58 + (int32_t)(40.0f * close - 14.0f * haze);
    second = haze > 0.45f ? 128 : 0;
    rimw = close > 0.1f ? (int32_t)(18.0f * close) : 0;                /* (128ths of its width: the lit edge itself) */
    for (y = y0; y <= y1; y++) {
        uint8_t *q = ROW(y);
        float h, wob, hw, cx, bow;
        int32_t xa, xb;
        if ((y & 1) && to > from_ && t->z > 3.6f) {              /* (not near: every other row is the one above it again) */
            const uint8_t *a = q + from_ - W;
            uint8_t *b = q + from_;
            for (x = to - from_; x >= 4; x -= 4, a += 4, b += 4) {
                b[0] = a[0];
                b[1] = a[1];
                b[2] = a[2];
                b[3] = a[3];
            }
            for (; x > 0; x--)
                *b++ = *a++;
            to = from_;
            continue;
        }
        h = EYE + (hor - (float)y) * step;
        wob = (float)(rough((int32_t)(h * 26.0f), i1) - 128) * (1.0f / 1280.0f);
        hw = 1.05f - 0.85f * h * itall;
        if (h < 0.9f)
            hw *= 1.0f + (0.9f - h) * (0.9f - h) * 1.25f;
        hw = (hw + wob) * t->r * per;
        cx = mid + (t->lean * h + bend_ * (float)(rough((int32_t)(h * 9.0f) + 40, i2) - 128)) * per;
        hw = hw < 0.35f ? 0.35f : hw;
        xa = (int32_t)(cx - hw + 0.5f);
        xb = (int32_t)(cx + hw + 0.5f);
        if (xb <= 0 || xa >= W)
            continue;
        xa = xa < 0 ? 0 : xa;
        xb = xb > W ? W : xb;
        from_ = xa;
        to = xb;
        if (hw < 2.2f) {                             /* far off it is a line, and one light edge */
            for (x = xa; x < xb; x++)
                q[x] = (uint8_t)solid;
            if (haze < 0.75f && hw > 0.8f)
                q[lit > 0.0f ? xb - 1 : xa] = 128u + 58u;
            continue;
        }
        {
            const uint8_t *th = M.wood.thin + (y >> 2) * WG;
            float ihw = lit / hw;
            int32_t dU = q16(ihw), U0 = q16(((float)xa + 0.5f - cx) * ihw), H = q16(h * f), B, R = (int32_t)(rk * f * 2048.0f), hy = (int32_t)(h * 30.0f), a, b, U, v0 = -9999, m0 = 0, wide = (int32_t)(hw * 2.0f);
            bow = fm_clampf((h - EYE) * t->r * iz * 0.9f, -0.45f, 0.45f);
            B = q16(bow * f) >> 8;
            a = xa;
            b = xb;
            x = xa + (int32_t)(0.55f * hw + (cx - hw - (float)xa)) - 4;                  /* the side the moon isn't: whole */
            if (dU > 0) {
                x = x < xa ? xa : x > xb ? xb : x;
                run(q + xa, x - xa, solid);
                a = x;
            } else {
                x = (int32_t)(cx + 0.45f * hw) + 4;
                x = x < xa ? xa : x > xb ? xb : x;
                run(q + x, xb - x, solid);
                b = x;
            }
            U = U0 + (a - xa) * dU;
            for (x = a;; x += 4, U += 4 * dU) {      /* how far inside a cut it is, here; and the four dots from the last place to this */
                int32_t v = -9999, m = 0, u8 = U >> 8, l = H + ((u8 * u8) >> 8) * B + (rough(U * 22 >> 16, hy) - 128) * R, id = near_id(l), w;
                w = U + 29500 - (int32_t)((mixed(((uint32_t)id << shift) ^ t->id) & 255u) * 295u);          /* each starts at the lit edge, and goes so far round */
                if (w > 0) {
                    w = ((w > 48000 ? 48000 : w) >> 8) * full >> 8;
                    w = w > 700 ? 700 : w;
                    w = id & 1 ? w * grow >> 8 : w;
                    if (shows)
                        w = w * (255 - th[x >= W ? WG - 1 : x >> 2]) >> 8;
                    if (w >= 16) {
                        v = w - ((off_id(l, id) >> 4) * dn >> 12) + 128;
                        m = w * 2 < 256 ? w * 2 : 256;
                    }
                }
                if (x > a) {
                    int32_t e = x < b ? x : b, k = x - 4;
                    uint32_t bare = shows && th[(x - 4) >> 2] > 110 ? 0u : solid;
                    if (v <= 0 && v0 <= 0)
                        for (; k < e; k++)
                            q[k] = (uint8_t)bare;
                    else {
                        int32_t c, d;
                        v0 = v0 < -512 ? -512 : v0;
                        c = v0;
                        d = ((v < -512 ? -512 : v) - v0) >> 2;
                        m0 = m > m0 ? m : m0;
                        for (; k < e; k++, c += d) {
                            int32_t z = tone * (c < m0 ? c : m0) >> 8;
                            q[k] = (uint8_t)(z > 10 ? second + z : (int32_t)bare);
                        }
                    }
                }
                if (x >= b)
                    break;
                v0 = v;
                m0 = m;
            }
            if (hw > 5.0f && rimw && (!shows || th[(dU > 0 ? xb - 1 : xa) >> 2] < 120)) {         /* the edge itself, against the dark behind */
                int32_t k = wide * rimw >> 8, rim = tone - 14;
                k = k < 1 ? 1 : k;
                a = dU > 0 ? xb - k : xa;
                b = dU > 0 ? xb : xa + k;
                if ((dU > 0 && (float)xb < cx + hw - 1.0f) || (dU < 0 && (float)xa > cx - hw + 2.0f))
                    b = a;                           /* (it is off the screen) */
                a = a < xa ? xa : a;
                b = b > xb ? xb : b;
                for (; a < b; a++)
                    if ((int32_t)(q[a] & 127u) < rim || q[a] > 127u)
                        q[a] = (uint8_t)(second + rim);
            }
        }
    }
}
/* The sky, the far trees along the bottom of it, and the moon don't move but turn: so they are cut once, as a strip that is longer than the screen is wide, and as we
 * turn only what comes in at the side is cut new. From so far round, u, to so far */
static void sky(int32_t u0, int32_t u1)
{
    int32_t u, y, um = 120 + (int32_t)(132.0f * K.w_moon);
    for (u = u0 & ~3; u < u1; u += 4) {              /* four dots at a time */
        float fu = (float)u * 0.085f, far_ = -103.0f + 13.0f * softly((float)u * 0.105f, 3.5f) + 11.0f * softly((float)u * 0.62f, 40.5f), dx = (float)(u - um), dx2 = dx * dx, bend0 = 0.0f, bend1 = 0.0f;
        for (y = 0; y < SKYH; y++) {
            uint8_t *p = SKYROW(y);
            float dy = (float)y - 44.0f, r2 = dx2 + dy * dy;
            int32_t k;
            if (!(y & 7)) {                          /* (its wandering, every eighth row) */
                bend0 = y ? bend1 : softly(fu, 0.0f);
                bend1 = softly(fu, (float)(y + 8) * 0.16f);
            }
            if ((float)y + far_ > 0.0f) {
                for (k = 0; k < 4; k++)
                    p[(u + k) & 255] = (uint8_t)(168 - clamp_(rough((u + k) * 5, y >> 4) - 168, 0, 40));
                continue;
            }
            {
                float q = 1.15f * (bend0 + (bend1 - bend0) * (float)(y & 7) * 0.125f), r_ = r2 < 190.0f ? 190.0f : r2, w = ((0.10f + 0.34f * (float)y * (1.0f / 116.0f)) + 1500.0f / (r2 + 5200.0f)) * 3.7f * 256.0f;
                int32_t l = q16(dy * (1.0f - 260.0f / r_) * 0.133f + q + 64.0f), id = l >> 16, d = off_id(l - 0x8000, id) * 15 >> 9, wi = (int32_t)w;
                for (k = 0; k < 4; k++) {
                    int32_t b = clamp_((rough(((u + k) >> 1) + id * 37, id * 11) - 62) * 6, 0, 256);              /* (a cut goes so far, and stops) */
                    b = cut_(b * wi >> 8, d, 78);
                    p[(u + k) & 255] = (uint8_t)(b > 8 ? 128 + b : 0);
                }
            }
            if (r2 < 330.0f)                         /* the moon: cut right away, all but a ridge or two the gouge left */
                for (k = 0; k < 4; k++) {
                    float e = (dx + (float)k) * (dx + (float)k) + dy * dy;
                    if (e < 15.5f * 15.5f)
                        p[(u + k) & 255] = (uint8_t)(e > 14.6f * 14.6f ? 66 : rough(u + k, y * 5) > 214 ? 54 : 80);
                }
        }
    }
}
static OWN_FN void wood(const view_t *v, float dt)
{
    mark_t q;
    trunk_t *t = M.wood.t;
    float px[WP], pz[WP], ph[WP], h, x, z, c, s, foc = 132.0f, hor = 116.0f + 3.0f * K.tide, moon, tan_, go, pace;
    int32_t i, k, y, n = 0;
    uint32_t j;
    while (snail_mark(&q))
        K.pan += ((float)q.x * (1.0f / 126.0f) - K.pan) * 0.4f;
    pace = v->pace > 1.0f ? 1.0f + 0.12f * (v->pace - 1.0f) : v->pace;            /* (SPEED can slow us down; it hardly hurries us: what goes by would flicker) */
    go = dt * pace * (0.29f + 0.12f * K.tide);
    for (x = fm_minf(go, 0.4f); x > 0.0f;) {         /* as we go the path turns under us, evenly: where we look stays, and follows after (it once turned all at a step's end: the view jumped) */
        z = fm_minf(x, WSTEP - K.w_s);
        h = M.wood.kap[K.w_at % WP] * z;
        K.w_face -= h;                               /* (which way we look, from the way the path goes here) */
        K.w_bear += h;
        K.w_s += z;
        x -= z;
        if (K.w_s >= WSTEP - 1e-5f) {
            K.w_s = 0.0f;
            wood_on(K.w_at + WP);
            K.w_at++;
        }
        if (z < 1e-6f)
            break;
    }
    /* the path from here, as it lies before us: the way it goes at our feet is up; then turned to where we look */
    h = -M.wood.kap[K.w_at % WP] * K.w_s;
    x = 0.0f;
    z = -K.w_s;
    for (i = 0; i < WP; i++) {
        px[i] = x;
        pz[i] = z;
        ph[i] = h;
        h += M.wood.kap[(K.w_at + (uint32_t)i) % WP] * WSTEP;
        x += fm_sinf(h) * WSTEP;
        z += fm_cosf(h) * WSTEP;
    }
    h = fm_clampf(px[7] / fm_maxf(pz[7], 0.5f), -0.8f, 0.8f);
    K.w_look = h;
    ease(&K.w_face, h, dt * 1.0f * fm_maxf(pace, 0.8f));
    c = fm_cosf(K.w_face);
    s = fm_sinf(K.w_face);
    for (i = 0; i < WP; i++) {
        x = px[i] * c - pz[i] * s;
        pz[i] = pz[i] * c + px[i] * s;
        px[i] = x;
        ph[i] -= K.w_face;
    }
    /* the moon: always the same way, but for being led along a little, so that it isn't lost */
    moon = K.w_moon - K.w_bear - K.w_face;
    moon = fm_clampf(moon, -1.1f, 1.1f);
    tan_ = fm_sinf(moon) / fm_cosf(moon);
    /* what stands there: one each side at every step or nearly; nearest last */
    for (i = 0; i < WP - 1; i++)
        for (k = 0; k < 3; k++) {
            uint32_t id = mixed(M.wood.id[(K.w_at + (uint32_t)i) % WP] + (uint32_t)k * 77u);
            float off = k == 2 ? (part_of(id, 1u) - 0.5f) * 2.0f : k ? 1.0f : -1.0f, a = part_of(id, 2u);
            if (part_of(id, 3u) < (k == 2 ? 0.28f : 0.30f))
                continue;
            off = k == 2 ? (off < 0.0f ? -4.6f : 4.6f) + off * 3.2f : off * (1.22f + 2.5f * a * a);
            x = px[i] + off * fm_cosf(ph[i]);
            z = pz[i] - off * fm_sinf(ph[i]);
            if (z < 0.42f || z > 21.0f || fm_fabsf(x) > z * 1.25f + 1.5f || n >= NTRUNK)
                continue;
            t[n].x = x;
            t[n].z = z;
            t[n].id = id;
            t[n].r = 0.11f + 0.30f * part_of(id, 4u) * part_of(id, 5u) + (k == 2 ? 0.05f : 0.05f * part_of(id, 8u));
            t[n].lean = (part_of(id, 6u) - 0.5f) * 0.16f;
            t[n].tall = 4.6f + 3.2f * part_of(id, 7u);
            n++;
        }
    for (i = 0; i < n >> 1; i++) {
        trunk_t one_ = t[i];
        t[i] = t[n - 1 - i];
        t[n - 1 - i] = one_;
    }
    for (i = 1; i < n; i++) {
        trunk_t one_ = t[i];
        for (k = i; k && t[k - 1].z < one_.z; k--)
            t[k] = t[k - 1];
        t[k] = one_;
    }
    /* a trunk that stands wholly behind a nearer one isn't there to be seen */
    for (i = 0, k = 0; i < n; i++) {
        float a = 120.0f + (t[i].x + t[i].lean * EYE) * foc / t[i].z, b = 120.0f + (t[i].x + t[i].lean * (EYE + hor * t[i].z / foc)) * foc / t[i].z, w = 1.3f * t[i].r * foc / t[i].z;
        int32_t q_, seen = 1;
        for (q_ = i + 1; q_ < n && seen; q_++) {
            float d = foc / t[q_].z, w2 = 0.80f * t[q_].r * d, e = EYE + hor / d, f = 120.0f + (t[q_].x + t[q_].lean * EYE) * d, g = 120.0f + (t[q_].x + t[q_].lean * e) * d;
            float w3 = t[q_].r * d * (1.05f - 0.85f * fm_minf(1.0f, e / t[q_].tall)) * 0.8f;
            seen = !(a - w > f - w2 && a + w < f + w2 && b - w > g - w3 && b + w < g + w3);
        }
        if (seen)
            t[k++] = t[i];
    }
    n = k;
    /* somebody */
    for (j = 0; j < WG * WG; j++)
        M.wood.thin[j] = 0u;
    K.w_whoz = 99.0f;
    K.w_who = F.shade > 0.0f || K.w_who > 0.0f ? K.w_who + dt * fm_clampf(v->pace, 0.7f, 1.4f) : -1.0f;
    if (K.w_who > 0.0f && K.w_who - dt * 2.0f <= 0.0f) {         /* only where the path bends */
        i = 6;
        if (fm_fabsf(ph[i + 4] - ph[3]) < 0.36f)
            K.w_who = -0.5f;
        else {
            K.w_whos = (float)i * WSTEP + K.w_s;
            K.w_whoside = ph[i + 4] > ph[3] ? 1.0f : -1.0f;          /* (it goes the way the path does) */
        }
    }
    if (K.w_who > 0.0f) {
        float a = K.w_who * (1.0f / 6.5f), at, off, man, on, per, bx, by, hgt, wide;
        K.w_whos += dt * 0.20f * pace;                          /* (it is a little quicker than we are) */
        at = K.w_whos * (1.0f / WSTEP);
        if (a >= 1.0f || at < 1.0f)
            K.w_who = -span_(13.0f, 26.0f);
        else {
            i = clamp_((int32_t)at, 0, WP - 2);
            at -= (float)i;
            off = K.w_whoside * (-1.05f + 2.2f * smooth_(a));
            x = px[i] + (px[i + 1] - px[i]) * at + off * fm_cosf(ph[i]);
            z = pz[i] + (pz[i + 1] - pz[i]) * at - off * fm_sinf(ph[i]);
            man = sine(fm_minf(a * 0.5f, 0.5f));                  /* 0 a trunk .. 1 nearly somebody .. 0 */
            man = smooth_(man);
            on = fm_minf(1.0f, fm_minf(a * 5.0f, (1.0f - a) * 3.5f)) * 0.96f;
            if (z > 1.2f) {
                K.w_whoz = z;
                per = foc / z;
                bx = 120.0f + x * per;
                by = hor + EYE * per;
                hgt = (3.6f - 2.4f * man) * per;                  /* (as a trunk it goes on up) */
                wide = (0.13f + 0.07f * man) * per;
                for (y = 0; y < WG; y++)
                    for (k = 0; k < WG; k++) {
                        float dx = (float)(k * 4 + 2) - bx, dy = (by - (float)(y * 4 + 2)) / hgt, w, e, lean = 0.12f * man * K.w_whoside * per * dy;
                        if (dy > 1.15f)
                            continue;
                        if (dy >= 0.0f) {
                            /* narrow at the foot, wide at the shoulder, then a head bent forward; or straight up */
                            float body = dy < 0.72f ? 0.55f + 0.75f * smooth_(fm_minf(dy * 1.5f, 1.0f)) : dy < 0.82f ? 1.30f - 7.0f * (dy - 0.72f) : 0.62f;
                            w = wide * (1.0f + (body - 1.0f) * man) + 0.02f * per * (float)(rough((int32_t)(dy * 40.0f), (int32_t)(K.t * 9.0f)) - 128) * (1.0f / 40.0f);
                            e = (w - fm_fabsf(dx - lean)) / (0.045f * per + 3.0f) + 0.5f;
                            e *= fm_clampf((1.0f + 0.14f * (1.0f - man) - dy) * 9.0f, 0.0f, 1.0f);
                        } else {                                  /* and its shadow, towards us, away from the moon */
                            float zz = foc * EYE / fm_maxf((float)(y * 4 + 2) - hor, 1.0f), away = z - zz;
                            if (away > 2.6f || zz < 0.3f)
                                continue;
                            w = (0.20f + 0.05f * away) * foc / zz;
                            e = (w - fm_fabsf((float)(k * 4 + 2) - 120.0f - (x - away * tan_) * foc / zz)) / (0.10f * foc / zz + 3.0f) + 0.5f;
                            e *= 0.9f * (1.0f - away * (1.0f / 2.6f));
                        }
                        e = fm_clampf(e, 0.0f, 1.0f) * on;
                        M.wood.thin[y * WG + k] = (uint8_t)(int32_t)(e * 255.0f);
                    }
            }
        }
    }
    M.wood.turn = (int32_t)fm_floorf((K.w_bear + K.w_face) * foc);
    if (K.w_sky1 <= K.w_sky0 || M.wood.turn < K.w_sky0 - 200 || M.wood.turn + W > K.w_sky1 + 200)
        K.w_sky0 = K.w_sky1 = M.wood.turn & ~3;
    if (M.wood.turn < K.w_sky0) {                    /* what has come in at the left */
        sky(M.wood.turn & ~3, K.w_sky0);
        K.w_sky0 = M.wood.turn & ~3;
        K.w_sky1 = K.w_sky1 > K.w_sky0 + 256 ? K.w_sky0 + 256 : K.w_sky1;
    }
    if (M.wood.turn + W > K.w_sky1) {                /* or at the right */
        i = (M.wood.turn + W + 3) & ~3;
        sky(K.w_sky1, i);
        K.w_sky1 = i;
        K.w_sky0 = K.w_sky0 < i - 256 ? i - 256 : K.w_sky0;
    }
    for (i = 0; i < WP; i++) {
        M.wood.px[i] = px[i];
        M.wood.pz[i] = pz[i];
        M.wood.ph[i] = ph[i];
    }
    M.wood.hor = hor;
    M.wood.moon = moon;
    M.wood.tan_ = tan_;
    M.wood.many = n;
    /* the boughs, and the grass at the path's edge: every stroke of them, the furthest first, so that each trunk knows which are its own */
    M.wood.ns = 0u;
    for (i = 0, k = WP - 2; i < n || k >= 0;) {
        if (i < n && (k < 0 || t[i].z >= pz[k])) {
            boughs(&t[i], foc, hor, moon - t[i].x / t[i].z);
            M.wood.upto[i] = (uint16_t)M.wood.ns;
            i++;
            continue;
        }
        if (pz[k] > 0.9f && pz[k] < 8.0f)
            for (j = 0; j < 6u; j++) {
                uint32_t id = M.wood.id[(K.w_at + (uint32_t)k) % WP] + j * 131u, m;
                float off = (j & 1u ? 1.0f : -1.0f) * (0.84f + 0.75f * part_of(id, 50u) * part_of(id, 51u)), more = part_of(id, 52u) * WSTEP, per, tall, ink_;
                if (part_of(id, 53u) < 0.3f)
                    continue;
                x = px[k] + off * fm_cosf(ph[k]) + more * fm_sinf(ph[k]);
                z = pz[k] - off * fm_sinf(ph[k]) + more * fm_cosf(ph[k]);
                if (z < 1.15f || fm_fabsf(x) > z + 0.3f)
                    continue;
                per = foc / z;
                tall = (0.10f + 0.20f * part_of(id, 54u)) * per;
                ink_ = 34.0f * fm_clampf((z - 1.3f) * 0.7f, 0.0f, 1.0f);
                if (M.wood.thin[(uint32_t)clamp_((int32_t)(hor + per) >> 2, 0, WG - 1) * WG + (uint32_t)clamp_((int32_t)(120.0f + x * per) >> 2, 0, WG - 1)] > 120u)
                    continue;
                for (m = 0; m < 5u; m++) {
                    float at = ((float)m - 2.0f) * 0.045f * per, over_ = ((float)m - 2.0f + 1.5f * (part_of(id, 60u + m) - 0.5f)) * 0.30f * tall;
                    stroke(120.0f + x * per + at, hor + EYE * per, 120.0f + x * per + at + over_, hor + EYE * per - tall * (0.65f + 0.5f * part_of(id, 70u + m)), -0.12f * tall, 0.016f * per, 0.2f, (m == 1u || m == 3u ? 48u : 128u + 40u) + (uint32_t)(int32_t)ink_);
                }
            }
        k--;
    }
}
/* so many rows of it, from this one, into the first rows of fb. (A band at a time, while the one before is sent to the screen) */
static OWN_FN void wood_band(int32_t top, int32_t rows)
{
    const trunk_t *t = M.wood.t;
    const float *px = M.wood.px, *pz = M.wood.pz, *ph = M.wood.ph, foc = 132.0f, hor = M.wood.hor, moon = M.wood.moon, tan_ = M.wood.tan_;
    int32_t i, k, y, n = M.wood.many, low = (int32_t)hor + 7, down = (int32_t)hor - 116, who = K.w_whoz < 50.0f;
    uint32_t from;
    M.wood.top = top;
    M.wood.end = top + rows;
    for (y = top; y < low && y < top + rows; y++) {  /* the sky: out of its strip, as far round as we have turned. (It rides up and down with the breath) */
        const uint8_t *q = SKYROW(clamp_(y - down, 0, SKYH - 1));
        uint8_t *p = ROW(y);
        int32_t u = M.wood.turn & 255;
        for (i = 0; i < W;) {
            int32_t m = 256 - u;
            const uint8_t *a = q + u;
            m = m > W - i ? W - i : m;
            i += m;
            for (; m >= 8; m -= 8, p += 8, a += 8) {
                p[0] = a[0]; p[1] = a[1]; p[2] = a[2]; p[3] = a[3];
                p[4] = a[4]; p[5] = a[5]; p[6] = a[6]; p[7] = a[7];
            }
            for (; m > 0; m--)
                *p++ = *a++;
            u = 0;
        }
        if (who) {                                   /* somebody: the cuts fail there */
            const uint8_t *th = M.wood.thin + (y >> 2) * WG;
            p = ROW(y);
            for (k = 0; k < WG; k++)
                if (th[k] > 20u)
                    for (i = k * 4; i < k * 4 + 4; i++) {
                        int32_t v = (int32_t)(p[i] & 127u) * (255 - th[k]) >> 8;
                        p[i] = (uint8_t)(v > 12 ? (p[i] & 128u) | (uint32_t)v : 0u);
                    }
        }
    }
    /* the ground: each row of it is one distance off */
    for (y = low > top ? low : top; y < top + rows; y++) {
        float away = foc * EYE / ((float)y + 0.5f - hor), near_ = 1.0f / away, f, tt, g, gt, sway, a, across, dadx, dsdx, along, x, c, s, h, haze = fm_clampf((away - 4.0f) * 0.085f, 0.0f, 1.0f), per2 = foc * EYE * near_ * near_ * 0.62f;
        uint8_t *p = ROW(y);
        const uint8_t *th = M.wood.thin + (y >> 2) * WG;
        uint8_t *lit = M.wood.dark;
        uint32_t shift, gs;
        int32_t m, tone = 104 - (int32_t)(24.0f * haze), bare = haze > 0.03f ? 128 + (int32_t)(haze * 40.0f) : 0, xl, xr;
        /* where the path is, that far off, and which way it is going */
        for (k = 1; k < WP - 1 && pz[k] < away; k++) {}
        a = fm_clampf((away - pz[k - 1]) / fm_maxf(pz[k] - pz[k - 1], 0.05f), -1.0f, 1.5f);
        h = ph[k];
        c = fm_cosf(h);
        s = fm_sinf(h);
        x = px[k - 1] + (px[k] - px[k - 1]) * a;
        dadx = away * (1.0f / foc);
        across = -119.5f * dadx - x;
        along = ((float)(K.w_at & 1023u) + (float)(k - 1) + a) * WSTEP + across * s;
        dsdx = dadx * s;
        across *= c;
        dadx *= c;
        f = spaced(per2, 5.0f, &tt, &shift);
        g = spaced(foc * near_, 7.0f, &gt, &gs);
        sway = 0.055f * softly(along * 5.0f, 21.0f) + 8.0f;
        run(p, W, (uint32_t)bare);
        for (m = 0; m < WG; m++)
            lit[m] = 255u;
        for (i = 0; i < n; i++) {                    /* the trunks' shadows, away from the moon: every four dots */
            float beyond = t[i].z - away, l, w;
            int32_t xa, xb, keep = 25 + (int32_t)(30.0f * beyond);
            if (beyond > 5.5f)
                continue;
            if (beyond < 0.0f)
                break;                               /* (they come in order) */
            l = 30.0f + (t[i].x - beyond * tan_) * foc * near_ * 0.25f;
            w = t[i].r * (1.35f - 0.10f * beyond) * foc * near_ * 0.25f;
            xa = clamp_((int32_t)(l - w + 0.5f), 0, WG);
            xb = clamp_((int32_t)(l + w + 0.5f), 0, WG);
            for (m = xa; m < xb; m++)
                lit[m] = lit[m] < keep ? lit[m] : (uint8_t)keep;
        }
        if (who)
            for (m = 0; m < WG; m++) {
                lit[m] = (uint8_t)(lit[m] * (255 - th[m]) >> 8);
                if (th[m] > 110u)
                    run(p + m * 4, 4, 0u);
            }
        /* the path: long cuts, that go where it goes. Each is found where it crosses this row, and laid down whole */
        xl = xr = -1;
        if (c > 0.12f) {
            float idx = 1.0f / dadx, wl = 0.80f - (float)(rough((int32_t)(along * 14.0f), 9) - 128) * 0.0016f, wr = 0.80f - (float)(rough((int32_t)(along * 14.0f), 70) - 128) * 0.0016f, p0 = (across + sway) * g, dp = dadx * g, idp = 1.0f / dp, fx, q0 = (-wl - across) * idx, q1 = (wr - across) * idx;
            int32_t id, end;
            if (q1 > 0.0f && q0 < WF) {
                xl = q0 < 0.0f ? 0 : (int32_t)q0;
                xr = q1 > WF ? W : (int32_t)q1;
                id = (int32_t)(p0 + dp * (float)xl);
                end = (int32_t)(p0 + dp * (float)xr) + 1;
                for (fx = ((float)id - p0) * idp; id <= end; id++, fx += idp) {
                    int32_t b, w, e, ca, cb, at = clamp_((int32_t)fx, 0, W - 1), xc = (int32_t)(fx * 256.0f);
                    float e0 = fx - q0, e1 = q1 - fx;
                    b = rough((int32_t)((along + dsdx * fx) * 17.0f) + (int32_t)(mixed((uint32_t)id << gs) & 127u), (int32_t)((uint32_t)id << gs >> 7) * 13);
                    w = clamp_((b - 46) * 17, 0, 850);           /* (no wider than half of what is between them at their closest: so another can come) */
                    w = w * lit[at >> 2] >> 8;
                    if (id & 1)
                        w = w * (int32_t)(gt * 256.0f) >> 8;
                    e0 = (e0 < e1 ? e0 : e1) * dadx;             /* (thinner, by the edge) */
                    if (e0 < 0.15f)
                        w = (int32_t)((float)w * fm_clampf(0.25f + 5.0f * e0, 0.0f, 1.0f));
                    if (w < 16)
                        continue;
                    ca = xc - w;                     /* its two sides, in 1/256 of a dot */
                    cb = xc + w;
                    b = (ca + 127) >> 8;
                    e = (cb + 128) >> 8;
                    if (b < 0)
                        b = 0, ca = -256;
                    if (e > W - 1)
                        e = W - 1, cb = W * 256 + 256;
                    if (b >= e) {                    /* less than a dot or so */
                        int32_t v = tone * (w * 2 < 256 ? w * 2 : 256) >> 8;
                        if (b < W && e >= 0 && v > 8)
                            p[b] = (uint8_t)v;
                        continue;
                    }
                    {
                        int32_t v = tone * clamp_(b * 256 - ca + 128, 0, 256) >> 8, z = tone * clamp_(cb - e * 256 + 128, 0, 256) >> 8;
                        if (v > 8)
                            p[b] = (uint8_t)v;
                        if (z > 8)
                            p[e] = (uint8_t)z;
                        run(p + b + 1, e - b - 1, (uint32_t)tone);
                    }
                }
            }
        }
        /* the wood's floor: short ones across, few. Every four dots, and straight between */
        {
            int32_t A = q16(across), dA = q16(dadx), X = (int32_t)(along * 1024.0f), dX = (int32_t)(dsdx * 1024.0f), aF = q16(along * f + 8.0f), dF = q16(dsdx * f), df = (int32_t)(per2 / f * 256.0f), gf = (int32_t)(tt * 256.0f), calm = 46 + (int32_t)(42.0f * fm_clampf((away - 1.2f) * 0.8f, 0.0f, 1.0f)), v0 = -512, m0 = 0;
            for (i = 0; i <= W; i += 4) {
                int32_t v = -512, mm = 0;
                if (i < xl || i >= xr) {
                    int32_t a4 = A + dA * i, x4 = X + dX * i, l = aF + dF * i + (rough(a4 * 11 >> 16, x4 * 6 >> 10) - 128) * 393, id = near_id(l), b;
                    b = rough((a4 >> 8) * 42 / 256 + (int32_t)(mixed((uint32_t)id << shift) & 127u), (int32_t)((uint32_t)id << shift >> 8) * 13) - 138;
                    if (b > 0) {
                        int32_t w = (b * 11 > 461 ? 461 : b * 11) * lit[i >= W ? WG - 1 : i >> 2] >> 8;
                        w = id & 1 ? w * gf >> 8 : w;
                        if (w >= 16) {
                            v = w - ((off_id(l, id) >> 4) * df >> 12) + 128;
                            v = v < -512 ? -512 : v;
                            mm = w * 2 < 256 ? w * 2 : 256;
                        }
                    }
                }
                if (i && (v > 0 || v0 > 0)) {
                    int32_t d = (v - v0) >> 2, u = v0;
                    m0 = mm > m0 ? mm : m0;
                    for (k = i - 4; k < i; k++, u += d) {
                        int32_t z = calm * (u < m0 ? u : m0) >> 8;
                        if (z > 8 && (k < xl || k >= xr))
                            p[k] = (uint8_t)(128 + z);
                    }
                }
                v0 = v;
                m0 = mm;
            }
        }
    }
    /* the trees, each after its own boughs and the grass that is beyond it, the furthest first */
    for (i = 0, from = 0u; i < n; i++) {
        strokes(from, M.wood.upto[i]);
        from = M.wood.upto[i];
        trunk(&t[i], foc, hor, moon - t[i].x / t[i].z, t[i].z > K.w_whoz);
    }
    strokes(from, M.wood.ns);
}
