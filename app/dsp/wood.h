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
        K.w_left = 9u + (rnd() >> 9) % 13u;
        K.w_to = unit() < 0.16f ? 0.0f : (unit() < 0.5f + 0.35f * K.pan ? 1.0f : -1.0f) * span_(0.13f, 0.25f);
        if (fm_fabsf(K.w_turn + K.w_to * 5.0f) > 1.7f)           /* (it winds, but it is going somewhere) */
            K.w_to = -K.w_to;
    }
    K.w_left--;
    K.w_kap += (K.w_to - K.w_kap) * 0.24f;
    K.w_turn = K.w_turn * 0.985f + K.w_kap * WSTEP;
    M.wood.kap[k] = K.w_kap;
    M.wood.id[k] = rnd() | 1u;
}
static void wood_born(void)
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
                    g[k] = part_of(((ix + (k & 1u)) % o) * 7919u + ((iy + (k >> 1)) % o) * 104729u + o, K.seed);
                v += a * (g[0] + (g[1] - g[0]) * fx + (g[2] - g[0] + (g[0] - g[1] - g[2] + g[3]) * fx) * fy);
            }
            M.wood.n[y * 128 + x] = (uint8_t)(int32_t)fm_clampf((v - 0.5f) * 330.0f + 128.0f, 0.0f, 255.0f);
        }
    K.w_at = 0u;
    K.w_s = K.w_kap = K.w_to = K.w_turn = K.w_look = K.w_face = 0.0f;
    K.w_left = 6u;
    for (i = 0; i < WP; i++)
        wood_on(i);
    K.w_moon = both() * 0.35f;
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
/* a stroke, thick to thin; dark (0) or light, in dots */
static inline uint8_t between_(uint32_t a, uint32_t b)             /* the dot between two: half way, if they are in one ink */
{
    if (!((a ^ b) & 128u) || !a || !b) {
        uint32_t in = (a | b) & 128u, v = ((a & 127u) + (b & 127u)) >> 1;
        return (uint8_t)(v ? in | v : (a | b) == 128u ? 128u : 0u);
    }
    return (uint8_t)a;
}
static void stroke(float x0, float y0, float x1, float y1, float sag, float w0, float w1, uint32_t v)
{
    float dx = x1 - x0, dy = y1 - y0, ax = fm_fabsf(dx), ay = fm_fabsf(dy) + 2.0f * fm_fabsf(sag), len = ax > ay ? ax : ay, t, by;
    int32_t n = (int32_t)len + 1, i;
    if (len > 500.0f || (x0 < 0.0f && x1 < 0.0f) || (x0 > WF && x1 > WF))
        return;
    by = fm_fabsf(sag) + fm_maxf(w0, w1) + 2.0f;
    if (fm_minf(y0, y1) - by > (float)M.wood.end || fm_maxf(y0, y1) + by < (float)M.wood.top)          /* (not in this band) */
        return;
    by = 1.0f / (float)n;
    for (i = 0, t = 0.0f; i <= n; i++, t += by) {
        float px = x0 + dx * t, py = y0 + dy * t + sag * 4.0f * t * (1.0f - t), wide = w0 + (w1 - w0) * t;
        int32_t cx = (int32_t)(px + 256.0f) - 256, cy = (int32_t)(py + 256.0f) - 256, k = (int32_t)(wide * 2.0f + 0.5f), e, g;
        k = k < 1 ? 1 : k;
        if (ax > ay) {                               /* (a nib held square to the way it goes) */
            cy -= k >> 1;
            if ((uint32_t)cx < LOOK_W)
                for (e = cy < M.wood.top ? M.wood.top : cy, g = cy + k > M.wood.end ? M.wood.end : cy + k; e < g; e++)
                    fb[e * W + cx] = (uint8_t)v;
        } else {
            cx -= k >> 1;
            if (cy >= M.wood.top && cy < M.wood.end)
                for (e = cx < 0 ? 0 : cx, g = cx + k > W ? W : cx + k; e < g; e++)
                    fb[cy * W + e] = (uint8_t)v;
        }
    }
}
/* one trunk. side: where the moon is, -1..1 */
static void trunk(const trunk_t *t, float foc, float hor, float side, int shows)      /* shows: somebody is in front of it, or may be */
{
    float iz = 1.0f / t->z, per = foc * iz, base = hor + EYE * per, top = hor - (t->tall - EYE) * per, tt, f, haze = fm_clampf((t->z - 5.0f) * 0.075f, 0.0f, 1.0f), lit = side < 0.0f ? -1.0f : 1.0f, strong, close;
    uint32_t shift, i, solid = 128u + (uint32_t)(int32_t)(haze * 40.0f);
    int32_t y, y1 = (int32_t)base, y0 = (int32_t)top, x, from_ = 0, to = 0;
    solid = haze < 0.03f ? 0u : solid;
    y0 = y0 < M.wood.top ? M.wood.top : y0;
    y1 = y1 > M.wood.end - 1 ? M.wood.end - 1 : y1;
    if (y1 < M.wood.top)
        return;
    f = spaced(per, 5.5f, &tt, &shift);
    close = smooth_(fm_clampf((t->z - 1.25f) * 0.55f, 0.0f, 1.0f));        /* (right beside us it closes up, black: white cuts going by that fast would flicker) */
    strong = (0.80f + 0.20f * fm_fabsf(side)) * close;
    /* its boughs first, behind it */
    if (t->z < 13.0f)
        for (i = 0; i < 5u; i++) {
            float h = t->tall * (0.34f + 0.12f * (float)i + 0.08f * part_of(t->id, 20u + i)), way = (i & 1u) ? 1.0f : -1.0f, len = (0.55f + 1.1f * part_of(t->id, 30u + i)) * (1.25f - h / t->tall), w = t->r * 0.42f * (1.15f - h / t->tall);
            float bx = 120.0f + (t->x + t->lean * h) * per, by = hor - (h - EYE) * per, ex = bx + way * len * per, ey = by - len * per * (0.25f + 0.9f * part_of(t->id, 40u + i));
            if (by < -90.0f || fm_maxf(by, ey) + 0.3f * len * per + 3.0f < (float)M.wood.top || fm_minf(by, ey) - (0.75f * len + w) * per - 3.0f > (float)M.wood.end)
                continue;
            stroke(bx, by, ex, ey, 0.12f * len * per, w * per, 0.35f * w * per + 0.3f, solid);
            stroke(bx + 0.55f * (ex - bx), by + 0.55f * (ey - by) + 0.11f * len * per, bx + 0.8f * (ex - bx) - way * 0.1f * len * per, ey - 0.5f * len * per, 0.05f * len * per, 0.45f * w * per, 0.3f, solid);
            stroke(ex, ey, ex + way * 0.35f * len * per, ey - 0.15f * len * per, -0.05f * len * per, 0.32f * w * per + 0.2f, 0.25f, solid);
            if (close > 0.6f && (way * lit > 0.0f || per > 30.0f))     /* and the moon along the top of it */
                stroke(bx + 0.15f * (ex - bx), by + 0.15f * (ey - by) + (0.06f * len - 0.55f * w) * per, bx + 0.85f * (ex - bx), by + 0.85f * (ey - by) + (0.06f * len - 0.25f * w) * per, 0.05f * len * per, 0.16f * w * per, 0.2f, 84u);
        }
    for (y = y0; y <= y1; y++) {
        if ((y & 1) && to > from_ && t->z > 4.5f) {              /* (not near: every other row is the one above it again) */
            for (x = from_; x < to; x++)
                fb[y * W + x] = fb[(y - 1) * W + x];
            to = from_;
            continue;
        }
        float h = EYE + (hor - (float)y) * t->z / foc, up = h / t->tall, wob = (float)(rough((int32_t)(h * 26.0f), (int32_t)(t->id & 127u)) - 128) * (1.0f / 128.0f);
        float flare = h < 0.9f ? (0.9f - h) * (0.9f - h) * 1.25f : 0.0f, hw = t->r * (1.05f - 0.85f * up) * (1.0f + flare) + t->r * 0.10f * wob, cx = 120.0f + (t->x + t->lean * h + t->r * 0.55f * (float)(rough((int32_t)(h * 9.0f) + 40, (int32_t)(t->id >> 8 & 127u)) - 128) * (1.0f / 128.0f)) * per, ihw, u, du, bow = fm_clampf((h - EYE) * t->r * iz * 0.9f, -0.45f, 0.45f);
        int32_t xa, xb;
        uint8_t *p;
        hw *= per;
        if (hw < 0.35f)
            hw = 0.35f;
        xa = (int32_t)(cx - hw + 0.5f);
        xb = (int32_t)(cx + hw + 0.5f);
        if (xb <= 0 || xa >= W)
            continue;
        ihw = lit / hw;
        xa = xa < 0 ? 0 : xa;
        xb = xb > W ? W : xb;
        from_ = xa;
        to = xb;
        u = ((float)xa + 0.5f - cx) * ihw;
        du = ihw;
        p = fb + y * W + xa;
        if (hw < 2.2f) {                             /* far off it is a line, and one light edge */
            for (x = xa; x < xb; x++, p++, u += du)
                *p = (uint8_t)(u > 0.35f && haze < 0.75f ? 128u + 58u : solid);
            continue;
        }
        {
            int32_t U = q16(u), dU = q16(du), H = q16(h * f), B = q16(bow * f), R = (int32_t)(0.05f * t->r * f * 2048.0f), was = -99999, from = 0, dn = (int32_t)(per / f * 256.0f), hy = (int32_t)(h * 30.0f), grow = (int32_t)(tt * 256.0f), full = (int32_t)(1130.0f * strong), rim = hw > 5.0f && close > 0.1f ? 65536 - (int32_t)(9176.0f * close) : 99999, tone = 58 + (int32_t)(40.0f * close - 14.0f * haze), second = haze > 0.45f ? 128 : 0;
            const uint8_t *th = M.wood.thin + (y >> 2) * WG;
            x = xa;
            for (; x < xb && U < -29500; x++, U += dU)           /* the side the moon isn't */
                *p++ = (uint8_t)solid;
            for (; x < xb && (dU > 0 || U >= -29500); x++, U += dU) {
                int32_t l = H + (int32_t)((int32_t)((U >> 8) * (U >> 8)) >> 8) * (B >> 8), m = 0, id, w;
                l += (rough(U * 22 >> 16, hy) - 128) * R;
                id = near_id(l);
                if (id != was) {
                    was = id;
                    from = -29500 + (int32_t)((mixed(((uint32_t)id << shift) ^ t->id) & 255u) * 295u);          /* each starts at the lit edge, and goes so far round */
                }
                w = U - from;
                if (w > 0) {
                    w = (w > 48000 ? 48000 : w) >> 8;
                    w = w * full >> 8;
                    w = w > 700 ? 700 : w;
                    w = id & 1 ? w * grow >> 8 : w;
                    if (shows)
                        w = w * (255 - th[x >> 2]) >> 8;
                    m = cut_(w, (off_id(l, id) >> 4) * dn >> 12, tone);
                }
                if (U > rim && m < tone - 14 && (!shows || th[x >> 2] < 120))          /* the edge itself, against the dark behind */
                    m = tone - 14;
                *p++ = (uint8_t)(m > 10 ? second + m : shows && th[x >> 2] > 110 ? 0 : (int32_t)solid);
            }
            for (; x < xb; x++)
                *p++ = (uint8_t)solid;
        }
    }
}
static void wood(const view_t *v, float dt)
{
    mark_t q;
    trunk_t *t = M.wood.t;
    float px[WP], pz[WP], ph[WP], h, x, z, c, s, foc = 132.0f, hor = 116.0f + 3.0f * K.tide, moon, mx, tan_, go, pace;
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
    if (moon > 0.62f) K.w_moon -= (moon - 0.62f) * fm_minf(dt * 0.5f, 1.0f);
    if (moon < -0.62f) K.w_moon -= (moon + 0.62f) * fm_minf(dt * 0.5f, 1.0f);
    moon = fm_clampf(moon, -1.1f, 1.1f);
    tan_ = fm_sinf(moon) / fm_cosf(moon);
    mx = 120.0f + foc * tan_;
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
    K.w_who += dt * fm_clampf(v->pace, 0.7f, 1.4f);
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
    M.wood.turn = (int32_t)((K.w_bear + K.w_face) * foc);
    for (i = 0; i <= W / 8 + 1; i++)                 /* the far trees: how much of a ragged edge */
        M.wood.far_[i] = 13.0f - hor + 13.0f * softly((float)(i * 8 + M.wood.turn) * 0.105f, 3.5f) + 11.0f * softly((float)(i * 8 + M.wood.turn) * 0.62f, 40.5f);
    for (i = 0; i < WP; i++) {
        M.wood.px[i] = px[i];
        M.wood.pz[i] = pz[i];
        M.wood.ph[i] = ph[i];
    }
    M.wood.hor = hor;
    M.wood.moon = moon;
    M.wood.mx = mx;
    M.wood.tan_ = tan_;
    M.wood.many = n;
}
/* so many rows of it, from this one. (A band at a time, while the one before is sent to the screen: that is a third of a frame that was only waited for) */
static void wood_band(int32_t top, int32_t rows)
{
    const trunk_t *t = M.wood.t;
    const float *px = M.wood.px, *pz = M.wood.pz, *ph = M.wood.ph, foc = 132.0f, hor = M.wood.hor, moon = M.wood.moon, mx = M.wood.mx, my = 44.0f, tan_ = M.wood.tan_;
    float h, x, z, c, s;
    int32_t i, k, y, n = M.wood.many;
    uint32_t j;
    M.wood.top = top;
    M.wood.end = top + rows;
    /* the sky: the grain of the block, that parts round the moon. It turns as we turn */
    {
        float bend_[W / 8 + 2];                      /* the grain's own wandering */
        int32_t turn = M.wood.turn, low = (int32_t)hor + 7;
        for (y = top; y < low && y < top + rows; y++) {
            float dy = (float)y - my, dy2 = dy * dy, dim = 0.10f + 0.34f * fm_clampf((float)y / hor, 0.0f, 1.0f);
            uint8_t *p = fb + y * W;
            const uint8_t *th = M.wood.thin + (y >> 2) * WG;
            for (i = 0; i <= W / 8 + 1; i++)
                bend_[i] = softly((float)(i * 8 + turn) * 0.085f, (float)y * 0.16f) * 1.15f;
            for (i = 0; i <= W / 4; i++) {           /* (worked out every four dots, and straight between) */
                float dx = (float)(i * 4) - mx, r2 = dx * dx + dy2, q_;
                if (r2 < 190.0f)
                    r2 = 190.0f;
                q_ = i & 1 ? 0.5f * (bend_[i >> 1] + bend_[(i >> 1) + 1]) : bend_[i >> 1];
                M.wood.l[i] = q16(dy * (1.0f - 260.0f / r2) * 0.133f + q_ + 64.0f);
                M.wood.w[i] = (int16_t)(int32_t)((dim + 1500.0f / (r2 + 5200.0f)) * 3.7f * 256.0f * (1.0f - (float)th[i < WG ? i : WG - 1] * (1.0f / 255.0f)));
            }
            for (i = 0; i < W; i += 4) {
                int32_t l = M.wood.l[i >> 2], dl = (M.wood.l[(i >> 2) + 1] - l) >> 2, w = M.wood.w[i >> 2], e = i + 4, id, b, x_ = i;
                float f0 = M.wood.far_[i >> 3] + (float)y, f1 = M.wood.far_[(i >> 3) + 1] + (float)y;
                if ((i & 4 ? 0.5f * (f0 + f1) : f0) > 0.0f) {
                    for (; x_ < e; x_ += 2) {                                  /* (every other dot, here and in the sky and on the ground) */
                        b = rough((x_ + turn) * 5, y >> 4) - 168;
                        p[x_] = (uint8_t)(168 - clamp_(b, 0, 40));
                    }
                    continue;
                }
                for (; x_ < e; x_ += 2, l += 2 * dl) {
                    id = l >> 16;
                    b = rough(((x_ + turn) >> 1) + id * 37, id * 11);              /* (a cut goes so far, and stops) */
                    b = clamp_((b - 62) * 6, 0, 256);
                    b = cut_(b * w >> 8, off_id(l - 0x8000, id) * 15 >> 9, 78);
                    p[x_] = (uint8_t)(b > 8 ? 128 + b : 0);
                }
            }
            for (i = 1; i < W; i += 2)
                p[i] = i < W - 1 ? between_(p[i - 1], p[i + 1]) : p[i - 1];
            if (dy2 < 15.5f * 15.5f)                 /* the moon: cut right away, all but a ridge or two the gouge left */
                for (i = clamp_((int32_t)mx - 16, 0, W); i < clamp_((int32_t)mx + 17, 0, W); i++) {
                    float r2 = ((float)i - mx) * ((float)i - mx) + dy2;
                    if (r2 < 15.5f * 15.5f)
                        p[i] = (uint8_t)(r2 > 14.6f * 14.6f ? 66 : rough(i + turn, y * 5) > 214 ? 54 : 80);
                }
        }
        /* the ground: each row of it is one distance off */
        for (y = low > top ? low : top; y < top + rows; y++) {
            float away = foc * EYE / ((float)y + 0.5f - hor), f, tt, g, gt, sway, a, across, dadx, dsdx, along, haze = fm_clampf((away - 4.0f) * 0.085f, 0.0f, 1.0f);
            uint8_t *p = fb + y * W;
            const uint8_t *th = M.wood.thin + (y >> 2) * WG;
            uint32_t shift, gs;
            int32_t m;
            /* where the path is, that far off, and which way it is going (the rows come nearer, the steps are taken back) */
            for (k = 1; k < WP - 1 && pz[k] < away; k++) {}
            a = (away - pz[k - 1]) / fm_maxf(pz[k] - pz[k - 1], 0.05f);
            a = fm_clampf(a, -1.0f, 1.5f);
            h = ph[k];
            c = fm_cosf(h);
            s = fm_sinf(h);
            x = px[k - 1] + (px[k] - px[k - 1]) * a;
            along = ((float)(K.w_at & 1023u) + (float)(k - 1) + a) * WSTEP;
            dadx = away / foc;
            across = (-119.5f * dadx - x) * c;
            dsdx = dadx * s;
            along += (-119.5f * dadx - x) * s;
            dadx *= c;
            f = spaced(foc * EYE / (away * away) * 0.62f, 5.0f, &tt, &shift);
            g = spaced(foc / away, 7.0f, &gt, &gs);
            sway = 0.055f * softly(along * 5.0f, 21.0f) + 8.0f;
            for (m = 0; m < W; m++)
                M.wood.dark[m] = 0u;
            for (i = 0; i < n; i++) {                /* the trunks' shadows, away from the moon */
                float beyond = t[i].z - away, l = t[i].x - beyond * tan_, w;
                int32_t xa, xb, shade = (int32_t)(230.0f - 30.0f * beyond);
                if (beyond < 0.0f || beyond > 5.5f)
                    continue;
                w = t[i].r * (1.35f - 0.10f * beyond) * foc / away;
                xa = clamp_((int32_t)(120.0f + l * foc / away - w), 0, W);
                xb = clamp_((int32_t)(120.0f + l * foc / away + w) + 1, 0, W);
                for (m = xa; m < xb; m++)
                    M.wood.dark[m] = M.wood.dark[m] > shade ? M.wood.dark[m] : (uint8_t)shade;
            }
            {
                int32_t A = q16(across), dA = q16(dadx), X = (int32_t)(along * 1024.0f), dX = (int32_t)(dsdx * 1024.0f), P = q16((across + sway) * g), dP = q16(dadx * g), F = q16(along * f + 8.0f), dF = q16(dsdx * f), was = -1, wf = -1, hold = 0, hf = 0;
                int32_t calm = 46 + (int32_t)(42.0f * fm_clampf((away - 1.2f) * 0.8f, 0.0f, 1.0f)), wide[2], dp = (int32_t)(foc / away / g * 256.0f), df = (int32_t)(foc * EYE / (away * away) * 0.62f / f * 256.0f), gg = (int32_t)(gt * 256.0f), gf = (int32_t)(tt * 256.0f), tone = 104 - (int32_t)(24.0f * haze), bare = haze > 0.03f ? 128 + (int32_t)(haze * 40.0f) : 0, b, id, w, lit;
                wide[0] = q16(0.80f) - (rough((int32_t)(along * 14.0f), 9) - 128) * 105;
                wide[1] = q16(0.80f) - (rough((int32_t)(along * 14.0f), 70) - 128) * 105;
                for (i = 0; i < W; i++, A += dA, X += dX, P += dP, F += dF) {
                    int32_t edge = (A < 0 ? -A : A) - wide[A > 0];
                    if (edge >= 0 && (i & 1)) {      /* (the wood's floor, every other dot: the rest is between, below) */
                        p[i] = 1u;
                        continue;
                    }
                    lit = (255 - M.wood.dark[i]) * (255 - th[i >> 2]) >> 8;
                    if (edge < 0) {                  /* the path: long cuts, that go where it goes */
                        id = near_id(P);
                        if (id != was) {
                            was = id;
                            hold = (int32_t)(mixed((uint32_t)id << gs) & 127u);
                        }
                        b = rough((X * 17 >> 10) + hold, (int32_t)((uint32_t)id << gs >> 7) * 13);
                        w = clamp_((b - 46) * 17, 0, 850);           /* (no wider than half of what is between them at their closest: so another can come) */
                        w = w * lit >> 8;
                        w = id & 1 ? w * gg >> 8 : w;
                        if (edge > -9800)
                            w = w * (3277 - edge) / 13077;
                        b = cut_(w, (off_id(P, id) >> 4) * dp >> 12, tone);
                    } else {                         /* the wood's floor: short ones across, few */
                        int32_t l = F + (rough(A * 11 >> 16, X * 6 >> 10) - 128) * 393;
                        id = near_id(l);
                        if (id != wf) {
                            wf = id;
                            hf = (int32_t)(mixed((uint32_t)id << shift) & 127u);
                        }
                        b = rough((A >> 8) * 42 / 256 + hf, (int32_t)((uint32_t)id << shift >> 8) * 13) - 138;
                        if (b > 0) {
                            w = (b * 11 > 461 ? 461 : b * 11) * lit >> 8;
                            w = id & 1 ? w * gf >> 8 : w;
                            b = cut_(w, (off_id(l, id) >> 4) * df >> 12, calm);
                            b = b > 8 ? 128 + b : 0;
                        } else
                            b = 0;
                    }
                    p[i] = (uint8_t)(b > 8 ? b : th[i >> 2] > 110 ? 0 : bare);
                }
                for (i = 1; i < W; i += 2)
                    if (p[i] == 1u)
                        p[i] = i < W - 1 && p[i + 1] > 127u ? between_(p[i - 1] > 127u ? p[i - 1] : 128u, p[i + 1]) : p[i - 1] > 127u ? p[i - 1] : (uint8_t)bare;
            }
        }
    }
    /* the trees and the grass at the path's edge, the furthest first */
    for (i = 0, k = WP - 2; i < n || k >= 0;) {
        if (i < n && (k < 0 || t[i].z >= pz[k])) {
            trunk(&t[i], foc, hor, moon - t[i].x / t[i].z, t[i].z > K.w_whoz);
            i++;
            continue;
        }
        if (pz[k] > 0.9f && pz[k] < 9.0f)
            for (j = 0; j < 6u; j++) {
                uint32_t id = M.wood.id[(K.w_at + (uint32_t)k) % WP] + j * 131u, m;
                float off = (j & 1u ? 1.0f : -1.0f) * (0.84f + 0.75f * part_of(id, 50u) * part_of(id, 51u)), more = part_of(id, 52u) * WSTEP, per, tall;
                x = px[k] + off * fm_cosf(ph[k]) + more * fm_sinf(ph[k]);
                z = pz[k] - off * fm_sinf(ph[k]) + more * fm_cosf(ph[k]);
                if (z < 1.15f || part_of(id, 53u) < 0.3f)
                    continue;
                per = foc / z;
                if (hor + EYE * per < (float)top || hor + 0.55f * per > (float)(top + rows))
                    continue;
                tall = (0.10f + 0.20f * part_of(id, 54u)) * per;
                for (m = 0; m < 5u; m++) {
                    float ink_ = 34.0f * fm_clampf((z - 1.3f) * 0.7f, 0.0f, 1.0f), at = ((float)m - 2.0f) * 0.045f * per, over_ = ((float)m - 2.0f + 1.5f * (part_of(id, 60u + m) - 0.5f)) * 0.30f * tall;
                    uint32_t dim = M.wood.thin[(uint32_t)clamp_((int32_t)(hor + per) >> 2, 0, WG - 1) * WG + (uint32_t)clamp_((int32_t)(120.0f + x * per) >> 2, 0, WG - 1)];
                    if (dim > 120u)
                        continue;
                    stroke(120.0f + x * per + at, hor + EYE * per, 120.0f + x * per + at + over_, hor + EYE * per - tall * (0.65f + 0.5f * part_of(id, 70u + m)), -0.12f * tall, 0.016f * per, 0.2f, (m == 1u || m == 3u ? 48u : 128u + 40u) + (uint32_t)(int32_t)ink_);
                }
            }
        k--;
    }
}
