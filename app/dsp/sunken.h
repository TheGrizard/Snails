/* SPDX-License-Identifier: MPL-2.0 */
/* SUNKEN (part of look.c): a city at the bottom of the sea. (The owner's: "an underwater visual for like a sunken city".)
 * We drift through it, over the roofs and down into the streets, as slowly as a diver sinks; there is as much light as we brought, and what the
 * water has. When something is struck, a long way off, the blow goes out through the water in a ring, as fast as a person walks: what lives
 * in the water glows where it passes, and behind it, for a few seconds, the windows are lit, as if somebody were home. Then they aren't.
 * Something very large goes by, now and then, between the towers.
 *
 * How: the town is a plan, 64 x 64, with no edge to it: how high each square is at its four corners, so that a roof can slope. For each other column of the screen one line is walked across the plan, from the
 * eye outwards, and only what stands higher than all before it is drawn: so no dot is drawn twice. The colour is worked out where a wall or a
 * roof begins and ends, and only added on between. Half as wide as the screen, in full colour, it fills fb exactly */
#define UN 64                                       /* the plan: so many paces square */
#define UC 120                                      /* columns */
#define UFAR 22.0f
#define UBRK 8
#define UZ (1.0f / 16.0f)                           /* a height's step, in paces */
static const float UAT[UBRK] = {1.0f, 2.0f, 3.5f, 5.0f, 7.0f, 9.5f, 13.0f, 18.0f};
static uint16_t *const upx = (uint16_t *)(void *)fb;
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

static void sunken_born(void)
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
                U.h[uat(i, j)][k] = (uint8_t)((umix((uint32_t)(((i + (k & 1)) & (UN - 1)) * 71 + ((j + (k >> 1)) & (UN - 1)) * 1237) + K.seed) & 3u) == 0u ? 3u : 0u);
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
    U.z = 5.4f;
    U.va = U.vz = U.roll = 0.0f;
    U.look_t = 0.0f;
    U.deep = 2.4f;
    U.deep_t = 26.0f;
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
static float upale(int32_t t8) { return fm_expf(-0.15f * 0.125f * (float)t8); }

/* a stretch of one column, from row b up to row a (both between dots), from one colour to another */
typedef struct { int32_t r, g, b; } ucol_t;
typedef struct { uint16_t *col; float low; uint32_t held, part, gr; } upen_t;       /* what is under the pen: how low it has got; the last dot, and how much of it was that */
static inline int32_t uc_(float v) { return v < 16.0f ? 16 : v > 63400.0f ? 63400 : (int32_t)v; }
#define UDOT(rb_, g_) (uint16_t)(((rb_) >> 16 & 0xF800u) | ((rb_) >> 11 & 31u) | ((g_) * 2u + lo) >> 11 << 5)
typedef struct { int32_t on, hh, dh, top, half, mid, across, inv, dark; uint32_t id, few; ucol_t lit; } upane_t;      /* its windows, if it has any */
static void upstroke(upen_t *p, float to, const ucol_t *cb, const ucol_t *ca, const upane_t *w)
{
    int32_t b = (int32_t)p->low, a = (int32_t)(to + 1000.0f) - 1000, y, n, dr, dg, db;
    uint32_t rb, g, d, gr = p->gr, lo, first = 1u;
    uint16_t *o;
    a = a < 0 ? 0 : a;
    if (b > W - 1)
        b = W - 1;
    n = b - a + 1;
    if (n <= 0 || to >= p->low)
        return;
    dr = (ca->r - cb->r) / n;
    dg = (ca->g - cb->g) / n;
    db = (ca->b - cb->b) / n;
    rb = (uint32_t)cb->r << 16 | (uint32_t)cb->b;
    g = (uint32_t)cb->g;
    d = (uint32_t)dr * 65536u + (uint32_t)db;
    o = p->col + b * UC;
    if (!w || !w->on)
        for (y = n; y; y--, o -= UC) {
            uint32_t v;
            gr = gr * 1103515245u + 12345u;
            lo = gr >> 21;
            v = rb + lo * 65535u + 2047u;
            v = UDOT(v, g);
            if (first) {                             /* (the dot the thing before ended in is part of both) */
                first = 0u;
                if (p->part)
                    v = mix565(v, p->held, p->part);
            }
            *o = (uint16_t)v;
            rb += d;
            g += (uint32_t)dg;
        }
    else {                                           /* two storeys to a pace; a window is dark, or somebody is home */
        int32_t hh = w->hh, was = -1, lamp = 0;
        uint32_t lr = (uint32_t)w->lit.r << 16 | (uint32_t)w->lit.b;
        for (y = n; y; y--, o -= UC) {
            uint32_t v, r_ = rb, q = g;
            int32_t f = hh & 65535, in_ = w->half - (f > w->mid ? f - w->mid : w->mid - f);            /* (from its sill to its head, soft over a dot) */
            if (in_ > -16000 && hh > 0 && hh < w->top) {
                in_ = (in_ >> 4) * w->inv >> 8;
                in_ += 16;
                in_ = in_ < 0 ? 0 : in_ > 32 ? 32 : in_;
                in_ = in_ * w->across >> 5;
                if (in_) {
                    if (was != hh >> 16) {
                        was = hh >> 16;
                        lamp = (umix(w->id + (uint32_t)was * 977u) & 255u) < w->few;
                    }
                    if (lamp) {                      /* light is added */
                        uint32_t e = (r_ >> 16) + ((lr >> 16) * (uint32_t)in_ >> 5), b_ = (r_ & 65535u) + ((lr & 65535u) * (uint32_t)in_ >> 5);
                        q += (uint32_t)w->lit.g * (uint32_t)in_ >> 5;
                        e = e > 63400u ? 63400u : e;
                        b_ = b_ > 63400u ? 63400u : b_;
                        q = q > 63400u ? 63400u : q;
                        r_ = e << 16 | b_;
                    } else {
                        uint32_t k = (uint32_t)(in_ * w->dark) >> 5;       /* of 32 */
                        r_ -= (r_ >> 5 & 0x07FF07FFu) * k;
                        q -= (q >> 5) * k;
                    }
                }
            }
            hh += w->dh;
            gr = gr * 1103515245u + 12345u;
            lo = gr >> 21;
            v = r_ + lo * 65535u + 2047u;
            v = UDOT(v, q);
            if (first) {
                first = 0u;
                if (p->part)
                    v = mix565(v, p->held, p->part);
            }
            *o = (uint16_t)v;
            rb += d;
            g += (uint32_t)dg;
        }
    }
    p->gr = gr;
    p->low = to;
    if (to > 0.0f) {
        o += UC;                                     /* the last of them: how much of it is this */
        p->held = *o;
        p->part = (uint32_t)(int32_t)(32.0f * ((float)(a + 1) - to));
    }
}
typedef struct { float hor, cam, rx, ry, lamp, amp[3], off[3], near_[3]; const float *pale; } uray_t;       /* near_, off: how far along it passes nearest to a ring's middle, and how near, squared */
static inline const float *usea(const uray_t *q, float y)            /* the water's own light, by how high we look */
{
    return U.sea[clamp_((int32_t)((y - q->hor) * 0.25f) + 40, 0, 95)];
}
/* the colour of something at (x, y), so far off, in row `at`: how much of our lamp it throws back, how much of what comes down */
static void ushade(ucol_t *c, const uray_t *q, float t, float at, float x, float y, float lamp, float sky)
{
    const float *w = usea(q, at), *s = U.tone[1], *l = U.tone[2];
    float far_ = q->pale[clamp_((int32_t)(t * 8.0f), 0, 199)], n = far_ * far_ * lamp * q->lamp * 1.25f / (1.7f + 0.26f * t * t), m = 1.0f - far_ * (1.0f - sky), glow_ = 0.0f;
    uint32_t i;
    for (i = 0; i < 3u; i++)
        if (U.wave[i].a > 0.0f) {
            float dx = x - U.wave[i].x, dy = y - U.wave[i].y, e;
            dx -= (float)UN * fm_floorf(dx * (1.0f / (float)UN) + 0.5f);
            dy -= (float)UN * fm_floorf(dy * (1.0f / (float)UN) + 0.5f);
            e = U.wave[i].r - fm_sqrtf(dx * dx + dy * dy + 0.01f);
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
        float ya = fm_maxf(y1, pen->low - 22.0f), tb = fm_maxf(up_ / fm_maxf(pen->low - q->hor, 0.5f), 0.05f), ta = up_ / fm_maxf(ya - q->hor, 0.5f);
        ushade(&lo_, q, tb, pen->low, U.x + q->rx * tb, U.y + q->ry * tb, pale, 0.20f);
        ushade(&hi_, q, ta, ya, U.x + q->rx * ta, U.y + q->ry * ta, pale, 0.20f);
        upstroke(pen, ya, &lo_, &hi_, 0);
    }
}
static void uwall(upen_t *pen, const uray_t *q, float t, float from, float to, uint32_t at, int32_t along, int32_t cell)
{
    static const float ACROSS[4] = {2.0f, 3.0f, 2.0f, 1.0f}, UPW[4] = {1.7f, 2.4f, 2.0f, 1.0f}, WIDE[4] = {0.17f, 0.20f, 0.24f, 0.20f};
    static const int32_t HALF[4] = {21000, 14500, 13000, 25000};
    float foc = U.foc, z = U.z, y1 = q->hor + (z - to) * foc / t, wx = U.x + q->rx * t, wy = U.y + q->ry * t, face = along ? 0.60f : 0.90f, ytop = fm_maxf(y1, -1.0f), foot = fm_minf(pen->low, q->hor + (z - from) * foc / t);
    uint32_t kind = U.kind[at], n, st = kind >> 4 & 3u;
    const uint8_t *hs = U.h[at];
    ucol_t lo_, hi_;
    upane_t w;
    if (y1 >= pen->low)
        return;
    (void)foot;
    w.on = 0;
    face *= 0.70f + 0.045f * (float)(kind & 7u);
    ushade(&lo_, q, t, pen->low, wx, wy, face * 0.75f, 0.0f);
    ushade(&hi_, q, t, ytop, wx, wy, face, 0.12f);
    if (kind && kind < 128u && t < 15.0f) {
        float u = (along ? wx : wy) * ACROSS[st], wide = 2.0f * ACROSS[st] * t / foc / fm_maxf(fm_fabsf(along ? q->ry : q->rx), 0.12f), clear = fm_clampf((15.0f - t) * 0.16f, 0.0f, 1.0f), lit = 0.0f, cut, by, off;
        int32_t which = (int32_t)fm_floorf(u);
        off = fm_fabsf(u - (float)which - 0.5f);
        cut = fm_clampf((WIDE[st] - off) / wide + 0.5f, 0.0f, 1.0f);
        by = 2.0f * WIDE[st];
        if (wide > by)                               /* (too narrow to be told apart: then all of it is a little darker) */
            cut += (by - cut) * fm_minf(1.0f, (wide - by) * 2.5f);
        if (cut > 0.02f) {
            uint8_t lowest = hs[0] < hs[1] ? hs[0] : hs[1], l2 = hs[2] < hs[3] ? hs[2] : hs[3];
            w.on = 1;
            w.id = umix((uint32_t)(which & 255) * 131u + (uint32_t)along * 7919u + (uint32_t)(cell & (UN - 1)) * 4099u);
            for (n = 0; n < 3u; n++)                 /* the ring has gone by: they come on, not all together, and go */
                if (U.wave[n].a > 0.0f) {
                    float dx = wx - U.wave[n].x, dy = wy - U.wave[n].y, e;
                    dx -= (float)UN * fm_floorf(dx * (1.0f / (float)UN) + 0.5f);
                    dy -= (float)UN * fm_floorf(dy * (1.0f / (float)UN) + 0.5f);
                    e = U.wave[n].r - 0.7f - 1.6f * (float)(w.id >> 24) * (1.0f / 255.0f) - fm_sqrtf(dx * dx + dy * dy + 0.01f);
                    if (e > 0.0f) {
                        e = fm_minf(1.0f, e * 0.8f) * fm_maxf(0.0f, 1.0f - e * (0.08f + 0.04f * (float)(w.id >> 16 & 3u)));
                        lit = fm_maxf(lit, e * fm_minf(1.0f, 1.3f * U.wave[n].a));
                    }
                }
            w.few = 105u;
            if ((w.id >> 8 & 31u) == 0u && lit < 0.4f && t > 2.0f) {                                   /* and here and there one is on all the time: until we come near */
                lit = fm_maxf(lit, 0.4f * fm_clampf((t - 2.0f) * 0.7f, 0.0f, 1.0f));
                w.few = 40u;
            }
            if (lit < 0.01f)
                w.few = 0u;
            lit *= q->pale[clamp_((int32_t)(t * 6.0f), 0, 199)] * clear;                               /* (a light carries further than what it falls on) */
            w.lit.r = (int32_t)fm_minf(U.tone[3][0] * lit, 63400.0f);
            w.lit.g = (int32_t)fm_minf(U.tone[3][1] * lit, 63400.0f);
            w.lit.b = (int32_t)fm_minf(U.tone[3][2] * lit, 63400.0f);
            w.across = (int32_t)(32.0f * cut);
            w.dark = (int32_t)(21.0f * clear);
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
    upstroke(pen, y1, &lo_, &hi_, &w);
}
static void ucolumn(int32_t c, uray_t *q)
{
    float foc = U.foc, z = U.z, px = U.x, py = U.y, rx = q->rx, ry = q->ry, hor = q->hor, t = 0.02f, t1, was, flat_ = -1.0f, ix = 1.0f / (fm_fabsf(rx) + 1e-5f), iy = 1.0f / (fm_fabsf(ry) + 1e-5f), nx, ny;
    int32_t cx = (int32_t)fm_floorf(px), cy = (int32_t)fm_floorf(py), sx = rx > 0.0f ? 1 : -1, sy = ry > 0.0f ? 1 : -1, along = 0, b = 0, n;
    uint32_t code = 0xFFFFFFFFu;
    upen_t pen;
    ucol_t lo_, hi_;
    pen.col = upx + c;
    pen.low = (float)W;
    pen.held = pen.part = 0u;
    pen.gr = K.rng * 7u + (uint32_t)c * 2654435769u;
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
            } else {                                 /* it slopes: half of it, and the other half */
                float ta = t, ha = h0;
                flat_ = -1.0f;
                for (n = 1; n < 3 && pen.low > 0.0f; n++) {
                    float f = 0.5f * (float)n, tb = t + (t1 - t) * f, hb = slope_at(h, fm_clampf(u0 + (u1 - u0) * f, 0.0f, 1.0f), fm_clampf(w0 + (w1 - w0) * f, 0.0f, 1.0f)), y1 = hor + (z - hb) * foc / tb;
                    if (y1 < pen.low - 0.02f) {
                        float up_ = (hb - ha) / fm_maxf(tb - ta, 0.05f);
                        up_ = U.kind[at] ? fm_clampf(0.62f + 0.55f * up_, 0.35f, 1.15f) : fm_clampf(0.75f + 0.35f * up_, 0.60f, 0.90f);
                        ushade(&lo_, q, ta, pen.low, px + rx * ta, py + ry * ta, up_, 0.20f);
                        ushade(&hi_, q, tb, y1, px + rx * tb, py + ry * tb, up_, 0.20f);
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
        float ya = fm_maxf(pen.low - 14.0f, -0.5f), y = pen.low;
        const float *l = U.tone[2];
        ucol_t *o = &lo_;
        for (n = 0; n < 2; n++, o = &hi_, y = ya) {
            const float *w = usea(q, y);
            float e = 0.0f;
            int32_t i;
            for (i = 0; i < 3; i++)
                if (q->amp[i] > 0.0f) {
                    float up_ = z + (hor - y) / foc * q->near_[i] - 3.0f, r = U.wave[i].r, off = (q->off[i] + up_ * up_) / (r * r);
                    off = off < 1.0f ? 0.20f / (1.36f - off) : 0.55f * fm_maxf(0.0f, 1.0f - 1.3f * (off - 1.0f)) * fm_maxf(0.0f, 1.0f - 1.3f * (off - 1.0f));
                    e += q->amp[i] * off;
                }
            o->r = uc_(w[0] + l[0] * e);
            o->g = uc_(w[1] + l[1] * e);
            o->b = uc_(w[2] + l[2] * e);
        }
        upstroke(&pen, ya, &lo_, &hi_, 0);
    }
}
/* something very large. It is only ever where the light isn't; and a few cold lights down its side, that go along it */
static void ubig(float dt)
{
    float c = cosine(U.a), s = sine(U.a), dx, dy, t, x, foc = U.foc, len, y0, fade, dark;
    int32_t i, k, x0, x1;
    if (!U.big) {
        U.big_t -= dt;
        if (U.big_t > 0.0f)
            return;
        U.big = 1;
        U.big_side = unit() < 0.5f ? -1.0f : 1.0f;
        U.big_d = span_(8.5f, 13.0f);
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
    dark = 36.0f * fade * fm_expf(-0.105f * t);
    len = 5.6f * foc / t;
    y0 = U.hor + (U.z - U.big_z) * foc / t;
    x = 120.0f + x * foc / t;
    x0 = clamp_((int32_t)((x - len) * 0.5f), 0, UC);
    x1 = clamp_((int32_t)((x + len) * 0.5f), 0, UC);
    for (k = 0; k < UBRK - 1 && UAT[k] < t; k++) {}
    for (i = x0; i < x1; i++) {
        float u = ((float)(2 * i) - x) / len * (U.big_side < 0.0f ? 1.0f : -1.0f), th, mid, low;             /* u: 1 its head */
        int32_t y, a, b, lamp_;
        th = fm_maxf(0.0f, 1.0f - u * u);            /* (blunt in front, and going away to nothing behind) */
        th = 0.40f * len * th * fm_sqrtf(th) * (0.55f + 0.45f * u) + 0.03f * len * th;
        mid = y0 + 0.10f * len * (1.0f - u) * sine(0.30f * u - K.t * 0.085f) + (float)(2 * i - 120) * U.roll;
        low = (float)U.brk[k][i];
        a = clamp_((int32_t)(mid - th), 0, W);
        b = clamp_((int32_t)fm_minf(mid + th, low), 0, W);
        for (y = a; y < b; y++) {
            float e = fm_fabsf((float)y - mid) / fm_maxf(th, 1.0f);
            uint32_t q = (uint32_t)(int32_t)(dark * smooth_(fm_clampf(1.0f - e, 0.0f, 1.0f)));
            upx[y * UC + i] = (uint16_t)mix565(upx[y * UC + i], 0u, q);
        }
        lamp_ = (int32_t)(u * 7.0f + 20.0f);
        if (fm_fabsf(u) < 0.8f && fm_fabsf(u * 7.0f + 20.5f - (float)(lamp_ + 1)) < 0.12f + 1.0f / len * 4.0f) {
            y = (int32_t)(mid + 0.25f * th);
            if (y >= 1 && y < (int32_t)low - 1 && y < W - 1) {
                float g = fade * fm_maxf(0.0f, sine(0.09f * (float)lamp_ - K.t * 0.16f)) * 0.34f;
                uint32_t v = (uint32_t)(int32_t)(U.tone[2][0] * g) >> 11 << 11 | (uint32_t)(int32_t)(U.tone[2][1] * g) >> 10 << 5 | (uint32_t)(int32_t)(U.tone[2][2] * g) >> 11;
                upx[y * UC + i] = (uint16_t)mix565(upx[y * UC + i], v, 20u);
                upx[(y + 1) * UC + i] = (uint16_t)mix565(upx[(y + 1) * UC + i], v, 9u);
            }
        }
    }
}
/* weed, on the roofs and in the gutters: it leans with whatever the water is doing */
static void uweed(void)
{
    float c = cosine(U.a), s = sine(U.a), foc = U.foc;
    int32_t i, j, n = 0, bx = (int32_t)fm_floorf(U.x), by = (int32_t)fm_floorf(U.y);
    for (j = -7; j <= 7; j++)
        for (i = -7; i <= 7; i++) {
            uint32_t at = uat(bx + i, by + j), id, m;
            float wx, wy, t, x, h, pale;
            id = umix(at + (K.seed & 0xFFFFu) * 4096u);
            if ((id & 15u) > 1u || (h = most4(U.h[at])) > U.z + 0.6f || h - (float)U.h[at][0] * UZ > 0.3f)
                continue;
            wx = (float)(bx + i) + 0.2f + 0.6f * (float)(id >> 8 & 255u) * (1.0f / 255.0f) - U.x;
            wy = (float)(by + j) + 0.2f + 0.6f * (float)(id >> 16 & 255u) * (1.0f / 255.0f) - U.y;
            t = wx * c + wy * s;
            x = wy * c - wx * s;
            if (t < 0.9f || t > 6.5f || fm_fabsf(x) > t || n > 10)
                continue;
            n++;
            pale = fm_minf(1.0f, (t - 0.9f) * 1.5f) * fm_minf(1.0f, (6.5f - t) * 0.5f);
            for (m = 0; m < 3u; m++) {
                float tall = (0.55f + 0.30f * (float)(id >> (24u + m) & 3u)) * foc / t, foot = U.hor + (U.z - h) * foc / t, sx = 120.0f + (x + 0.10f * ((float)m - 1.0f)) * foc / t, ph = K.t * 0.055f + 0.13f * (wx + U.x) + 0.17f * (float)m;
                int32_t y, k, y1 = clamp_((int32_t)foot, -1, W - 1), y0 = clamp_((int32_t)(foot - tall), 0, W), wide = t < 2.2f ? 2 : 1;
                for (k = 0; k < UBRK - 1 && UAT[k + 1] < t; k++) {}
                for (y = y1; y >= y0; y--) {
                    float u = (foot - (float)y) / tall;
                    int32_t q = (int32_t)((sx + 0.16f * tall * u * (sine(ph + 0.45f * u) + 0.5f * u)) * 0.5f), e;
                    for (e = 0; e < wide; e++, q++)
                        if (q >= 0 && q < UC && y < (int32_t)U.brk[k][q])
                            upx[y * UC + q] = (uint16_t)mix565(upx[y * UC + q], U.weed, (uint32_t)(int32_t)(pale * (24.0f - 13.0f * u)));
                }
            }
        }
}
static void sunken(const view_t *v, float dt)
{
    static const float DIM[4] = {1.0f, 1.05f, 0.80f, 1.25f};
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
            if (U.wave[i].r > 30.0f)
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
        float e = (40.0f - (float)i) * 4.0f / 132.0f, l = 0.10f + 0.90f * smooth_(fm_clampf(0.42f + e * 0.62f, 0.0f, 1.0f));
        l *= 0.92f + 0.08f * K.tide;
        for (n = 0; n < 3u; n++)
            U.sea[i][n] = U.tone[0][n] * l + 500.0f * light;
    }
    for (i = 0; i < 200u; i++)
        pale[i] = upale((int32_t)i);
    {
        float d = 0.16f * light;
        const uint8_t *w = SEA[U.hues][0];
        U.weed = (uint32_t)(int32_t)((float)w[0] * d * 0.35f) >> 3 << 11 | (uint32_t)(int32_t)((float)w[1] * d) >> 2 << 5 | (uint32_t)(int32_t)((float)w[2] * d * 0.5f) >> 3;
    }
    U.foc = 132.0f;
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
            float dx = U.wave[i].x - U.x, dy = U.wave[i].y - U.y, l2 = 1.0f / (1.0f + q.cam * q.cam), a;
            q.amp[i] = 0.0f;
            if (U.wave[i].a <= 0.0f)
                continue;
            dx -= (float)UN * fm_floorf(dx * (1.0f / (float)UN) + 0.5f);
            dy -= (float)UN * fm_floorf(dy * (1.0f / (float)UN) + 0.5f);
            a = (dx * q.rx + dy * q.ry) * l2;
            q.off[i] = fm_maxf(0.0f, dx * dx + dy * dy - a * a / l2);
            q.near_[i] = fm_maxf(a, 0.0f);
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
static void sunken_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const uint16_t *p = upx + y0 * UC;
    int32_t x, y;
    uint32_t i;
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
