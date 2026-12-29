/* SPDX-License-Identifier: MPL-2.0 */
/* SHORE (part of look.c): the edge of the sea, from just over it, straight down. (The owner's: "waves washing up on a beach like overhead view kind of like the aeroplane one but closer to the ground. Could
 * wash up shells?") The top of the screen is the water, the bottom the sand, and one goes slowly along.
 *
 * The breath is the sea. A wave comes up as it goes in, as far as it will, no two alike and nowhere the same distance; and draws back as it goes out, and what it has been over is dark, and dries. At its edge
 * there is foam, that is torn into lace behind it; the water is clear where it is thin, and light moves about in it. And it leaves things: a note that was heard while it came up is a shell where it
 * turned. The next one takes some of them back.
 *
 * What lies between two rows and two columns is between them (one dot in four is worked out, always the same places on the beach, so that nothing crawls); the shells, and the grain of the sand, are dot by dot */
#define H_ M.shore
#define HN 16u                                       /* so many shells, at the most */
#define HF 14u                                       /* and footprints */
#define HC 128                                       /* columns of the beach that are kept: every other dot */
enum { SH_SNAIL, SH_FAN, SH_COCKLE, SH_TURRET, SH_STAR, SH_GLASS, NSHELL };
/* a small world of cells that joins up with itself: how far each place is from the edge between two of them. Foam is that; and so is the light at the bottom of the water */
static void shore_cells(void)
{
    uint8_t at[64][2];
    uint32_t i;
    int32_t x, y, j, k;
    for (i = 0; i < 64u; i++) {
        at[i][0] = (uint8_t)(rnd() >> 29);
        at[i][1] = (uint8_t)(rnd() >> 29);
    }
    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++) {
            int32_t a = 9999, b = 9999;
            for (j = -1; j <= 1; j++)
                for (k = -1; k <= 1; k++) {
                    const int32_t cx = (x >> 3) + k, cy = (y >> 3) + j;
                    const uint8_t *q = at[(cy & 7) * 8 + (cx & 7)];
                    const int32_t dx = cx * 8 + q[0] - x, dy = cy * 8 + q[1] - y, d = dx * dx + dy * dy;
                    if (d < a) { b = a; a = d; }
                    else if (d < b) b = d;
                }
            {
                const float e = fm_sqrtf((float)b) - fm_sqrtf((float)a);
                H_.cell[y][x] = (uint8_t)(int32_t)fm_minf(255.0f, e * 46.0f);
            }
        }
}
static float shore_wave(float x, uint32_t n)         /* how far up the beach a wave comes there: about 0..1 */
{
    return 0.62f * anoise(x * (1.0f / 105.0f), (float)n * 3.7f, 41u) + 0.26f * anoise(x * (1.0f / 38.0f), (float)n * 5.3f, 42u) + 0.12f * anoise(x * (1.0f / 15.0f), (float)n * 7.1f, 43u);
}
static void shell_put(float x, float y)
{
    uint32_t i, best = 0u;
    float old = -1.0f;
    for (i = 0; i < HN; i++) {
        const float a = H_.sh[i].on ? H_.sh[i].age : 1e6f;
        if (a > old) {
            old = a;
            best = i;
        }
    }
    {
        shell_t_ *s = &H_.sh[best];
        const uint32_t d = (rnd() >> 9) % 16u;
        s->on = 1u;
        s->kind = (uint8_t)(d < 6u ? SH_SNAIL : d < 9u ? SH_FAN : d < 12u ? SH_COCKLE : d < 14u ? SH_TURRET : d < 15u ? SH_STAR : SH_GLASS);
        s->x = x;
        s->y = y;
        s->r = span_(7.5f, 13.0f) * (s->kind == SH_STAR ? 1.35f : s->kind == SH_GLASS ? 0.55f : s->kind == SH_TURRET ? 1.25f : 1.0f);
        s->turn = unit();
        s->hue = (uint8_t)(rnd() >> 24);
        s->left = unit() < 0.5f;
        s->age = 0.0f;
        s->g = 0.0f;
        s->gone = 0u;
    }
}
static void shore_born(void)
{
    uint8_t *q = (uint8_t *)(void *)&H_;
    uint32_t i;
    for (i = 0; i < sizeof H_; i++)
        q[i] = 0u;
    shore_cells();
    H_.x = 1000.0f + 4000.0f * unit();
    H_.way = unit() < 0.5f ? 1.0f : -1.0f;
    H_.n = 1u + (rnd() >> 20);
    H_.day = 4.0f * unit();
    H_.q = 0.1f;
    for (i = 0; i < HC; i++)
        H_.reach[i] = 60.0f;
    for (i = 0; i < 6u; i++) {                       /* (there have been waves before) */
        shell_put(H_.x + span_(10.0f, 230.0f), span_(120.0f, 215.0f));
        H_.sh[i].g = 1.0f;
    }
    H_.step_t = span_(20.0f, 40.0f);
}
static OWN_FN void shore(const view_t *v, float dt)
{
    /* what light there is: how much of each colour; and the sky, that is in what is wet */
    static const float DAY[4][6] = {{1.00f, 0.97f, 0.90f, 0.62f, 0.78f, 0.90f}, {1.06f, 0.80f, 0.60f, 0.98f, 0.58f, 0.42f}, {0.66f, 0.60f, 0.78f, 0.58f, 0.40f, 0.62f}, {0.30f, 0.38f, 0.56f, 0.36f, 0.48f, 0.72f}};
    const float was = H_.q, l = K.lit * 1.04f;
    int32_t i, c;
    uint32_t k;
    mark_t m;
    float f;
    H_.x += H_.way * dt * 5.0f * fm_clampf(v->pace, 0.6f, 1.6f);
    H_.t += dt;
    H_.day += dt * (1.0f / 95.0f);
    H_.day -= H_.day >= 4.0f ? 4.0f : 0.0f;
    k = (uint32_t)(int32_t)H_.day;
    f = smooth_(fm_clampf((H_.day - (float)k - 0.55f) * 2.2f, 0.0f, 1.0f));
    for (i = 0; i < 6; i++)
        H_.sun[i] = (DAY[k & 3u][i] + (DAY[(k + 1u) & 3u][i] - DAY[k & 3u][i]) * f) * l;
    /* the sea goes by the breath */
    ease(&H_.q, fm_clampf(K.tide * 1.06f - 0.02f, 0.0f, 1.0f), dt * 2.6f);
    if (H_.q > H_.top)
        H_.top = H_.q;
    while (snail_mark(&m))                           /* a note, while it comes up: something it has with it */
        if (H_.nput < 5u && (H_.q >= was || H_.q > 0.6f) && unit() < 0.6f)
            H_.put[H_.nput++] = m.x;
    if (H_.q < was && !H_.fell && H_.top > 0.35f) {  /* it has turned: it lets go of what it had */
        H_.fell = 1u;
        while (H_.nput) {
            const float x = H_.x + 120.0f + 0.86f * (float)H_.put[--H_.nput] + 8.0f * both();
            shell_put(x, 34.0f + H_.top * (92.0f + 96.0f * shore_wave(x, H_.n)) - span_(3.0f, 24.0f));
        }
    }
    if (H_.fell && H_.q > was && H_.q < 0.5f * H_.top) {         /* and here is the next */
        H_.fell = 0u;
        H_.top = 0.0f;
        H_.n++;
        for (k = 0; k < HN; k++)
            H_.sh[k].gone = unit() < 0.42f;
    }
    /* how far it is, column by column; how far it has been */
    c = (int32_t)fm_floorf(H_.x * 0.5f);
    for (i = c - 3; i < c + 124; i++) {
        const uint32_t j = (uint32_t)i & (HC - 1u);
        const float x = 2.0f * (float)i, e = 34.0f + H_.q * (92.0f + 96.0f * shore_wave(x, H_.n)) + 2.5f * sine(x * 0.011f + H_.t * 0.13f);
        if (H_.col[j] != i) {                        /* (new, at the side we are going to) */
            H_.col[j] = i;
            H_.reach[j] = 34.0f + H_.top * (92.0f + 96.0f * shore_wave(x, H_.n));
            H_.line[j] = H_.reach[j];
            H_.age[j] = 9.0f;
            {                                        /* (as wet as what is next to it) */
                const uint32_t n = (uint32_t)(i < c + 60 ? i + 1 : i - 1) & (HC - 1u);
                if (H_.col[n] == (i < c + 60 ? i + 1 : i - 1)) {
                    H_.reach[j] -= fm_clampf(H_.line[n] - H_.reach[n], 0.0f, 90.0f);
                    H_.age[j] = H_.age[n];
                }
            }
        }
        H_.edge[j] = e;
        H_.out[j] = e - 96.0f - 30.0f * H_.q - 46.0f * (shore_wave(x + 300.0f, H_.n + 1u) - 0.5f);          /* (and where the next one is breaking) */
        H_.reach[j] -= dt * 3.4f;                    /* (it dries, from the top) */
        if (e >= H_.reach[j]) {
            H_.reach[j] = e;
            H_.line[j] = e;
            H_.age[j] = 0.0f;
        } else
            H_.age[j] += dt;
    }
    for (k = 0; k < HN; k++) {                       /* the shells: there, or under it, or gone with it */
        shell_t_ *s = &H_.sh[k];
        float e;
        if (!s->on)
            continue;
        s->age += dt;
        e = H_.edge[(uint32_t)(int32_t)(s->x * 0.5f) & (HC - 1u)] - s->y;
        if (s->x < H_.x - 40.0f || s->x > H_.x + 280.0f || (s->gone && s->g < 0.02f)) {
            s->on = 0u;
            continue;
        }
        s->under = fm_clampf(e * (1.0f / 60.0f), 0.0f, 1.0f);
        ease(&s->g, s->gone && e > 14.0f ? 0.0f : 1.0f, dt * 1.8f);
    }
    /* and now and then somebody has walked here */
    H_.step_t -= dt;
    if (F.p > 0.10f && H_.step_t <= 0.0f && F.phase == F_LIVE) {
        if (!H_.nstep) {
            H_.nstep = 9u + (rnd() >> 9) % 5u;
            H_.sx = unit() < 0.5f ? H_.x + span_(-10.0f, 60.0f) : H_.x + span_(180.0f, 250.0f);
            H_.sdir = H_.sx < H_.x + 120.0f ? 1.0f : -1.0f;
            H_.sy = span_(196.0f, 222.0f);
        }
        {
            step_t_ *s = &H_.ft[H_.nft++ % HF];
            H_.nstep--;
            H_.sx += H_.sdir * 25.0f;
            H_.sy -= span_(0.5f, 4.5f);
            s->x = H_.sx;
            s->y = H_.sy + (H_.nstep & 1u ? 6.0f : -6.0f);
            s->g = 0.0f;
            s->on = 1u;
            s->side = H_.nstep & 1u;
            s->dir = H_.sdir;
        }
        H_.step_t = H_.nstep ? 0.85f : span_(45.0f, 90.0f);
    }
    for (k = 0; k < HF; k++) {
        step_t_ *s = &H_.ft[k];
        if (!s->on)
            continue;
        if (H_.edge[(uint32_t)(int32_t)(s->x * 0.5f) & (HC - 1u)] > s->y)        /* (the water has them) */
            s->wet = 1u;
        ease(&s->g, s->wet ? 0.0f : 0.8f, dt * 1.6f);
        if (s->wet && s->g < 0.02f)
            s->on = s->wet = 0u;
    }
}
static inline uint32_t shore_cell(float x, float y)  /* between four of them */
{
    const int32_t a = (int32_t)(x * 16.0f), b = (int32_t)(y * 16.0f), i = a >> 4, j = b >> 4, u = a & 15, w = b & 15;
    const uint8_t *p = H_.cell[j & 63], *q = H_.cell[(j + 1) & 63];
    return (uint32_t)((p[i & 63] * (16 - u) + p[(i + 1) & 63] * u) * (16 - w) + (q[i & 63] * (16 - u) + q[(i + 1) & 63] * u) * w) >> 8;
}
static void shore_row(uint16_t *o, int32_t y, int32_t x0)    /* every other dot of a row, from x0 (which is one of the beach's own) */
{
    const float t = H_.t, fy = (float)y;
    const float *s = H_.sun;
    int32_t x;
    for (x = x0; x < W + 2; x += 2) {
        const int32_t wx = x + H_.ix;
        const uint32_t j = (uint32_t)(wx >> 1) & (HC - 1u);
        const float e = H_.edge[j] - fy, X = (float)(wx & 8191), tone = (float)H_.cell[(y >> 2) & 63][(wx >> 2) & 63] * (1.0f / 255.0f), big = (float)M.shore.cell[(y >> 4) & 63][(wx >> 4) & 63] * (1.0f / 255.0f);
        const float wet = fm_clampf((H_.reach[j] - fy) * 0.10f, 0.0f, 1.0f), dry = 0.92f + 0.05f * tone + 0.05f * big;
        float r, g, b, k, foam = 0.0f;
        /* sand; and wet sand, with some of the sky in it, the more the wetter */
        k = dry * (1.0f - 0.40f * wet);
        r = 0.86f * k;
        g = (0.745f - 0.01f * wet) * k;
        b = (0.57f + 0.05f * wet) * k;
        if (wet > 0.0f) {
            const float sheen = wet * fm_clampf(1.0f - H_.age[j] * 0.11f, 0.0f, 1.0f) * 0.34f;
            r = (r * s[0]) * (1.0f - sheen) + s[3] * sheen * 0.72f;
            g = (g * s[1]) * (1.0f - sheen) + s[4] * sheen * 0.72f;
            b = (b * s[2]) * (1.0f - sheen) + s[5] * sheen * 0.72f;
        } else {
            r *= s[0];
            g *= s[1];
            b *= s[2];
        }
        /* what the last one left where it turned: a thread of foam, that goes */
        if (e < 2.0f && H_.age[j] < 9.0f) {
            const float d = fy - H_.line[j] + 2.0f + 3.0f * tone;
            if (d > -5.0f && d < 5.0f)
                foam = (1.0f - fm_fabsf(d) * 0.2f) * (1.0f - H_.age[j] * (1.0f / 9.0f)) * (tone < 0.55f ? 0.65f : 0.12f);
        }
        if (e > -3.0f) {                             /* the water: how deep; what of the bottom comes up through it; the light that moves about down there */
            const float d = fm_maxf(e, 0.0f), deep = 1.0f - 1.0f / (1.0f + d * 0.020f + d * d * 0.00022f), in = fm_minf(1.0f, (e + 3.0f) * 0.2f);
            const uint32_t c1 = d > 6.0f && deep < 0.86f ? shore_cell(X * 0.24f + t * 0.8f, fy * 0.24f + 0.6f * t) : 255u, c2 = c1 < 150u ? shore_cell(X * 0.19f - t * 0.7f + 20.0f, fy * 0.21f - 0.4f * t) : 255u;
            const float c = (float)(c1 + c2), light = c < 150.0f ? (150.0f - c) * (1.0f / 150.0f) * fm_minf(1.0f, d * 0.03f) * (1.0f - deep) * 1.5f : 0.0f;
            const float wr = 0.05f * s[0], wg = (0.47f - 0.22f * deep) * s[1], wb = (0.56f - 0.16f * deep) * s[2];
            r += (wr + 0.30f * light * s[0] - r) * deep * in + 0.16f * light * s[0] * in - 0.05f * in * r;
            g += (wg + 0.34f * light * s[1] - g) * deep * in + 0.20f * light * s[1] * in;
            b += (wb + 0.30f * light * s[2] - b) * deep * in + 0.17f * light * s[2] * in;
            {                                        /* foam: a ragged edge; lace behind it, thinner the further back; and a second line, further out, where the next one is breaking */
                const float back_ = 34.0f + 142.0f * H_.q, two = fy - H_.out[j], up_ = d < 100.0f || (two > -14.0f && two < 34.0f) ? 0.62f * (float)shore_cell(X * 0.27f + 0.12f * t, (fy - 0.80f * back_) * 0.27f + 300.0f) * (1.0f / 255.0f) + 0.38f * tone : 1.0f, front = e - 4.0f * up_, back = H_.q < 0.02f ? 0.0f : fm_maxf(0.0f, 1.0f - d * (1.0f / 92.0f));
                const float th = 0.07f + 0.36f * back * back;
                float a = front < 7.0f ? fm_clampf(1.15f - fm_fabsf(front - 1.5f) * 0.17f, 0.0f, 1.0f) * (0.55f + 0.45f * (1.0f - up_)) : 0.0f;
                if (up_ < th)
                    a = fm_maxf(a, (1.0f - up_ / th) * (0.25f + 0.75f * back) * 0.95f);
                if (two > -30.0f && two < 8.0f) {    /* (torn behind it, sharp before it) */
                    const float h = two > 0.0f ? 1.0f - two * (1.0f / 8.0f) : 1.0f + two * (1.0f / 30.0f);
                    a = fm_maxf(a, h * h * 0.35f + 0.65f * h * fm_clampf((0.20f + 0.85f * h - up_) * 5.0f, 0.0f, 1.0f));
                }
                foam = fm_maxf(foam, a * in);
            }
        }
        if (foam > 0.0f) {
            const float w = fm_minf(foam, 0.96f);
            r += (0.97f * s[0] - r) * w;
            g += (0.985f * fm_maxf(s[1], 0.92f * s[0]) - g) * w;
            b += (0.98f * fm_maxf(s[2], 0.86f * s[0]) - b) * w;
        }
        if ((uint32_t)x < W)
            o[x] = (uint16_t)rgb_(r, g, b);
    }
}
/* a shell, dot by dot: how it is lit from over to the left, its colours, the shadow it lies in */
static void shell_draw(uint16_t *px, int32_t y0, int32_t rows, const shell_t_ *q)
{
    static const uint8_t COL[8][6] = {{244, 222, 190, 168, 104, 70}, {250, 206, 190, 214, 120, 104}, {238, 228, 212, 120, 96, 92}, {250, 226, 160, 200, 132, 60}, {232, 214, 226, 150, 106, 150}, {240, 236, 226, 190, 160, 130}, {248, 190, 150, 180, 84, 60}, {226, 232, 226, 96, 122, 124}};
    const uint8_t *c = COL[q->hue & 7u];
    const float cx = q->x - (float)H_.ix, cy = q->y, r = q->r, ir = 1.0f / r, co = cosine(q->turn), si = sine(q->turn), *s = H_.sun, a_ = q->g * (1.0f - 0.86f * smooth_(q->under));
    const int32_t xa = clamp_((int32_t)(cx - r - 2.0f), 0, W), xb = clamp_((int32_t)(cx + r + 6.0f), 0, W), ya = clamp_((int32_t)(cy - r - 2.0f), y0, y0 + rows), yb = clamp_((int32_t)(cy + r + 6.0f), y0, y0 + rows);
    int32_t x, y;
    if (a_ < 0.02f)
        return;
    for (y = ya; y < yb; y++)
        for (x = xa; x < xb; x++) {
            const float dx = ((float)x + 0.5f - cx) * ir, dy = ((float)y + 0.5f - cy) * ir;
            float u = dx * co + dy * si, w = -dx * si + dy * co, in = 0.0f, band = 0.0f, nx = dx, ny = dy, h = 0.0f, l, sh, d2 = dx * dx + dy * dy;
            uint16_t *p = &px[(y - y0) * W + x];
            if (q->left)
                w = -w;
            if (q->kind == SH_SNAIL) {               /* the whorl again: small, and one can pick it up */
                const float rr = fm_sqrtf(d2) + 1e-4f, th = rush_round(fm_fabsf(u), fm_fabsf(w)), a = u >= 0.0f ? (w >= 0.0f ? th : 1.0f - th) : (w >= 0.0f ? 0.5f - th : 0.5f + th), rim = 0.72f + 0.26f * a;
                float n = fm_logf(rr / rim) * (1.0f / 0.62f) - a + 9.0f;
                in = (rim - rr) * r + 0.5f;
                n -= fm_floorf(n);
                h = 4.0f * n * (1.0f - n);
                nx = dx / rr * (2.0f * n - 1.0f) * 0.9f + 0.25f * dx;
                ny = dy / rr * (2.0f * n - 1.0f) * 0.9f + 0.25f * dy;
                band = fm_clampf((fm_fabsf(n - 0.5f) < 0.16f ? 0.75f : 0.10f) + 0.35f * (1.0f - rr), 0.0f, 1.0f);
                if (n < 0.10f || n > 0.94f)
                    h *= 0.6f;
            } else if (q->kind == SH_FAN) {          /* from its hinge, ribs */
                const float vx = w + 0.78f, rr = fm_sqrtf(u * u + vx * vx) + 1e-4f, a = u / rr, rib = sine(a * 4.6f), lim = 1.62f + 0.05f * rib;
                in = vx > 0.05f && fm_fabsf(a) < 0.80f ? fm_minf((lim - rr) * r, (0.80f - fm_fabsf(a)) * rr * r) + 0.5f : 0.0f;
                h = 0.62f + 0.38f * rib;
                nx = 0.5f * dx + 0.45f * cosine(a * 4.6f) * co;
                ny = 0.5f * dy + 0.45f * cosine(a * 4.6f) * si;
                band = fm_clampf(0.5f + 0.5f * sine(rr * 2.6f), 0.0f, 1.0f) * 0.7f;
            } else if (q->kind == SH_COCKLE) {
                const float vx = w * 1.22f, e = u * u + vx * vx, g = fm_sqrtf(u * u + (vx - 0.55f) * (vx - 0.55f));
                in = (1.0f - e) * r * 0.5f + 0.5f;
                h = 0.72f + 0.28f * sine(g * 5.5f);
                band = 0.55f * fm_clampf(sine(g * 1.7f + 0.2f), 0.0f, 1.0f) + 0.2f;
                nx = dx * 0.85f;
                ny = dy * 0.85f;
            } else if (q->kind == SH_TURRET) {       /* long, and wound up to a point */
                const float along = (u + 0.95f) * (1.0f / 1.9f), wide = 0.44f * (1.0f - along), n = along * 6.0f + 0.35f * w * 3.0f, f = n - fm_floorf(n);
                in = along > 0.0f && along < 1.0f ? (wide - fm_fabsf(w)) * r + 0.5f : 0.0f;
                h = 0.45f + 0.55f * 4.0f * f * (1.0f - f);
                nx = -si * w / (wide + 0.03f) * (q->left ? -1.0f : 1.0f) * 0.9f;
                ny = co * w / (wide + 0.03f) * (q->left ? -1.0f : 1.0f) * 0.9f;
                band = f < 0.35f ? 0.8f : 0.15f;
            } else if (q->kind == SH_STAR) {
                const float rr = fm_sqrtf(d2) + 1e-4f, th = rush_round(fm_fabsf(u), fm_fabsf(w)), a = u >= 0.0f ? (w >= 0.0f ? th : 1.0f - th) : (w >= 0.0f ? 0.5f - th : 0.5f + th), f = a * 5.0f - fm_floorf(a * 5.0f), g = fm_fabsf(f - 0.5f) * 2.0f, lim = 0.34f + 0.62f * g * g * g;
                in = (lim - rr) * r * 0.55f + 0.5f;
                h = 0.55f + 0.45f * g;
                nx = dx * 0.7f;
                ny = dy * 0.7f;
                band = 0.75f + 0.25f * (float)((ahash((int32_t)(u * 9.0f + 50.0f), (int32_t)(w * 9.0f + 50.0f), 3u) & 3u) == 0u ? -1.6f : 1.0f);
            } else {                                 /* a piece of a bottle, worn round */
                const float e = u * u * 0.7f + w * w * 1.5f + 0.35f * u * w;
                in = (1.0f - e) * r * 0.5f + 0.5f;
                h = 0.8f;
                nx = dx;
                ny = dy;
            }
            {                                        /* its shadow, a little to the right and below */
                const float ex = dx - 0.17f, ey = dy - 0.20f, e = 1.0f - (ex * ex + ey * ey) * (q->kind == SH_TURRET ? 1.0f : 1.08f);
                sh = q->kind == SH_TURRET ? 0.0f : fm_clampf(e * 1.6f, 0.0f, 0.42f) * a_;
            }
            if (sh > 0.0f && in < 1.0f)
                *p = (uint16_t)mix565(*p, 0u, (uint32_t)(int32_t)(32.0f * sh));
            if (in <= 0.0f)
                continue;
            in = fm_minf(in, 1.0f) * a_;
            l = fm_clampf(0.66f + 0.26f * h - 0.34f * nx - 0.42f * ny, 0.25f, 1.22f);
            if (q->kind == SH_GLASS) {
                *p = (uint16_t)mix565(*p, rgb_(0.35f * l * s[0], 0.80f * l * s[1], 0.66f * l * s[2]), (uint32_t)(int32_t)(24.0f * in));
                continue;
            }
            *p = (uint16_t)mix565(*p, rgb_(l * s[0] * ((float)c[0] + ((float)c[3] - (float)c[0]) * band) * (1.0f / 255.0f), l * s[1] * ((float)c[1] + ((float)c[4] - (float)c[1]) * band) * (1.0f / 255.0f), l * s[2] * ((float)c[2] + ((float)c[5] - (float)c[2]) * band) * (1.0f / 255.0f)), (uint32_t)(int32_t)(32.0f * in));
        }
}
static void step_draw(uint16_t *px, int32_t y0, int32_t rows, const step_t_ *q)          /* a foot has been here: a heel, a ball, toes. The side towards the light is dark, the other light */
{
    static const float AT[7][3] = {{-6.6f, 0.0f, 3.3f}, {-2.0f, 0.9f, 2.5f}, {3.2f, 0.3f, 4.2f}, {8.4f, -2.7f, 1.7f}, {8.8f, -0.4f, 1.3f}, {8.2f, 1.6f, 1.2f}, {7.2f, 3.2f, 1.0f}};
    const float cx = q->x - (float)H_.ix, cy = q->y;
    int32_t x, y;
    uint32_t i;
    for (y = clamp_((int32_t)cy - 8, y0, y0 + rows); y < clamp_((int32_t)cy + 9, y0, y0 + rows); y++)
        for (x = clamp_((int32_t)cx - 13, 0, W); x < clamp_((int32_t)cx + 14, 0, W); x++) {
            const float u = ((float)x + 0.5f - cx) * q->dir, w = ((float)y + 0.5f - cy) * (q->side ? 1.0f : -1.0f);
            float in = 0.0f, up_ = 0.0f;
            uint16_t *p = &px[(y - y0) * W + x];
            for (i = 0; i < 7u; i++) {
                const float dx = u - AT[i][0], dy = w - AT[i][1], d = AT[i][2] - fm_sqrtf(dx * dx + dy * dy);
                in = fm_maxf(in, fm_clampf(d + 0.6f, 0.0f, 1.0f));
                if (d < 0.4f && d > -1.6f)
                    up_ = fm_maxf(up_, dx * q->dir + dy * (q->side ? 1.0f : -1.0f) > 0.0f ? 0.6f : 0.0f);
            }
            if (in > 0.0f)
                *p = (uint16_t)mix565(*p, 0u, (uint32_t)(int32_t)(11.0f * in * q->g));
            else if (up_ > 0.0f)
                *p = (uint16_t)mix565(*p, 0xFFDFu, (uint32_t)(int32_t)(7.0f * up_ * q->g * K.lit));
        }
}
#define MEAN(a_, b_) (((a_) & (b_)) + ((((a_) ^ (b_)) & 0xF7DEu) >> 1))
static OWN_FN void shore_band(uint16_t *px, int32_t y0, int32_t rows)
{
    uint16_t last[W] __attribute__((aligned(4)));
    int32_t x, y, ox;
    uint32_t i;
    float lo;
    H_.ix = (int32_t)fm_floorf(H_.x);
    ox = H_.ix & 1;                                  /* (the dots worked out are the beach's own) */
    for (y = 0; y <= rows; y += 2) {
        uint16_t *o = y < rows ? px + y * W : last;
        shore_row(o, y0 + y, ox);
        for (x = ox; x < W - 2; x += 2)
            o[x + 1] = (uint16_t)MEAN(o[x], o[x + 2]);
        if (ox)
            o[0] = o[1];
        else
            o[W - 1] = o[W - 2];
        if (y) {
            const uint32_t *a = (const uint32_t *)(const void *)(px + (y - 2) * W), *b = (const uint32_t *)(const void *)o;
            uint32_t *m = (uint32_t *)(void *)(px + (y - 1) * W);
            for (x = 0; x < W / 2; x++)
                m[x] = (a[x] & b[x]) + (((a[x] ^ b[x]) & 0xF7DEF7DEu) >> 1);
        }
    }
    for (x = 0, lo = 999.0f; x < HC; x++)
        lo = fm_minf(lo, H_.edge[x]);
    for (y = fm_clampf(lo - 6.0f, 0.0f, 999.0f) > (float)y0 ? clamp_((int32_t)lo - 6 - y0, 0, rows) : 0; y < rows; y++) {                     /* the sand has a grain: each dot of the beach its own */
        uint16_t *p = px + y * W;
        for (x = 0; x < W; x++) {
            const uint32_t w = (uint32_t)(x + H_.ix), h = (w * 40503u ^ (uint32_t)(y0 + y) * 30011u) * 2654435769u >> 27;
            if (h < 13u && (float)(y0 + y) > H_.edge[w >> 1 & (HC - 1u)] - 6.0f)
                p[x] = (uint16_t)mix565(p[x], h == 7u ? 0xFFFFu : 0u, h == 7u ? 4u : 1u + (h & 3u));
        }
    }
    for (i = 0; i < HF; i++)
        if (H_.ft[i].on)
            step_draw(px, y0, rows, &H_.ft[i]);
    for (i = 0; i < HN; i++)
        if (H_.sh[i].on)
            shell_draw(px, y0, rows, &H_.sh[i]);
    for (i = 0; i < (uint32_t)(rows * W) / 2u; i++) {
        uint32_t *o = (uint32_t *)(void *)px + i;
        *o = (*o >> 8 & 0x00FF00FFu) | (*o & 0x00FF00FFu) << 8;
    }
}
#undef MEAN
#undef H_
