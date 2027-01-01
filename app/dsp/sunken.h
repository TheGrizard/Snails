/* SPDX-License-Identifier: MPL-2.0 */
/* SUNKEN (part of look.c): a city at the bottom of the sea. (The owner's: "an underwater visual for like a sunken city".)
 * We drift through it, over the roofs and down into the streets, as slowly as a diver sinks; there is as much light as we brought, and what the
 * water has. When something is struck, a long way off, the blow goes out through the water in a ring, as fast as a person walks: what lives
 * in the water glows where it passes, and behind it, for a few seconds, the windows are lit, as if somebody were home. Then they aren't.
 * Something very large goes by, now and then, between the towers.
 *
 * How: the town is a plan, 64 x 64, with no edge to it: how high each square is at its four corners, so that a roof can slope. For each other column of the screen one line is walked across the plan, from the
 * eye outwards, and only what stands higher than all before it is drawn: so no dot is drawn twice. The colour is worked out where a wall or a
 * roof begins and ends, and only added on between, at half the screen's width. What each column holds is only written down first (in fb); it is drawn a
 * band at a time while the one before is sent. (v1.0 drew it all and then sent it, and it was "a bit jerky".) And it is dark down there: he "would expect the
 * bottom of the buildings to fade into gloom and not be able to see as far" */
#define UN 64                                       /* the plan: so many paces square */
#define UC 120                                      /* columns */
#define UFAR 11.5f
#define UBRK 6
#define UZ (1.0f / 16.0f)                           /* a height's step, in paces */
static const float UAT[UBRK] = {1.0f, 2.0f, 3.5f, 5.0f, 7.0f, 9.5f};
#define U M.sunk
/* the water, what is lit by our lamp, what lives in it, the windows: 0..255 */
static const uint8_t SEA[5][4][3] = {
    {{16, 84, 104}, {158, 206, 188}, {70, 255, 214}, {255, 150, 40}},
    {{20, 58, 124}, {164, 190, 204}, {96, 206, 255}, {255, 176, 70}},
    {{26, 92, 60}, {176, 200, 140}, {150, 255, 120}, {255, 128, 52}},
    {{50, 40, 116}, {180, 172, 206}, {196, 130, 255}, {255, 196, 84}},
    {{10, 92, 88}, {196, 190, 156}, {60, 220, 255}, {255, 100, 56}},
};
static uint32_t umix(uint32_t x)
{
    x ^= x >> 15; x *= 0x2C1B3C6Du;
    x ^= x >> 12; x *= 0x297A2D39u;
    return x ^ x >> 15;
}
static inline uint32_t uat(int32_t x, int32_t y) { return (uint32_t)(y & (UN - 1)) * UN + (uint32_t)(x & (UN - 1)); }
static float most4(const uint8_t *h) { uint32_t a = h[0] > h[1] ? h[0] : h[1], b = h[2] > h[3] ? h[2] : h[3]; return (float)(a > b ? a : b) * UZ; }
static float high_at(float x, float y) { return most4(U.h[uat((int32_t)fm_floorf(x), (int32_t)fm_floorf(y))]); }
/* one lot of it, built on. What it is, how high it stands, how high its roof goes over that */
enum { UFLAT, UGABLE, UGABLE2, UHIP, UDOME };
static void lot(int32_t ax, int32_t ay, int32_t bx, int32_t by, float base, float rise, uint32_t roof, uint32_t kind, float fallen)
{
    int32_t i, j, k;
    float fx = both(), fy = both();
    for (j = ay; j < by; j++)
        for (i = ax; i < bx; i++) {
            uint8_t *h = U.h[uat(i, j)];
            float low = 99.0f;
            for (k = 0; k < 4; k++) {
                int32_t vx = i + (k & 1), vy = j + (k >> 1);
                float u = (float)(2 * vx - ax - bx) / (float)(bx - ax), w = (float)(2 * vy - ay - by) / (float)(by - ay), a = fm_fabsf(u), b = fm_fabsf(w), t = base, down = u * fx + w * fy;
                if (roof == UGABLE) t += rise * (1.0f - b);
                else if (roof == UGABLE2) t += rise * (1.0f - a);
                else if (roof == UHIP) t += rise * (1.0f - fm_maxf(a, b));
                else if (roof == UDOME) t += rise * fm_sqrtf(fm_maxf(0.0f, 1.0f - (a * a + b * b) * 0.72f));
                if (fallen > 0.0f && down > 0.30f)                   /* a corner of it is down */
                    t *= fm_clampf(1.0f - fallen * (0.35f + 0.9f * (float)(umix((uint32_t)(vx * 71 + vy * 1237)) & 255u) * (1.0f / 255.0f)), 0.08f, 1.0f);
                t = fm_minf(t, 12.2f);
                h[k] = (uint8_t)(int32_t)(t * 16.0f);
                low = fm_minf(low, t);
            }
            U.kind[uat(i, j)] = (uint8_t)(kind | (low < 0.8f ? 128u : 0u));                             /* (rubble has no windows) */
        }
}

static COLD_FN void sunken_born(void)
{
    uint8_t road[2][UN];
    int32_t i, j, k, x0, y0, x1, y1;
    float best = -1.0f;
    /* the streets: six to nine paces apart, two wide; the town was built before it was planned */
    for (k = 0; k < 2; k++) {
        for (i = 0; i < UN; i++)
            road[k][i] = 0u;
        for (i = (int32_t)(rnd() >> 8 & 3u); i < UN - 3; i += 6 + (int32_t)((rnd() >> 8) % 4u))
            road[k][i] = road[k][i + 1] = 1u;
    }
    for (j = 0; j < UN; j++)
        for (i = 0; i < UN; i++) {
            for (k = 0; k < 4; k++)                  /* (silt, in heaps) */
                U.h[uat(i, j)][k] = (uint8_t)((umix((uint32_t)(((i + (k & 1)) & (UN - 1)) * 71 + ((j + (k >> 1)) & (UN - 1)) * 1237) + K.own) & 31u) == 0u ? 4u : 0u);
            U.kind[uat(i, j)] = 0u;
        }
    for (y0 = 0; y0 < UN; y0 = y1) {                 /* each block of it, in one to four lots */
        while (y0 < UN && road[1][y0]) y0++;
        for (y1 = y0; y1 < UN && !road[1][y1];) y1++;
        for (x0 = 0; x0 < UN && y0 < UN; x0 = x1) {
            int32_t sx, sy, q;
            while (x0 < UN && road[0][x0]) x0++;
            for (x1 = x0; x1 < UN && !road[0][x1];) x1++;
            if (x0 >= UN)
                break;
            sx = x1 - x0 > 3 && unit() < 0.8f ? x0 + 2 + (int32_t)((rnd() >> 8) % (uint32_t)(x1 - x0 - 3)) : x1;
            sy = y1 - y0 > 3 && unit() < 0.8f ? y0 + 2 + (int32_t)((rnd() >> 8) % (uint32_t)(y1 - y0 - 3)) : y1;
            for (q = 0; q < 4; q++) {
                int32_t ax = q & 1 ? sx : x0, bx = q & 1 ? x1 : sx, ay = q & 2 ? sy : y0, by = q & 2 ? y1 : sy;
                float p = unit(), fallen = unit() < 0.30f ? span_(0.35f, 0.9f) : 0.0f;
                int32_t wx = bx - ax, wy = by - ay, less = wx < wy ? wx : wy;
                uint32_t kind = 1u + (rnd() >> 10 & 63u) + (rnd() >> 10 & 1u) * 64u;
                if (wx <= 0 || wy <= 0 || p < 0.13f)                 /* (a square, or a garden) */
                    continue;
                if (p < 0.62f || less < 2)                           /* a house, under its own roof; now and then half a storey more of it at one end */
                    lot(ax, ay, bx, by, span_(1.1f, 2.7f), 0.42f * (float)less + 0.25f, wx > wy ? UGABLE : UGABLE2, kind, fallen);
                else if (p < 0.72f)
                    lot(ax, ay, bx, by, span_(2.4f, 4.0f), 0.0f, UFLAT, kind, fallen);
                else if (p < 0.84f) {                                /* a tower: it steps in, and comes to a point, or doesn't */
                    float t = span_(4.6f, 8.6f);
                    lot(ax, ay, bx, by, t * 0.55f, 0.0f, UFLAT, kind, 0.0f);
                    if (less >= 3)
                        lot(ax + (wx > 3), ay + (wy > 3), bx - 1, by - 1, t, unit() < 0.6f ? span_(1.0f, 2.8f) : 0.0f, UHIP, kind, fallen * 0.6f);
                    else
                        lot(ax, ay, bx, by, t * 0.8f, span_(0.8f, 2.0f), UHIP, kind, fallen * 0.6f);
                } else if (p < 0.93f && wx + wy >= 5) {              /* a church: a long steep roof, and at one end of it a spire */
                    lot(ax, ay, bx, by, 1.9f, 1.5f, wx > wy ? UGABLE : UGABLE2, kind, fallen);
                    if (less >= 2)
                        lot(ax, ay, ax + 2, ay + 2, 4.2f, span_(3.0f, 5.5f), UHIP, kind, 0.0f);
                } else {                                             /* something with a dome */
                    float t = span_(1.8f, 3.4f);
                    lot(ax, ay, bx, by, t, 0.0f, UFLAT, kind, 0.0f);
                    lot(ax, ay, ax + less, ay + less, t + 0.5f, 0.52f * (float)less, UDOME, kind, 0.0f);
                }
            }
        }
    }
    /* we start over a crossing, high up, looking the longest way there is */
    for (i = 0; i < 60; i++) {
        float x = unit() * (float)UN, y = unit() * (float)UN, a = unit(), r, o = 0.0f;
        for (r = 0.0f; r < 14.0f; r += 0.7f)
            o += high_at(x + r * cosine(a), y + r * sine(a)) < 3.2f ? 1.0f : -1.0f;
        if (high_at(x, y) < 0.5f && o > best) {
            best = o;
            U.x = x;
            U.y = y;
            U.a = a;
        }
    }
    U.z = unit() < 0.25f ? span_(3.6f, 5.4f) : span_(1.1f, 2.5f);          /* (over the roofs, or down between them) */
    U.va = U.vz = U.roll = 0.0f;
    U.look_t = 0.0f;
    U.deep = U.z > 3.5f ? span_(1.0f, 3.2f) : span_(1.2f, 4.6f);
    U.deep_t = span_(14.0f, 30.0f);
    U.go = 0.45f;
    U.hues = (rnd() >> 9) % 5u;
    for (i = 0; i < 3; i++)
        U.wave[i].a = 0.0f;
    U.gap = 6.0f;
    U.big_t = span_(26.0f, 45.0f);
    U.big = 0;
    U.tower_ok = 0;
    for (i = 0; i < (int32_t)USNOW; i++) {
        U.snow[i][0] = (uint16_t)rnd();
        U.snow[i][1] = (uint16_t)(rnd() >> 7);
        U.snow[i][2] = (uint16_t)(rnd() >> 11);
    }
    K.burst = 0xFFFFFFFFu;
}
/* where the next blow will come from: something tall, some way off, on that side if one is asked for */
static void tower_new(float side)
{
    uint32_t i;
    float best = -9.0f;
    for (i = 0; i < 40u; i++) {
        float a = U.a + 0.32f * both(), r = span_(5.0f, 12.0f), x = U.x + r * cosine(a), y = U.y + r * sine(a), s;
        s = high_at(x, y) - 7.0f * fm_fabsf((a - U.a) * 3.0f - side) * (side > 1.5f ? 0.0f : 1.0f);
        if (s > best) {
            best = s;
            U.tx = fm_floorf(x) + 0.5f;
            U.ty = fm_floorf(y) + 0.5f;
        }
    }
    U.tower_ok = 1;
}
static void blow(float a)
{
    uint32_t i, n = 0;
    for (i = 1; i < 3u; i++)
        if (U.wave[i].a <= 0.0f || U.wave[i].r > U.wave[n].r)
            n = U.wave[n].a <= 0.0f ? n : i;
    U.wave[n].x = U.tx;
    U.wave[n].y = U.ty;
    U.wave[n].r = 0.3f;
    U.wave[n].a = a;
    U.wave[n].id = rnd();
    U.tower_ok = 0;
}
static void sunken_go(float dt, float pace)
{
    float c, s, r, top, want, near_ = 0.0f, hd;
    int32_t k;
    /* which way: every so often the most open of eleven, seen from here; and we come round to it as slowly as something that weighs a lot */
    U.look_t -= dt;
    if (U.look_t <= 0.0f) {
        float best = -1e9f;
        for (k = -5; k <= 5; k++) {
            float a = U.a + (float)k * 0.045f, o = -0.35f * fm_fabsf((float)k) + 0.5f * unit();
            for (r = 0.8f; r < 11.0f; r += 0.8f) {
                float h = high_at(U.x + r * cosine(a), U.y + r * sine(a)) + 0.5f - U.z;
                if (h > 0.0f) {
                    o -= (12.0f - r) * (h > 1.5f ? 1.0f : 0.35f);
                    if (h > 1.5f)
                        break;
                }
            }
            if (o > best) {
                best = o;
                U.to = a;
            }
        }
        U.look_t = 1.3f;
    }
    hd = U.to - U.a;
    U.va += (fm_clampf(hd * 0.5f, -0.026f, 0.026f) - U.va) * fm_minf(1.0f, dt * 0.7f);
    U.a += U.va * dt * pace;
    ease(&U.roll, U.va * 3.2f + 0.022f * sine(K.t * 0.037f), dt * 0.6f);
    /* how deep: down in the street for a while, then over the roofs; and never into anything */
    U.deep_t -= dt;
    if (U.deep_t <= 0.0f) {
        U.deep = U.deep < 2.0f ? span_(2.6f, 5.0f) : unit() < 0.7f ? span_(0.8f, 1.6f) : span_(2.2f, 4.0f);
        U.deep_t = span_(22.0f, 48.0f);
    }
    c = cosine(U.a);
    s = sine(U.a);
    top = 0.0f;
    for (r = 0.0f; r < 4.4f; r += 0.55f)
        for (k = -1; k <= 1; k++) {
            float h = high_at(U.x + r * c - (float)k * 0.42f * s, U.y + r * s + (float)k * 0.42f * c);
            if (h > top)
                top = h;
            if (r < 1.3f && h > near_)
                near_ = h;
        }
    want = fm_maxf(U.deep, top + 0.55f) - U.z;
    U.vz += (fm_clampf(want * 0.45f, -0.20f, 0.48f) - U.vz) * fm_minf(1.0f, dt * 0.9f);
    U.z += U.vz * dt * pace;
    if (U.z < near_ + 0.3f)
        U.z += (near_ + 0.3f - U.z) * fm_minf(1.0f, dt * 2.5f);
    /* (there is no getting over a tower in time: then we hang there, until we are) */
    ease(&U.go, top + 0.35f > U.z ? 0.05f : 0.46f, dt * 0.8f);
    U.x += c * U.go * dt * pace;
    U.y += s * U.go * dt * pace;
}
static float upale(int32_t t8) { return fm_expf(-0.235f * 0.125f * (float)t8); }

/* a stretch of one column: from row `top` down, n of them; its colour at the top, and what is added a row; how much of the top dot is it */
typedef struct { int32_t r, g, b; } ucol_t;
typedef struct { uint8_t top, n, part, pad; uint16_t pane, g; int16_t dg; uint16_t pad2; uint32_t rb, d; } useg_t;
typedef struct { int32_t hh, dh, top, half, mid, inv; uint32_t id; uint16_t r, g, b; uint8_t across, dark, few, pad; } upane_t;      /* its windows */
#define USEG 2000u
#define UPANE 400u
static useg_t *const useg = (useg_t *)(void *)fb;
static upane_t *const upane = (upane_t *)(void *)(fb + USEG * sizeof(useg_t));
_Static_assert(USEG * sizeof(useg_t) + UPANE * sizeof(upane_t) <= sizeof fb, "what is written down of the city fits");
typedef struct { float low; } upen_t;                /* how low (how high up the screen) this column has got */
static inline int32_t uc_(float v) { return v < 16.0f ? 16 : v > 63400.0f ? 63400 : (int32_t)v; }
#define UDOT(rb_, g_) (uint16_t)(((rb_) >> 16 & 0xF800u) | ((rb_) >> 11 & 31u) | ((g_) * 2u + lo) >> 11 << 5)
static void upstroke(upen_t *p, float to, const ucol_t *cb, const ucol_t *ca, const upane_t *w)
{
    int32_t b = (int32_t)p->low, a = to <= 0.0f ? 0 : (int32_t)to, n;
    useg_t *o = useg + U.nseg;
    b = b > W - 1 ? W - 1 : b;
    n = b - a + 1;
    if (n <= 0 || to >= p->low)
        return;
    p->low = to;
    if (U.nseg >= USEG)
        return;
    U.nseg++;
    o->top = (uint8_t)a;
    o->n = (uint8_t)n;
    o->part = to <= 0.0f ? 32u : (uint8_t)(int32_t)(32.0f * ((float)(a + 1) - to));
    o->pane = 0u;
    o->rb = (uint32_t)ca->r << 16 | (uint32_t)ca->b;
    o->g = (uint16_t)ca->g;
    o->d = 0u;
    o->dg = 0;
    if (n > 1) {
        o->dg = (int16_t)((cb->g - ca->g) / n);
        o->d = (uint32_t)((cb->r - ca->r) / n) * 65536u + (uint32_t)((cb->b - ca->b) / n);
    }
    if (w && U.npane < UPANE) {
        upane[U.npane] = *w;
        upane[U.npane].hh += w->dh * (n - 1);        /* (at the top of it) */
        o->pane = (uint16_t)++U.npane;
    }
}
/* and drawn: so many rows of so many columns. From the top down: where one ends in the dot the next begins in, the nearer is laid over the further */
static void ucolumns(int32_t y0, int32_t y1)
{
    uint32_t gr = K.rng + (uint32_t)y0 * 2654435769u, lo;
    int32_t c;
    for (c = 0; c < UC; c++) {
        int32_t s = U.cur[c];
        const int32_t first = U.first[c];
        while (s >= first) {
            const useg_t *q = useg + s;
            int32_t a = q->top > y0 ? q->top : y0, e = q->top + q->n, b = e < y1 ? e : y1, n = b - a, k = a - q->top;
            uint16_t *o = U.t + (a - y0) * UC + c;
            uint32_t rb, g, d = q->d, v;
            if (q->top >= y1)
                break;
            if (n > 0) {
                rb = q->rb + (uint32_t)((int32_t)q->d * k);
                g = (uint32_t)(q->g + q->dg * k);
                if (!q->pane) {
                    if (!k && q->part < 32u) {
                        gr = gr * 1103515245u + 12345u;
                        lo = gr >> 21;
                        v = rb + lo * 65535u + 2047u;
                        *o = (uint16_t)mix565(*o, UDOT(v, g), q->part);
                        o += UC;
                        rb += d;
                        g += (uint32_t)q->dg;
                        n--;
                    }
                    for (; n > 0; n--, o += UC) {
                        gr = gr * 1103515245u + 12345u;
                        lo = gr >> 21;
                        v = rb + lo * 65535u + 2047u;
                        *o = UDOT(v, g);
                        rb += d;
                        g += (uint32_t)q->dg;
                    }
                } else {                             /* a window is dark, or somebody is home */
                    const upane_t *w = upane + q->pane - 1u;
                    int32_t hh = w->hh - w->dh * k, was = -1, lamp = 0, y = k;
                    for (; n > 0; n--, o += UC, y++) {
                        uint32_t r_ = rb, g_ = g;
                        int32_t f = hh & 65535, in_ = w->half - (f > w->mid ? f - w->mid : w->mid - f);         /* (from its sill to its head, soft over a dot) */
                        if (in_ > -16000 && hh > 0 && hh < w->top) {
                            in_ = ((in_ >> 4) * w->inv >> 8) + 16;
                            in_ = in_ < 0 ? 0 : in_ > 32 ? 32 : in_;
                            in_ = in_ * w->across >> 5;
                            if (in_) {
                                if (was != hh >> 16) {
                                    was = hh >> 16;
                                    lamp = (umix(w->id + (uint32_t)was * 977u) & 255u) < w->few;
                                }
                                if (lamp) {          /* light is added */
                                    uint32_t e_ = (r_ >> 16) + ((uint32_t)w->r * (uint32_t)in_ >> 5), b_ = (r_ & 65535u) + ((uint32_t)w->b * (uint32_t)in_ >> 5);
                                    g_ += (uint32_t)w->g * (uint32_t)in_ >> 5;
                                    e_ = e_ > 63400u ? 63400u : e_;
                                    b_ = b_ > 63400u ? 63400u : b_;
                                    g_ = g_ > 63400u ? 63400u : g_;
                                    r_ = e_ << 16 | b_;
                                } else {
                                    uint32_t m = (uint32_t)(in_ * w->dark) >> 5;         /* of 32 */
                                    r_ -= (r_ >> 5 & 0x07FF07FFu) * m;
                                    g_ -= (g_ >> 5) * m;
                                }
                            }
                        }
                        hh -= w->dh;
                        gr = gr * 1103515245u + 12345u;
                        lo = gr >> 21;
                        v = r_ + lo * 65535u + 2047u;
                        v = UDOT(v, g_);
                        *o = (uint16_t)(!y && q->part < 32u ? mix565(*o, v, q->part) : v);
                        rb += d;
                        g += (uint32_t)q->dg;
                    }
                }
            }
            if (e > y1)
                break;                               /* (the rest of it is the next band's) */
            s--;
        }
        U.cur[c] = (int16_t)s;
    }
}
typedef struct { float hor, cam, rx, ry, lamp, amp[3], off[3], near_[3], r2[3]; const float *pale; } uray_t;       /* near_, off: how far along it passes nearest to a ring's middle, and how near, squared */
static inline const float *usea(const uray_t *q, float y)            /* the water's own light, by how high we look */
{
    return U.sea[clamp_((int32_t)((y - q->hor) * 0.25f) + 40, 0, 95)];
}
/* the colour of something at (x, y), so far off, in row `at`: how much of our lamp it throws back, how much of what comes down */
#define UGLOOM 3.4f                                   /* below this it gets dark, and at the bottom there is hardly anything */
static float ugloom(float h)
{
    float a = fm_clampf(h * (1.0f / UGLOOM), 0.0f, 1.0f);
    return 0.07f + 0.93f * a * a * (1.6f - 0.6f * a);
}
static void ushade(ucol_t *c, const uray_t *q, float t, float at, float x, float y, float h, float lamp, float sky)
{
    const float *w = usea(q, at), *s = U.tone[1], *l = U.tone[2];
    float far_ = q->pale[clamp_((int32_t)(t * 8.0f), 0, 199)], n = far_ * far_ * lamp * q->lamp * 1.25f / (1.7f + 0.26f * t * t), m = 1.0f - far_ * (1.0f - sky), glow_ = 0.0f, g = ugloom(h), away = fm_clampf((t - 3.5f) * (1.0f / 6.5f), 0.0f, 1.0f);
    uint32_t i;
    m *= g + (1.0f - g) * smooth_(away);             /* (but far off there is only the water between: so what is far goes into it, and has no edge) */
    for (i = 0; i < 3u; i++)
        if (U.wave[i].a > 0.0f) {
            float dx = x - U.wave[i].nx, dy = y - U.wave[i].ny, e, d2 = dx * dx + dy * dy, r0 = U.wave[i].r;
            if (d2 > (r0 + 0.9f) * (r0 + 0.9f) || (r0 > 2.4f && d2 < (r0 - 2.4f) * (r0 - 2.4f)))
                continue;                            /* (it isn't there yet, or is long gone) */
            e = r0 - fm_sqrtf(d2 + 0.01f);
            e = e > 0.0f ? 1.0f - e * 0.42f : 1.0f + e * 1.1f;       /* (it comes up over a pace, and goes down over two and a half) */
            if (e > 0.0f)
                glow_ += U.wave[i].a * e * e;
        }
    glow_ *= far_ * (0.35f + 0.65f * sky);
    c->r = uc_(w[0] * m + s[0] * n + l[0] * glow_);
    c->g = uc_(w[1] * m + s[1] * n + l[1] * glow_);
    c->b = uc_(w[2] * m + s[2] * n + l[2] * glow_);
}
static float slope_at(const uint8_t *h, float u, float w)          /* how high it is at one place in the square */
{
    float a = (float)h[0] + ((float)h[1] - (float)h[0]) * u, b = (float)h[2] + ((float)h[3] - (float)h[2]) * u;
    return (a + (b - a) * w) * UZ;
}
static void uroof(upen_t *pen, const uray_t *q, float hs, float t)   /* flat, and as far as this */
{
    float y1 = q->hor + (U.z - hs) * U.foc / t, up_ = U.foc * (U.z - hs), pale = hs > 0.5f ? 1.0f : 0.75f;
    ucol_t lo_, hi_;
    int32_t n;
    if (up_ <= 0.0f)
        return;
    for (n = 0; n < 12 && y1 < pen->low - 0.02f && pen->low > 0.0f; n++) {                           /* (in pieces: it runs away from us) */
        float ya = fm_maxf(y1, pen->low - 30.0f), tb = fm_maxf(up_ / fm_maxf(pen->low - q->hor, 0.5f), 0.05f), ta = up_ / fm_maxf(ya - q->hor, 0.5f);
        ushade(&lo_, q, tb, pen->low, U.x + q->rx * tb, U.y + q->ry * tb, hs, pale, 0.16f);
        ushade(&hi_, q, ta, ya, U.x + q->rx * ta, U.y + q->ry * ta, hs, pale, 0.16f);
        upstroke(pen, ya, &lo_, &hi_, 0);
    }
}
static void uwall(upen_t *pen, const uray_t *q, float t, float from, float to, uint32_t at, int32_t along, int32_t cell)
{
    static const float ACROSS[4] = {2.0f, 3.0f, 2.0f, 1.0f}, UPW[4] = {1.7f, 2.4f, 2.0f, 1.0f}, WIDE[4] = {0.17f, 0.20f, 0.24f, 0.20f};
    static const int32_t HALF[4] = {21000, 14500, 13000, 25000};
    float foc = U.foc, z = U.z, kn = q->hor + (z - UGLOOM * 0.55f) * foc / t, y1 = q->hor + (z - to) * foc / t, wx = U.x + q->rx * t, wy = U.y + q->ry * t, face = along ? 0.60f : 0.90f, ytop = fm_maxf(y1, -1.0f), foot = fm_minf(pen->low, q->hor + (z - from) * foc / t);
    uint32_t kind = U.kind[at], n, few, has = 0, st = kind >> 4 & 3u;
    const uint8_t *hs = U.h[at];
    ucol_t lo_, hi_;
    upane_t w;
    w.dh = w.hh = 0;
    if (y1 >= pen->low)
        return;
    (void)foot;
    face *= 0.70f + 0.045f * (float)(kind & 7u);
    ushade(&lo_, q, t, pen->low, wx, wy, z - (pen->low - q->hor) * t / foc, face * 0.75f, 0.0f);
    ushade(&hi_, q, t, ytop, wx, wy, fm_minf(to, z - (ytop - q->hor) * t / foc), face, 0.10f);
    if (kind && kind < 128u && t < 9.0f) {
        float u = (along ? wx : wy) * ACROSS[st], wide = 2.0f * ACROSS[st] * t / foc / fm_maxf(fm_fabsf(along ? q->ry : q->rx), 0.12f), clear = fm_clampf((9.0f - t) * 0.3f, 0.0f, 1.0f), lit = 0.0f, cut, by, off;
        int32_t which = (int32_t)fm_floorf(u);
        off = fm_fabsf(u - (float)which - 0.5f);
        cut = fm_clampf((WIDE[st] - off) / wide + 0.5f, 0.0f, 1.0f);
        by = 2.0f * WIDE[st];
        if (wide > by)                               /* (too narrow to be told apart: then all of it is a little darker) */
            cut += (by - cut) * fm_minf(1.0f, (wide - by) * 2.5f);
        if (cut > 0.02f) {
            uint8_t lowest = hs[0] < hs[1] ? hs[0] : hs[1], l2 = hs[2] < hs[3] ? hs[2] : hs[3];
            w.id = umix((uint32_t)(which & 255) * 131u + (uint32_t)along * 7919u + (uint32_t)(cell & (UN - 1)) * 4099u);
            for (n = 0; n < 3u; n++)                 /* the ring has gone by: they come on, not all together, and go */
                if (U.wave[n].a > 0.0f) {
                    float dx = wx - U.wave[n].nx, dy = wy - U.wave[n].ny, e;
                    e = U.wave[n].r - 0.7f - 1.6f * (float)(w.id >> 24) * (1.0f / 255.0f) - fm_sqrtf(dx * dx + dy * dy + 0.01f);
                    if (e > 0.0f) {
                        e = fm_minf(1.0f, e * 0.8f) * fm_maxf(0.0f, 1.0f - e * (0.08f + 0.04f * (float)(w.id >> 16 & 3u)));
                        lit = fm_maxf(lit, e * fm_minf(1.0f, 1.3f * U.wave[n].a));
                    }
                }
            few = 105u;
            if ((w.id >> 8 & 31u) == 0u && lit < 0.4f && t > 2.0f) {                                   /* and here and there one is on all the time: until we come near */
                lit = fm_maxf(lit, 0.4f * fm_clampf((t - 2.0f) * 0.7f, 0.0f, 1.0f));
                few = 40u;
            }
            if (lit < 0.01f)
                few = 0u;
            lit *= q->pale[clamp_((int32_t)(t * 6.0f), 0, 199)] * clear;                               /* (a light carries further than what it falls on) */
            w.r = (uint16_t)(int32_t)fm_minf(U.tone[3][0] * lit, 63400.0f);
            w.g = (uint16_t)(int32_t)fm_minf(U.tone[3][1] * lit, 63400.0f);
            w.b = (uint16_t)(int32_t)fm_minf(U.tone[3][2] * lit, 63400.0f);
            w.few = (uint8_t)few;
            has = 1u;
            w.across = (uint8_t)(int32_t)(32.0f * cut);
            w.dark = (uint8_t)(int32_t)(21.0f * clear);
            w.top = (int32_t)((float)(lowest < l2 ? lowest : l2) * UZ * 65536.0f * UPW[st]);           /* (none in a gable) */
            w.dh = (int32_t)(65536.0f * UPW[st] * t / foc);
            w.hh = (int32_t)(65536.0f * UPW[st] * (z - ((float)clamp_((int32_t)pen->low, 0, W - 1) + 0.5f - q->hor) * t / foc));
            w.inv = (int32_t)(131072.0f / (float)(w.dh > 512 ? w.dh : 512)) + 1;
            w.half = HALF[st];
            w.mid = 34000;
            if (st != 2u && wide < 0.3f) {           /* round at the top */
                int32_t less = (int32_t)(16000.0f * off * off / (WIDE[st] * WIDE[st]));
                less = less > 9000 ? 9000 : less;
                w.half -= less;
                w.mid -= less;
            }
        }
    }
    if (kn > y1 + 6.0f && kn < pen->low - 6.0f) {    /* (it darkens faster towards the bottom: so it has a joint) */
        ucol_t mid_;
        int32_t up_ = (clamp_((int32_t)pen->low, 0, W - 1) - (int32_t)fm_maxf(kn, 0.0f)) * w.dh * (int32_t)has;
        ushade(&mid_, q, t, kn, wx, wy, UGLOOM * 0.55f, face * 0.9f, 0.04f);
        upstroke(pen, kn, &lo_, &mid_, has ? &w : 0);
        w.hh += up_;
        lo_ = mid_;
    }
    upstroke(pen, y1, &lo_, &hi_, has ? &w : 0);
}
static void ucolumn(int32_t c, uray_t *q)
{
    float foc = U.foc, z = U.z, px = U.x, py = U.y, rx = q->rx, ry = q->ry, hor = q->hor, t = 0.02f, t1, was, flat_ = -1.0f, ix = 1.0f / (fm_fabsf(rx) + 1e-5f), iy = 1.0f / (fm_fabsf(ry) + 1e-5f), nx, ny;
    int32_t cx = (int32_t)fm_floorf(px), cy = (int32_t)fm_floorf(py), sx = rx > 0.0f ? 1 : -1, sy = ry > 0.0f ? 1 : -1, along = 0, b = 0, n;
    uint32_t code = 0xFFFFFFFFu;
    upen_t pen;
    ucol_t lo_, hi_;
    pen.low = (float)W;
    U.first[c] = (int16_t)U.nseg;
    nx = (rx > 0.0f ? (float)(cx + 1) - px : px - (float)cx) * ix;
    ny = (ry > 0.0f ? (float)(cy + 1) - py : py - (float)cy) * iy;
    was = z - 9.0f;
    while (pen.low > 0.0f && t < UFAR) {             /* a square at a time: from t to t1 we are over it */
        uint32_t at = uat(cx, cy), now;
        const uint8_t *h = U.h[at];
        int32_t next = nx < ny;
        t1 = next ? nx : ny;
        while (b < UBRK && t > UAT[b])
            U.brk[b++][c] = (uint8_t)clamp_((int32_t)pen.low, 0, 255);
        now = (uint32_t)h[0] | (uint32_t)h[1] << 8 | (uint32_t)h[2] << 16 | (uint32_t)h[3] << 24;
        if (now != code || flat_ < 0.0f) {
            float u0 = px + rx * t - (float)cx, w0 = py + ry * t - (float)cy, u1 = px + rx * t1 - (float)cx, w1 = py + ry * t1 - (float)cy, h0;
            if (flat_ >= 0.0f)
                uroof(&pen, q, flat_, t);
            code = now;
            h0 = slope_at(h, fm_clampf(u0, 0.0f, 1.0f), fm_clampf(w0, 0.0f, 1.0f));
            if (h0 > was + 0.01f && t > 0.03f)
                uwall(&pen, q, t, was, h0, at, along, along ? cy : cx);
            if (now == (now >> 8 | now << 24)) {
                flat_ = (float)h[0] * UZ;
                was = flat_;
            } else {                                 /* it slopes: half of it, and the other half (far off, all of it) */
                float ta = t, ha = h0;
                flat_ = -1.0f;
                const int32_t parts = t < 3.0f ? 2 : 1;
                for (n = 1; n <= parts && pen.low > 0.0f; n++) {
                    float f = parts == 2 ? 0.5f * (float)n : 1.0f, tb = t + (t1 - t) * f, hb = slope_at(h, fm_clampf(u0 + (u1 - u0) * f, 0.0f, 1.0f), fm_clampf(w0 + (w1 - w0) * f, 0.0f, 1.0f)), y1 = hor + (z - hb) * foc / tb;
                    if (y1 < pen.low - 0.02f) {
                        float up_ = (hb - ha) / fm_maxf(tb - ta, 0.05f);
                        up_ = U.kind[at] ? fm_clampf(0.62f + 0.55f * up_, 0.35f, 1.15f) : fm_clampf(0.75f + 0.35f * up_, 0.60f, 0.90f);
                        ushade(&lo_, q, ta, pen.low, px + rx * ta, py + ry * ta, ha, up_, 0.16f);
                        ushade(&hi_, q, tb, y1, px + rx * tb, py + ry * tb, hb, up_, 0.16f);
                        upstroke(&pen, y1, &lo_, &hi_, 0);
                    }
                    ta = tb;
                    ha = hb;
                }
                was = ha;
            }
        }
        t = t1;
        if (next) { nx += ix; cx += sx; along = 0; }
        else { ny += iy; cy += sy; along = 1; }
    }
    if (flat_ >= 0.0f && pen.low > 0.0f)
        uroof(&pen, q, flat_, UFAR);
    while (b < UBRK)
        U.brk[b++][c] = (uint8_t)clamp_((int32_t)pen.low, 0, 255);
    while (pen.low > 0.0f) {                         /* and beyond it all, water; and the ring in it, a ball of light with nothing inside: brightest at its edge */
        float ya = fm_maxf(pen.low - (q->amp[0] + q->amp[1] + q->amp[2] > 0.01f ? 20.0f : 40.0f), -0.5f), y = pen.low;
        const float *l = U.tone[2];
        ucol_t *o = &lo_;
        for (n = 0; n < 2; n++, o = &hi_, y = ya) {
            const float *w = usea(q, y);
            float e = 0.0f;
            int32_t i;
            for (i = 0; i < 3; i++)
                if (q->amp[i] > 0.0f) {
                    float up_ = z + (hor - y) * U.ifoc * q->near_[i] - 3.0f, off = (q->off[i] + up_ * up_) * q->r2[i];
                    off = off < 1.0f ? 0.20f / (1.36f - off) : 0.55f * fm_maxf(0.0f, 1.0f - 1.3f * (off - 1.0f)) * fm_maxf(0.0f, 1.0f - 1.3f * (off - 1.0f));
                    e += q->amp[i] * off;
                }
            o->r = uc_(w[0] + l[0] * e);
            o->g = uc_(w[1] + l[1] * e);
            o->b = uc_(w[2] + l[2] * e);
        }
        upstroke(&pen, ya, &lo_, &hi_, 0);
    }
    U.cur[c] = (int16_t)(U.nseg - 1u);
}
/* something very large. It is only ever where the light isn't; and a few cold lights down its side, that go along it. Here, where it is: how far up and down
 * each column it goes */
static void ubig(float dt)
{
    float c = cosine(U.a), s = sine(U.a), dx, dy, t, x, foc = U.foc, len, y0, fade;
    int32_t i, k;
    U.bx0 = U.bx1 = 0;
    U.nlamp = 0u;
    if (!U.big) {
        U.big_t -= dt;
        if (U.big_t > 0.0f)
            return;
        U.big = 1;
        U.big_side = unit() < 0.5f ? -1.0f : 1.0f;
        U.big_d = span_(6.0f, 9.0f);
        U.big_x = U.x + U.big_d * c - U.big_side * (U.big_d + 6.0f) * s;
        U.big_y = U.y + U.big_d * s + U.big_side * (U.big_d + 6.0f) * c;
        U.big_a = U.a - U.big_side * 0.25f + 0.03f * both();
        U.big_z = U.z + span_(0.6f, 2.0f);
        U.big_t = 0.0f;
    }
    U.big_t += dt;
    U.big_x += cosine(U.big_a) * 0.70f * dt;
    U.big_y += sine(U.big_a) * 0.70f * dt;
    dx = U.big_x - U.x;
    dy = U.big_y - U.y;
    t = dx * c + dy * s;
    x = dy * c - dx * s;
    if (U.big_t > 48.0f || t < 2.5f) {
        U.big = 0;
        U.big_t = span_(35.0f, 80.0f);
        return;
    }
    fade = fm_minf(1.0f, U.big_t * 0.3f) * fm_minf(1.0f, (48.0f - U.big_t) * 0.3f) * fm_minf(1.0f, (t - 2.5f) * 0.7f);
    for (i = 0; i < 65; i++)
        U.shade[i] = (uint8_t)(int32_t)(40.0f * fade * fm_expf(-0.105f * t) * smooth_(1.0f - (float)i * (1.0f / 64.0f)));
    len = 5.6f * foc / t;
    y0 = U.hor + (U.z - U.big_z) * foc / t;
    x = 120.0f + x * foc / t;
    U.bx0 = clamp_((int32_t)((x - len) * 0.5f), 0, UC);
    U.bx1 = clamp_((int32_t)((x + len) * 0.5f), 0, UC);
    for (k = 0; k < UBRK - 1 && UAT[k] < t; k++) {}
    for (i = U.bx0; i < U.bx1; i++) {
        float u = ((float)(2 * i) - x) / len * (U.big_side < 0.0f ? 1.0f : -1.0f), th, mid, low = (float)U.brk[k][i];             /* u: 1 its head */
        int32_t lamp_;
        th = fm_maxf(0.0f, 1.0f - u * u);            /* (blunt in front, and going away to nothing behind) */
        th = 0.40f * len * th * fm_sqrtf(th) * (0.55f + 0.45f * u) + 0.03f * len * th;
        mid = y0 + 0.10f * len * (1.0f - u) * sine(0.30f * u - K.t * 0.085f) + (float)(2 * i - 120) * U.roll;
        U.body[i].a = (uint8_t)clamp_((int32_t)(mid - th), 0, W);
        U.body[i].b = (uint8_t)clamp_((int32_t)fm_minf(mid + th, low), 0, W);
        U.body[i].mid = (int16_t)(int32_t)fm_clampf(mid, -2000.0f, 2000.0f);
        U.body[i].inv = (uint16_t)(int32_t)(16384.0f / fm_maxf(th, 1.0f));
        lamp_ = (int32_t)(u * 7.0f + 20.0f);
        if (U.nlamp < 8u && fm_fabsf(u) < 0.8f && fm_fabsf(u * 7.0f + 20.5f - (float)(lamp_ + 1)) < 0.12f + 1.0f / len * 4.0f) {
            int32_t y = (int32_t)(mid + 0.25f * th);
            if (y >= 1 && y < (int32_t)low - 1) {
                float g = fade * fm_maxf(0.0f, sine(0.09f * (float)lamp_ - K.t * 0.16f)) * 0.34f;
                U.lamp[U.nlamp].x = (uint8_t)i;
                U.lamp[U.nlamp].y = (uint8_t)y;
                U.lamp[U.nlamp++].v = (uint16_t)((uint32_t)(int32_t)(U.tone[2][0] * g) >> 11 << 11 | (uint32_t)(int32_t)(U.tone[2][1] * g) >> 10 << 5 | (uint32_t)(int32_t)(U.tone[2][2] * g) >> 11);
            }
        }
    }
}
/* weed, on the roofs and in the gutters: it leans with whatever the water is doing. Each strand is nine places down the screen */
static void uweed(void)
{
    float c = cosine(U.a), s = sine(U.a), foc = U.foc;
    int32_t i, j, n = 0, bx = (int32_t)fm_floorf(U.x), by = (int32_t)fm_floorf(U.y);
    U.nweed = 0u;
    for (j = -5; j <= 5; j++)
        for (i = -5; i <= 5; i++) {
            uint32_t at = uat(bx + i, by + j), id = umix(at + (K.own & 0xFFFFu) * 4096u), m;
            float wx, wy, t, x, h, pale;
            if ((id & 15u) > 1u || (h = most4(U.h[at])) > U.z + 0.6f || h - (float)U.h[at][0] * UZ > 0.3f)
                continue;
            wx = (float)(bx + i) + 0.2f + 0.6f * (float)(id >> 8 & 255u) * (1.0f / 255.0f) - U.x;
            wy = (float)(by + j) + 0.2f + 0.6f * (float)(id >> 16 & 255u) * (1.0f / 255.0f) - U.y;
            t = wx * c + wy * s;
            x = wy * c - wx * s;
            if (t < 0.9f || t > 5.0f || fm_fabsf(x) > t || n >= 8)
                continue;
            n++;
            pale = fm_minf(1.0f, (t - 0.9f) * 1.5f) * fm_minf(1.0f, (5.0f - t) * 0.6f);
            for (m = 0; m < 3u; m++) {
                float tall = (0.55f + 0.30f * (float)(id >> (24u + m) & 3u)) * foc / t, foot = U.hor + (U.z - h) * foc / t, sx = 120.0f + (x + 0.10f * ((float)m - 1.0f)) * foc / t, ph = K.t * 0.055f + 0.13f * (wx + U.x) + 0.17f * (float)m;
                int32_t k;
                if (foot < 1.0f || foot - tall > 239.0f)
                    continue;
                U.strand[U.nweed].y0 = (int16_t)(int32_t)(foot - tall);
                U.strand[U.nweed].y1 = (int16_t)(int32_t)foot;
                for (k = 0; k < 9; k++) {            /* (from its tip) */
                    float u = 1.0f - (float)k * 0.125f;
                    U.strand[U.nweed].x[k] = (int16_t)(int32_t)fm_clampf((sx + 0.16f * tall * u * (sine(ph + 0.45f * u) + 0.5f * u)) * 32.0f, -9000.0f, 32000.0f);
                }
                U.strand[U.nweed].step = (uint16_t)(int32_t)(2048.0f / fm_maxf(tall, 1.0f));
                for (k = 0; k < UBRK - 1 && UAT[k + 1] < t; k++) {}
                U.strand[U.nweed].k = (uint8_t)k;
                U.strand[U.nweed].wide = t < 2.2f ? 2u : 1u;
                U.strand[U.nweed++].pale = (uint8_t)(int32_t)(24.0f * pale);
            }
        }
}
/* the two of them, in so many rows */
static void uthings(int32_t y0, int32_t y1)
{
    int32_t i, y;
    uint32_t n;
    for (i = U.bx0; i < U.bx1; i++) {
        int32_t a = U.body[i].a > y0 ? U.body[i].a : y0, b = U.body[i].b < y1 ? U.body[i].b : y1;
        uint16_t *p = U.t + (a - y0) * UC + i;
        for (y = a; y < b; y++, p += UC) {
            int32_t e = y - U.body[i].mid;
            e = (e < 0 ? -e : e) * U.body[i].inv >> 8;
            if (e < 64)
                *p = (uint16_t)mix565(*p, 0u, U.shade[e]);
        }
    }
    for (n = 0; n < U.nlamp; n++)
        for (i = 0; i < 2; i++) {
            y = U.lamp[n].y + i - y0;
            if (y >= 0 && y < y1 - y0)
                U.t[y * UC + U.lamp[n].x] = (uint16_t)mix565(U.t[y * UC + U.lamp[n].x], U.lamp[n].v, i ? 9u : 20u);
        }
    for (n = 0; n < U.nweed; n++) {
        int32_t a = U.strand[n].y0 > y0 ? U.strand[n].y0 : y0, b = U.strand[n].y1 < y1 ? U.strand[n].y1 : y1;
        uint32_t at = (uint32_t)(a - U.strand[n].y0) * U.strand[n].step;               /* 256 to a joint */
        for (y = a; y < b; y++, at += U.strand[n].step) {
            uint32_t k = at >> 8 > 7u ? 7u : at >> 8, f = at & 255u, e;
            int32_t q = (U.strand[n].x[k] * (int32_t)(256u - f) + U.strand[n].x[k + 1u] * (int32_t)f) >> 14;
            for (e = 0; e < U.strand[n].wide; e++, q++)
                if (q >= 0 && q < UC && y < (int32_t)U.brk[U.strand[n].k][q])
                    U.t[(y - y0) * UC + q] = (uint16_t)mix565(U.t[(y - y0) * UC + q], U.weed, (uint32_t)U.strand[n].pale * (12u + k) >> 5);
        }
    }
}
static OWN_FN void sunken(const view_t *v, float dt)
{
    static const float DIM[4] = {0.66f, 0.85f, 0.75f, 1.15f};
    float pale[200], c, s, pace = fm_clampf(0.4f + 0.6f * v->pace, 0.55f, 1.7f), side = 9.0f, light = K.lit;
    uint32_t i, n, hit = 0;
    int32_t x;
    mark_t m;
    sunken_go(dt, pace);
    c = cosine(U.a);
    s = sine(U.a);
    /* what is struck. FATHOM says so itself, and it is heard from the tower it comes from; with the other sounds a note does it, now and then */
    U.gap -= dt;
    if (!U.tower_ok)
        tower_new(9.0f);
    while (snail_mark(&m))
        if (v->sound != SOUND_FATHOM && U.gap < 0.0f && !hit) {
            hit = 1u;
            side = (float)m.x * (0.8f / 126.0f);
        }
    if (K.burst == 0xFFFFFFFFu)
        K.burst = v->clang;
    if (v->sound == SOUND_FATHOM ? v->clang != K.burst : hit || U.gap < -14.0f) {
        if (hit)
            tower_new(side);
        blow(v->sound == SOUND_FATHOM ? 1.0f : 0.8f);
        U.gap = 9.0f;
        tower_new(9.0f);
    }
    K.burst = v->clang;
    for (i = 0; i < 3u; i++)
        if (U.wave[i].a > 0.0f) {
            U.wave[i].r += dt * 2.1f * (0.6f + 0.4f * pace);
            U.wave[i].nx = U.wave[i].x - (float)UN * fm_floorf((U.wave[i].x - U.x) * (1.0f / (float)UN) + 0.5f);          /* (the nearest of all the places it is: the town goes round) */
            U.wave[i].ny = U.wave[i].y - (float)UN * fm_floorf((U.wave[i].y - U.y) * (1.0f / (float)UN) + 0.5f);
            if (U.wave[i].r > 24.0f)
                U.wave[i].a = 0.0f;
            else if (U.wave[i].r > 14.0f)
                U.wave[i].a -= fm_minf(U.wave[i].a, dt * 0.12f);
        }
    if (v->sound == SOUND_FATHOM) {
        float dx = U.tx - U.x, dy = U.ty - U.y, r = fm_sqrtf(dx * dx + dy * dy + 0.01f);
        snail_place(0, (dy * c - dx * s) / r, (dx * c + dy * s) / r, r);
        dx = U.big_x - U.x;
        dy = U.big_y - U.y;
        r = fm_sqrtf(dx * dx + dy * dy + 0.01f);
        snail_place(1, (dy * c - dx * s) / r, (dx * c + dy * s) / r, U.big ? r : -1.0f);
    } else {
        snail_place(0, 0.0f, 0.0f, -1.0f);
        snail_place(1, 0.0f, 0.0f, -1.0f);
    }
    /* the light there is */
    for (i = 0; i < 4u; i++)
        for (n = 0; n < 3u; n++)
            U.tone[i][n] = (float)SEA[U.hues][i][n] * 256.0f * DIM[i] * light;
    for (i = 0; i < 96u; i++) {                      /* by how high we look, four rows at a time: from under us, where there is none, to over us, where there is some left */
        float e = (40.0f - (float)i) * 4.0f / 132.0f, l = 0.04f + 0.96f * smooth_(fm_clampf(0.33f + e * 0.66f, 0.0f, 1.0f));
        l *= 0.92f + 0.08f * K.tide;
        for (n = 0; n < 3u; n++)
            U.sea[i][n] = U.tone[0][n] * l + 260.0f * light;
    }
    for (i = 0; i < 200u; i++)
        pale[i] = upale((int32_t)i);
    {
        float d = 0.10f * light;
        const uint8_t *w = SEA[U.hues][0];
        U.weed = (uint32_t)(int32_t)((float)w[0] * d * 0.35f) >> 3 << 11 | (uint32_t)(int32_t)((float)w[1] * d) >> 2 << 5 | (uint32_t)(int32_t)((float)w[2] * d * 0.5f) >> 3;
    }
    U.foc = 132.0f;
    U.ifoc = 1.0f / 132.0f;
    U.nseg = U.npane = 0u;
    U.hor = fm_clampf(114.0f - 9.5f * (U.z - 1.2f), 58.0f, 116.0f) + 2.2f * sine(K.t * 0.061f) - 20.0f * U.vz;
    rnd();
    for (x = 0; x < UC; x++) {
        uray_t q;
        q.cam = ((float)(2 * x) + 1.0f - 120.0f) / U.foc;
        q.rx = c - s * q.cam;
        q.ry = s + c * q.cam;
        q.hor = U.hor + (float)(2 * x - 120) * U.roll;
        q.pale = pale;
        q.lamp = 1.0f - 0.55f * q.cam * q.cam;
        for (i = 0; i < 3u; i++) {
            float dx = U.wave[i].nx - U.x, dy = U.wave[i].ny - U.y, l2 = 1.0f / (1.0f + q.cam * q.cam), a;
            q.amp[i] = 0.0f;
            if (U.wave[i].a <= 0.0f)
                continue;
            a = (dx * q.rx + dy * q.ry) * l2;
            q.off[i] = fm_maxf(0.0f, dx * dx + dy * dy - a * a / l2);
            q.near_[i] = fm_maxf(a, 0.0f);
            q.r2[i] = 1.0f / (U.wave[i].r * U.wave[i].r);
            q.amp[i] = 0.44f * U.wave[i].a * pale[clamp_((int32_t)(q.near_[i] * 6.0f), 0, 199)] * fm_minf(1.0f, U.wave[i].r * 0.4f) * fm_clampf(1.4f - 0.06f * U.wave[i].r, 0.0f, 1.0f);
        }
        ucolumn(x, &q);
    }
    ubig(dt);
    uweed();
    /* and what is always coming down, in all of it */
    for (n = 0, i = 0; i < USNOW; i++) {
        float x_, y_, z_, t, k;
        U.snow[i][2] = (uint16_t)(U.snow[i][2] - (uint32_t)(int32_t)(dt * (700.0f + 9.0f * (float)i)));
        U.snow[i][0] = (uint16_t)(U.snow[i][0] + (uint32_t)(int32_t)(dt * 900.0f * sine(K.t * 0.03f + 0.011f * (float)i)));
        x_ = (float)U.snow[i][0] * (6.0f / 65536.0f) - U.x;           /* six paces of it, round and round */
        y_ = (float)U.snow[i][1] * (6.0f / 65536.0f) - U.y;
        z_ = (float)U.snow[i][2] * (6.0f / 65536.0f) - U.z;
        x_ -= 6.0f * fm_floorf(x_ * (1.0f / 6.0f) + 0.5f);
        y_ -= 6.0f * fm_floorf(y_ * (1.0f / 6.0f) + 0.5f);
        z_ -= 6.0f * fm_floorf(z_ * (1.0f / 6.0f) + 0.5f);
        t = x_ * c + y_ * s;
        k = y_ * c - x_ * s;
        U.fleck[i][2] = 0u;
        if (t < 0.35f || t > 3.0f)
            continue;
        k = 120.0f + k * U.foc / t;
        x_ = U.hor - z_ * U.foc / t + (k - 120.0f) * U.roll;
        if (k < 1.0f || k > 237.0f || x_ < 1.0f || x_ > 237.0f)
            continue;
        U.fleck[i][0] = (uint8_t)(int32_t)k;
        U.fleck[i][1] = (uint8_t)(int32_t)x_;
        U.fleck[i][2] = (uint8_t)(int32_t)(26.0f * light * fm_minf(1.0f, (t - 0.35f) * 2.0f) * fm_clampf(1.5f - 0.5f * t, 0.0f, 1.0f));
        U.fleck[i][3] = t < 0.9f ? 1u : 0u;
    }
}
static void uflake(uint16_t *px, int32_t x, int32_t y, int32_t rows, uint32_t a)
{
    if (y >= 0 && y < rows)
        px[y * W + x] = (uint16_t)swap(mix565(swap(px[y * W + x]), 0xC69Au, a));
}
static OWN_FN void sunken_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const uint16_t *p = U.t;
    int32_t x, y;
    uint32_t i;
    ucolumns(y0, y0 + rows);
    uthings(y0, y0 + rows);
    for (y = 0; y < rows; y++, p += UC)
        for (x = 0; x < UC; x += 4) {
            uint16_t *o = px + y * W + 2 * x;
            uint32_t a = p[x], b = p[x + 1], c = p[x + 2], d = p[x + 3], e = x + 4 < UC ? p[x + 4] : d;
#define UB(k_, a_, b_) o[k_] = (uint16_t)swap(a_); o[k_ + 1] = (uint16_t)swap((a_ & b_) + (((a_ ^ b_) & 0xF7DEu) >> 1));
            UB(0, a, b) UB(2, b, c) UB(4, c, d) UB(6, d, e)
#undef UB
        }
    for (i = 0; i < USNOW; i++)
        if (U.fleck[i][2] && U.fleck[i][1] + 2 > y0 && U.fleck[i][1] < y0 + rows) {
            int32_t fx = U.fleck[i][0], fy = U.fleck[i][1] - y0;
            uint32_t a = U.fleck[i][2];
            uflake(px, fx, fy, rows, a);
            uflake(px, fx + 1, fy, rows, a * 3u >> 2);
            if (U.fleck[i][3]) {
                uflake(px, fx, fy + 1, rows, a * 3u >> 2);
                uflake(px, fx + 1, fy + 1, rows, a >> 1);
            }
        }
}
#undef U
