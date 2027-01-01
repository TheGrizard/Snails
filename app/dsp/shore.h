/* SPDX-License-Identifier: MPL-2.0 */
/* SHORE (part of look.c): the edge of the sea, from just over it, straight down. (The owner's: "waves washing up on a beach like overhead view kind of like the aeroplane one but closer to the ground. Could
 * wash up shells?") The top of the screen is the water, the bottom the sand, and one goes slowly along.
 *
 * The breath is the sea. A wave comes up as it goes in, as far as it will, no two alike and nowhere the same distance; and draws back as it goes out, and what it has been over is dark, and dries. At its edge
 * there is foam, that is torn into lace behind it; the water is clear where it is thin, and light moves about in it. And it leaves things: a note that was heard while it came up is a shell where it
 * turned. The next one takes some of them back.
 *
 * ("Can we flip it the other way around too so have the sea come from the bottom up?") Every other time it is the other way up: all of this is as if the sea were at the top, and shore_band turns it over.
 * It is painted in dots, below */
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
enum { DOT_SMALL, DOT_ROUND, DOT_LARGE, DOT_DAB };
static void shore_dots(void)                         /* the brushes: four of them, each at sixteen places within a dot of the screen */
{
    static const float R[4][2] = {{1.05f, 1.05f}, {1.95f, 1.95f}, {2.50f, 2.50f}, {3.05f, 1.95f}};
    int32_t k, p, x, y;
    for (k = 0; k < 4; k++)
        for (p = 0; p < 16; p++)
            for (y = 0; y < 8; y++) {
                int32_t first = 7, last = 0;
                for (x = 0; x < 7; x++) {
                    const float dx = ((float)x + 0.5f - 3.125f - 0.25f * (float)(p & 3)) / R[k][0], dy = ((float)y + 0.5f - 3.125f - 0.25f * (float)(p >> 2)) / R[k][1];
                    const uint32_t v = (uint32_t)(int32_t)(32.0f * fm_clampf((1.0f - fm_sqrtf(dx * dx + dy * dy)) * R[k][1] + 0.5f, 0.0f, 1.0f));
                    H_.dot[k][p][y * 8 + x] = (uint8_t)(v < 3u ? 0u : v > 29u ? 32u : v);
                    if (v >= 3u) {
                        first = first < x ? first : x;
                        last = x + 1;
                    }
                }
                H_.dot[k][p][y * 8 + 7] = (uint8_t)(first | last << 4);          /* (where that row of it begins and ends) */
            }
}
/* How far up the beach a wave comes, there: about 0..1. ("Maybe the waves can change shape.") Each is of one kind as it starts and of another when it gets there: long; in scallops; one or two tongues;
 * askew; ragged */
static float shore_kind(float x, uint32_t n, uint32_t kind)
{
    const float a = (float)n * 3.7f, big = anoise(x * (1.0f / 105.0f), a, 41u), small = anoise(x * (1.0f / 19.0f), a, 43u);
    if (kind == 1u) {
        const float f = x * (1.0f / 58.0f) + 0.5f * big + a, g = f - fm_floorf(f);
        return 0.30f + 0.34f * fm_sqrtf(4.0f * g * (1.0f - g)) + 0.34f * big;
    }
    if (kind == 2u)
        return 0.20f + 0.66f * smooth_(fm_clampf((anoise(x * (1.0f / 96.0f), a, 42u) - 0.34f) * 2.7f, 0.0f, 1.0f)) + 0.06f * small;
    if (kind == 3u) {
        const float f = x * (1.0f / 430.0f) + 0.37f * a, g = f - fm_floorf(f);
        return 0.10f + 0.70f * (g < 0.5f ? 2.0f * g : 2.0f - 2.0f * g) + 0.14f * big + 0.07f * small;
    }
    if (kind == 4u)
        return 0.40f * big + 0.38f * anoise(x * (1.0f / 38.0f), a, 42u) + 0.22f * small;
    return 0.86f * big + 0.08f * small + 0.04f;
}
static float shore_wave(float x, uint32_t n, float q)          /* (q: how far it has got) */
{
    const uint32_t h = n * 2654435769u >> 8, a = h % 5u, b = (a + 1u + (h >> 8) % 4u) % 5u;
    const float f = smooth_(fm_clampf(q * 1.25f - 0.1f, 0.0f, 1.0f));
    x += (h & 65536u ? 26.0f : -26.0f) * q;          /* (and sideways, a little) */
    return shore_kind(x, n, a) * (1.0f - f) + shore_kind(x, n, b) * f;
}
/* and one of them, now and then, comes for somebody ("and then leave behind a damp shadow of the entity"): it goes further up just there, is slow to let go, and what it leaves is damp in the shape of them */
static float shore_top(float x, uint32_t n, float q)
{
    float w = shore_wave(x, n, q);
    if ((H_.fig == 1u || H_.let > 0.0f) && n == H_.n) {
        const float d = (x - H_.fx) * (H_.over ? 1.0f / 46.0f : 1.0f / 62.0f), b = smooth_(fm_clampf(1.25f - d * d, 0.0f, 1.0f)) * smooth_(fm_clampf(q * 1.6f, 0.0f, 1.0f));
        w += (1.02f - w) * b * (H_.fig == 1u ? 1.0f : smooth_(H_.let));          /* (and lets go of it slowly: the whole shape went at once) */
    }
    return w;
}
static COLD_FN void shell_put(float x, float y)
{
    uint32_t i, k, best = 0u;
    float old = -1.0f;
    for (k = 0; k < 6u; k++)                         /* (not on another) */
        for (i = 0; i < HN; i++) {
            const float dx = x - H_.sh[i].x, dy = y - H_.sh[i].y;
            if (H_.sh[i].on && dx * dx + dy * dy < 420.0f) {
                x += (dx < 0.0f ? -1.0f : 1.0f) * span_(6.0f, 18.0f);
                y += (dy < 0.0f ? -1.0f : 1.0f) * span_(0.0f, 8.0f);
                if (k == 5u)
                    return;                          /* (no room: the sea keeps it) */
            }
        }
    if (H_.fig && fm_fabsf(x - H_.fx) < 34.0f)       /* (not where somebody is) */
        return;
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
        s->r = span_(5.8f, 9.4f) * (s->kind == SH_STAR ? 1.35f : s->kind == SH_GLASS ? 0.62f : s->kind == SH_TURRET ? 1.25f : 1.0f);
        s->turn = unit();
        s->hue = (uint8_t)(rnd() >> 24);
        s->left = unit() < 0.5f;
        s->age = 0.0f;
        s->g = 0.0f;
        s->gone = 0u;
    }
}
static COLD_FN void shore_born(void)
{
    uint8_t *q = (uint8_t *)(void *)&H_;
    uint32_t i;
    for (i = 0; i < sizeof H_; i++)
        q[i] = 0u;
    shore_cells();
    shore_dots();
    H_.x = 1000.0f + 4000.0f * unit();
    H_.way = unit() < 0.5f ? 1.0f : -1.0f;
    H_.n = 1u + (rnd() >> 20);
    H_.day = 4.0f * unit();
    H_.q = 0.06f + 0.6f * unit();
    if (!foreseen())                                 /* (the sea is where the breath is) */
        H_.q = fm_clampf(K.tide * 1.06f - 0.02f, 0.0f, 1.0f);
    H_.top = H_.q;
    for (i = 0; i < HC; i++)
        H_.reach[i] = 60.0f;
    for (i = 0; i < 6u; i++) {                       /* (there have been waves before) */
        shell_put(H_.x + span_(10.0f, 230.0f), span_(120.0f, 215.0f));
        H_.sh[i].g = 1.0f;
    }
    H_.step_t = span_(20.0f, 40.0f);
    K.w_sea ^= 1u;
    H_.over = K.w_sea;                               /* (from the bottom of the screen; the next time, from the top) */
    H_.fwait = 2u + (rnd() >> 9) % 2u;
}
static OWN_FN void shore(const view_t *v, float dt)
{
    /* what light there is: how much of each colour; and the sky, that is in what is wet */
    static const float DAY[4][6] = {{1.00f, 0.97f, 0.90f, 0.62f, 0.78f, 0.90f}, {1.06f, 0.80f, 0.60f, 0.98f, 0.58f, 0.42f}, {0.74f, 0.66f, 0.84f, 0.66f, 0.46f, 0.70f}, {0.38f, 0.45f, 0.68f, 0.44f, 0.56f, 0.82f}};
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
    if (!foreseen() || F.phase == F_LIVE)
        ease(&H_.q, fm_clampf(K.tide * 1.06f - 0.02f, 0.0f, 1.0f), dt * 2.6f);
    if (H_.q > H_.top)
        H_.top = H_.q;
    while (snail_mark(&m))                           /* a note, while it comes up: something it has with it */
        if (H_.nput < 5u && (H_.q >= was || H_.q > 0.6f) && unit() < 0.6f)
            H_.put[H_.nput++] = m.x;
    if (H_.q < was && !H_.fell && H_.top > 0.35f) {  /* it has turned: it lets go of what it had */
        H_.fell = 1u;
        if (H_.fig == 1u) {                          /* (there) */
            H_.fig = 2u;
            H_.let = 1.0f;
            H_.foot = 34.0f + H_.top * (92.0f + 96.0f * 1.02f) - 11.0f;
            H_.ftall = fm_minf(H_.foot - 46.0f, span_(128.0f, 158.0f));
            if (H_.over)                             /* (their feet are to the sea, or their head: they are never upside down) */
                H_.foot -= H_.ftall;
            H_.lean = 0.10f * both();
            H_.damp = 1.0f;
        } else if (H_.fig)
            H_.damp *= 0.80f;
        while (H_.nput) {
            const float x = H_.x + 120.0f + 0.86f * (float)H_.put[--H_.nput] + 8.0f * both();
            shell_put(x, 34.0f + H_.top * (92.0f + 96.0f * shore_top(x, H_.n, H_.top)) - span_(3.0f, 24.0f));
        }
    }
    if (H_.fell && H_.q > was && H_.q < 0.5f * H_.top) {         /* and here is the next */
        H_.fell = 0u;
        H_.top = 0.0f;
        H_.n++;
        H_.turn_ = 1.0f;
        if (!H_.fig && F.shade > 0.0f && F.phase == F_LIVE && !--H_.fwait) {
            H_.fig = 1u;
            H_.fx = H_.x + 120.0f + H_.way * span_(12.0f, 62.0f);
        }
        for (k = 0; k < HN; k++)
            H_.sh[k].gone = unit() < 0.42f || (H_.fig == 1u && fm_fabsf(H_.sh[k].x - H_.fx) < 36.0f);
    }
    if (H_.fig == 2u) {                              /* it dries */
        H_.damp -= dt * (1.0f / 48.0f);
        if (H_.damp < 0.06f || fm_fabsf(H_.fx - H_.x - 120.0f) > 170.0f) {
            H_.fig = 0u;
            H_.damp = 0.0f;
            H_.fwait = 5u + (rnd() >> 9) % 5u;          /* (not often) */
        }
    }
    H_.turn_ = fm_maxf(0.0f, H_.turn_ - dt * 0.7f);
    H_.let = fm_maxf(0.0f, H_.let - dt * 0.75f);
    /* how far it is, column by column; how far it has been */
    c = (int32_t)fm_floorf(H_.x * 0.5f);
    for (i = c - 3; i < c + 124; i++) {
        const uint32_t j = (uint32_t)i & (HC - 1u);
        const float x = 2.0f * (float)i;
        float w_ = shore_top(x, H_.n, H_.q), e;
        if (H_.turn_ > 0.0f)                         /* (out of the shape of the last one) */
            w_ += (shore_wave(x, H_.n - 1u, H_.q) - w_) * smooth_(H_.turn_);
        e = 34.0f + H_.q * (92.0f + 96.0f * w_) + 2.5f * sine(x * 0.011f + H_.t * 0.13f);
        if (H_.fig == 2u && H_.fell && H_.damp > 0.7f) {       /* (it is slow to let go of them) */
            const float d = (x - H_.fx) * (1.0f / 27.0f), z = 1.0f - H_.q / fm_maxf(H_.top, 0.1f);
            e += (H_.over ? 17.0f * smooth_(fm_clampf(1.5f - d * d, 0.0f, 1.0f)) + 21.0f * smooth_(fm_clampf(1.4f - 5.5f * d * d, 0.0f, 1.0f)) : 34.0f * smooth_(fm_clampf(1.3f - d * d, 0.0f, 1.0f))) * fm_clampf(4.0f * z * (1.0f - z), 0.0f, 1.0f);
        }
        if (H_.col[j] != i) {                        /* (new, at the side we are going to) */
            H_.col[j] = i;
            H_.reach[j] = 34.0f + H_.top * (92.0f + 96.0f * shore_top(x, H_.n, H_.top));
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
        H_.out[j] = e - 96.0f - 30.0f * H_.q - 46.0f * (shore_wave(x + 300.0f, H_.n + 1u, 0.3f) - 0.5f);          /* (and where the next one is breaking) */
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
/* How it is painted. ("Can we change the look of surf? I was thinking a pointillist type painting.") There is nothing here but dots, each of one pure colour, and what colour a place is, one's eye makes of
 * several: ochre is yellow and orange with some violet in it, the sea is ultramarine and emerald and a little orange. So nothing is ever mixed: foam is more white dots, a shadow more violet ones.
 * The sand's dots lie where they are. The sea's are counted back from its edge, and it carries them with it, up the beach and down again */
static void dab(uint16_t *px, int32_t y0, int32_t rows, float x, float y, uint32_t brush, uint32_t c, uint32_t t)     /* t: 0..32 of it */
{
    const int32_t a = (int32_t)(x * 4.0f + 64.0f), b = (int32_t)(y * 4.0f + 1024.0f), left = (a >> 2) - 19, top = (b >> 2) - 259 - y0;
    const uint8_t *q = H_.dot[brush][(b & 3) * 4 + (a & 3)];
    const uint32_t cc = (c | c << 16) & 0x07E0F81Fu;
    const int32_t j1 = top > rows - 7 ? rows - top : 7;
    int32_t i, j = top < 0 ? -top : 0;
    uint16_t *o = px + (top + j) * W + left;
    for (q += j * 8; j < j1; j++, q += 8, o += W) {
        int32_t i1 = q[7] >> 4;
        i = q[7] & 7;
        if (i + left < 0)
            i = -left;
        if (i1 + left > W)
            i1 = W - left;
        for (; i < i1; i++) {
            const uint32_t w = q[i] * t;
            if (w == 1024u)
                o[i] = (uint16_t)c;
            else {
                uint32_t p = (o[i] | (uint32_t)o[i] << 16) & 0x07E0F81Fu;
                p = (p + (((cc - p) * (w >> 5)) >> 5)) & 0x07E0F81Fu;
                o[i] = (uint16_t)(p | p >> 16);
            }
        }
    }
}
/* what each place's colour is made of: so much more or less of red, green and blue. Each set comes to about nothing */
static const float DSAND[8][3] = {{0.13f, 0.11f, -0.10f}, {0.13f, -0.09f, -0.30f}, {0.12f, -0.12f, 0.04f}, {-0.20f, -0.22f, 0.16f}, {-0.24f, -0.06f, 0.26f}, {0.12f, 0.14f, 0.20f}, {0.02f, -0.03f, -0.22f}, {-0.10f, 0.08f, -0.12f}};
static const float DSEA[8][3] = {{0.02f, -0.22f, 0.12f}, {-0.05f, 0.16f, 0.06f}, {-0.03f, 0.12f, -0.16f}, {0.20f, -0.18f, 0.10f}, {0.16f, 0.18f, 0.12f}, {-0.05f, -0.06f, 0.16f}, {-0.05f, 0.04f, -0.04f}, {0.52f, 0.06f, -0.26f}};
static const float DFOAM[8][3] = {{0.0f, 0.0f, 0.0f}, {0.0f, -0.02f, -0.16f}, {0.0f, -0.12f, -0.05f}, {-0.20f, -0.06f, 0.02f}, {0.0f, 0.0f, -0.05f}, {-0.12f, -0.14f, 0.02f}, {0.0f, 0.0f, 0.0f}, {-0.16f, 0.0f, -0.06f}};
static inline uint32_t dot_id(int32_t i, int32_t j)
{
    uint32_t h = ((uint32_t)i * 40503u ^ (uint32_t)j * 30011u) * 2654435769u;
    h ^= h >> 15;
    return h * 2246822519u;
}
static float lain(float dx, float up_, float h, float soft)          /* how far within them: up_ is 0 at the feet, 1 at the top of the head; 0..1 */
{
    const float w = h * (up_ > 0.86f ? 0.080f * fm_sqrtf(fm_maxf(0.0f, 1.0f - (up_ - 0.925f) * (up_ - 0.925f) * 175.0f)) : up_ > 0.81f ? 0.034f : up_ > 0.72f ? 0.034f + (0.81f - up_) * 1.18f : 0.140f - 0.075f * (0.72f - up_));
    return fm_clampf((w + soft - fm_fabsf(dx)) / (2.0f * soft), 0.0f, 1.0f);
}
static float shore_shade(float x, float y)           /* somebody's shadow: how much of it there (shadow_over has its shape) */
{
    const float h = F.tall, up_ = (F.y - (H_.over ? (float)W - y : y)) / fm_maxf(h, 4.0f);
    if (F.strong < 0.015f || up_ < -0.06f || up_ > 1.10f)
        return 0.0f;
    return lain(x - F.x - 0.035f * sine(F.sway + up_ * 0.35f) * h, up_, h, 0.030f * h + 1.5f) * soft_((1.06f - up_) * 9.0f) * fm_minf(1.0f, F.strong * 1.5f);
}
static float shore_damp(float x, float y)            /* where somebody has lain: how damp, still. (From the outside in, it dries) */
{
    const float h = H_.ftall, up_ = (H_.over ? y - H_.foot : H_.foot - y) / fm_maxf(h, 4.0f);
    float dx = x - H_.fx - H_.lean * h * up_, e;
    if (H_.fig != 2u || up_ < -0.02f || up_ > 1.02f)
        return 0.0f;
    e = lain(dx, up_, h * 1.10f, 3.6f);
    if (up_ < 0.40f)                                 /* (legs) */
        e = fm_minf(e, fm_clampf((fm_fabsf(dx) - 0.034f * h * (1.0f - up_ * 2.5f)) * 0.4f + 0.5f, 0.0f, 1.0f));
    return e;
}
/* the colour of a dot: at column j of what is kept, x, y on the screen, X along the beach; h, what is its own */
static uint32_t shore_at(uint32_t j, float x, float y, int32_t wx, uint32_t h)
{
    const float t = H_.t, *s = H_.sun, own = (float)(h >> 24) * (1.0f / 256.0f), e = H_.edge[j] - y, X = (float)(wx & 8191);
    const float tone = (float)H_.cell[((int32_t)y >> 2) & 63][(wx >> 2) & 63] * (1.0f / 255.0f), big = (float)H_.cell[((int32_t)y >> 4) & 63][(wx >> 4) & 63] * (1.0f / 255.0f);
    const float wet = fm_clampf((H_.reach[j] - y) * 0.10f + 0.5f - own, 0.0f, 1.0f), lit = 0.34f * (s[0] + s[1] + s[2]);
    const float *a = DSAND[h >> 8 & 7u];
    const float damp = H_.fig == 2u ? fm_clampf((shore_damp((float)wx, y) * (0.30f + 1.00f * H_.damp) - 0.36f - 0.84f * own) * 4.0f + 0.4f, 0.0f, 1.0f) : 0.0f;
    float r, g, b, k, foam = 0.0f, white = 1.0f, sea = 0.0f, m = 0.9f * lit;
    k = (0.93f + 0.05f * tone + 0.06f * big) * (1.0f - 0.24f * wet);
    r = (0.90f - 0.08f * wet) * k * s[0];
    g = (0.755f - 0.07f * wet) * k * s[1];
    b = (0.55f + 0.24f * wet) * k * s[2];
    if (wet > 0.0f) {                                /* (some of the sky, in what is wet) */
        const float sheen = wet * fm_clampf(1.0f - H_.age[j] * 0.11f, 0.0f, 1.0f);
        if (own * 0.9f + 0.1f < sheen * 0.62f && damp < 0.5f) {
            r = 0.86f * s[3];
            g = 0.84f * s[4];
            b = 0.92f * s[5];
        }
    }
    if (damp > 0.0f) {
        r += ((h & 2048u ? 0.42f : 0.26f) * s[0] - r) * damp * 0.54f;
        g += ((h & 2048u ? 0.25f : 0.24f) * s[1] - g) * damp * 0.54f;
        b += ((h & 4096u ? 0.46f : 0.36f) * s[2] - b) * damp * 0.54f;
        m *= 1.0f - 0.20f * damp;
    }
    if (e < 2.0f && H_.age[j] < 9.0f) {              /* what the last one left where it turned: a thread of foam, that goes */
        const float d = y - H_.line[j] + 2.0f + 3.0f * tone;
        if (d > -5.0f && d < 5.0f)
            foam = (1.0f - fm_fabsf(d) * 0.2f) * (1.0f - H_.age[j] * (1.0f / 9.0f)) * (tone < 0.55f ? 0.95f : 0.45f);
    }
    if (e > -3.0f) {                                 /* the water: how deep; the light that moves about down there */
        const float d = fm_maxf(e, 0.0f), deep = 1.0f - 1.0f / (1.0f + d * 0.020f + d * d * 0.00022f);
        const uint32_t c1 = d > 6.0f && deep < 0.90f ? shore_cell(X * 0.24f + t * 0.8f, y * 0.24f + 0.6f * t) : 255u, c2 = c1 < 170u ? shore_cell(X * 0.19f - t * 0.7f + 20.0f, y * 0.21f - 0.4f * t) : 255u;
        const float c = (float)(c1 + c2), light = c < 170.0f ? (170.0f - c) * (1.0f / 170.0f) * fm_minf(1.0f, d * 0.03f) * (1.0f - deep) * 1.9f : 0.0f;
        const float back_ = 34.0f + 142.0f * H_.q, two = y - H_.out[j], up_ = 0.62f * (float)shore_cell(X * 0.27f + 0.12f * t, 300.0f - e * 0.27f) * (1.0f / 255.0f) + 0.38f * tone, back = H_.q < 0.02f ? 0.0f : fm_maxf(0.0f, 1.0f - d * (1.0f / 92.0f));
        const float th = 0.12f + 0.46f * back * back, swell = 0.5f + 0.5f * sine((e + 0.25f * back_) * (1.0f / 74.0f) + 0.1f * tone);
        sea = fm_clampf((deep * 1.9f - own) * 3.0f + 0.4f, 0.0f, 1.0f);
        r += ((0.05f + 0.34f * light) * s[0] - r) * sea;
        g += ((0.60f - 0.36f * deep + 0.10f * swell + 0.34f * light) * s[1] - g) * sea;
        b += ((0.70f - 0.16f * deep + 0.08f * swell + 0.26f * light) * s[2] - b) * sea;
        if (e < 16.0f)                               /* foam: its edge; lace behind it, thinner the further back; and further out, where the next one is breaking */
            foam = fm_maxf(foam, fm_clampf(1.5f - fm_fabsf(e - 2.0f) * (0.08f + 0.17f * big), 0.0f, 1.0f) * (0.80f + 0.30f * (1.0f - up_)));
        white = fm_clampf(0.91f - (e - 8.0f) * 0.05f, 0.58f, 0.91f);             /* (what lies behind it is not so white: a white dot that goes by is a flash) */
        if (up_ < th)
            foam = fm_maxf(foam, (1.0f - up_ / th) * (0.62f + 0.75f * back));
        if (two > -30.0f && two < 8.0f) {
            const float q = two > 0.0f ? 1.0f - two * (1.0f / 8.0f) : 1.0f + two * (1.0f / 30.0f);
            foam = fm_maxf(foam, q * (0.35f + 0.65f * fm_clampf((0.20f + 0.85f * q - up_) * 5.0f, 0.0f, 1.0f)));
        }
        foam *= fm_minf(1.0f, (e + 3.0f) * 0.25f);
    }
    if (sea > 0.5f) {
        a = DSEA[h >> 8 & 7u];
        if ((h >> 8 & 7u) == 7u && (h >> 11 & 1u))
            a = DSEA[0];
        m = 0.95f * lit;
    }
    foam = fm_clampf((foam - 0.12f - 0.66f * own) * 5.0f, 0.0f, 1.0f) * white;
    if (foam > 0.0f) {
        const float *f = DFOAM[h >> 8 & 7u];
        r += a[0] * m * (1.0f - foam);
        g += a[1] * m * (1.0f - foam);
        b += a[2] * m * (1.0f - foam);
        r += ((0.95f + f[0]) * s[0] - r) * foam;
        g += ((0.95f + f[1]) * fm_maxf(s[1], 0.90f * s[0]) - g) * foam;
        b += ((0.95f + f[2]) * fm_maxf(s[2], 0.84f * s[0]) - b) * foam;
    } else {
        r += a[0] * m;
        g += a[1] * m;
        b += a[2] * m;
    }
    k = shore_shade(x, y);
    if (k > 0.0f) {                                  /* (a shadow: violet dots, and blue; the nearer the middle the more) */
        k = fm_clampf((k * 1.1f - own) * 4.0f, 0.0f, 1.0f) * 0.50f;
        r += ((h & 2048u ? 0.34f : 0.16f) * s[0] - r) * k;
        g += ((h & 2048u ? 0.20f : 0.26f) * s[1] - g) * k;
        b += ((h & 4096u ? 0.56f : 0.46f) * s[2] - b) * k;
    }
    return rgb_(r, g, b);
}
/* a shell, at u, w across it (-1..1): whether it is there, how it is lit, which of its two colours */
static float shell_at(const shell_t_ *q, float dx, float dy, float co, float si, float *l, float *band)
{
    const float r = q->r, down = H_.over ? -0.30f : 0.30f, d2 = dx * dx + dy * dy, u = dx * co + dy * si;
    float w = -dx * si + dy * co, in, h, nx = dx, ny = dy;
    if (q->left)
        w = -w;
    if (q->kind == SH_SNAIL) {                       /* the whorl again: small, and one can pick it up */
        const float rr = fm_sqrtf(d2) + 1e-4f, th = rush_round(fm_fabsf(u), fm_fabsf(w)), a = u >= 0.0f ? (w >= 0.0f ? th : 1.0f - th) : (w >= 0.0f ? 0.5f - th : 0.5f + th), rim = 0.72f + 0.26f * a;
        float n = fm_logf(rr / rim) * (1.0f / 0.62f) - a + 9.0f;
        in = (rim - rr) * r + 0.5f;
        n -= fm_floorf(n);
        h = 4.0f * n * (1.0f - n);
        nx = dx / rr * (2.0f * n - 1.0f) * 0.7f + 0.25f * dx;
        ny = dy / rr * (2.0f * n - 1.0f) * 0.7f + 0.25f * dy;
        *band = n < 0.22f || n > 0.86f ? 1.0f : 0.0f;
        h = *band > 0.5f ? 0.0f : h;
    } else if (q->kind == SH_FAN) {                  /* from its hinge, ribs */
        const float vx = w + 0.78f, rr = fm_sqrtf(u * u + vx * vx) + 1e-4f, a = u / rr, rib = sine(a * 3.6f), lim = 1.62f + 0.05f * rib;
        in = vx > 0.05f && fm_fabsf(a) < 0.80f ? fm_minf((lim - rr) * r, (0.80f - fm_fabsf(a)) * rr * r) + 0.5f : 0.0f;
        h = 0.55f + 0.45f * rib;
        nx = 0.5f * dx;
        ny = 0.5f * dy;
        *band = rib < -0.2f ? 1.0f : 0.0f;
    } else if (q->kind == SH_COCKLE) {
        const float vx = w * 1.22f, e = u * u + vx * vx, g = fm_sqrtf(u * u + (vx - 0.55f) * (vx - 0.55f)), z = sine(g * 2.6f + 0.1f);
        in = (1.0f - e) * r * 0.5f + 0.5f;
        h = 0.72f + 0.28f * z;
        *band = z < -0.1f ? 0.9f : 0.05f;
        nx = dx * 0.85f;
        ny = dy * 0.85f;
    } else if (q->kind == SH_TURRET) {               /* long, and wound up to a point */
        const float along = (u + 0.95f) * (1.0f / 1.9f), wide = 0.54f * (1.0f - along) + 0.04f, n = along * 5.0f + 0.35f * w * 3.0f, f = n - fm_floorf(n);
        in = along > 0.0f && along < 1.0f ? (wide - fm_fabsf(w)) * r + 0.5f : 0.0f;
        h = 0.45f + 0.55f * 4.0f * f * (1.0f - f);
        nx = -si * w / wide * (q->left ? -1.0f : 1.0f) * 0.9f;
        ny = co * w / wide * (q->left ? -1.0f : 1.0f) * 0.9f;
        *band = f < 0.35f ? 1.0f : 0.0f;
    } else if (q->kind == SH_STAR) {
        const float rr = fm_sqrtf(d2) + 1e-4f, th = rush_round(fm_fabsf(u), fm_fabsf(w)), a = u >= 0.0f ? (w >= 0.0f ? th : 1.0f - th) : (w >= 0.0f ? 0.5f - th : 0.5f + th), f = a * 5.0f - fm_floorf(a * 5.0f), g = fm_fabsf(f - 0.5f) * 2.0f, lim = 0.36f + 0.62f * g * g * g;
        in = (lim - rr) * r * 0.55f + 0.5f;
        h = 0.55f + 0.45f * g;
        nx = dx * 0.7f;
        ny = dy * 0.7f;
        *band = g < 0.3f && rr < 0.5f ? 0.55f : 1.0f;
    } else {                                         /* a piece of a bottle, worn round */
        const float e = u * u * 0.7f + w * w * 1.5f + 0.35f * u * w;
        in = (1.0f - e) * r * 0.5f + 0.5f;
        h = 0.8f;
        *band = 0.0f;
    }
    *l = fm_clampf(0.74f + 0.26f * h - 0.24f * nx - down * ny, 0.30f, 1.20f);
    return in;
}
static void shell_draw(uint16_t *px, int32_t y0, int32_t rows, const shell_t_ *q)
{
    static const float STAR[2][3] = {{0.86f, 0.24f, 0.10f}, {0.50f, 0.20f, 0.62f}};
    static const uint8_t COL[8][6] = {{255, 224, 170, 176, 84, 60}, {255, 200, 186, 214, 84, 96}, {250, 236, 220, 116, 84, 130}, {255, 222, 120, 220, 110, 40}, {236, 206, 240, 140, 84, 170}, {250, 244, 226, 206, 150, 90}, {255, 176, 130, 170, 60, 60}, {226, 240, 240, 60, 110, 150}};
    const uint8_t *c = COL[q->hue & 7u];
    const float cx = q->x - H_.x, cy = q->y, r = q->r, co = cosine(q->turn), si = sine(q->turn), *s = H_.sun, a_ = q->g * (1.0f - 0.92f * smooth_(q->under)), lit = 0.34f * (s[0] + s[1] + s[2]);
    const int32_t n = (int32_t)(r * r * 1.15f);
    float x = 1.0f, y = 0.0f;
    int32_t k;
    if (a_ < 0.02f || cy + r + 9.0f < (float)y0 || cy - r - 5.0f > (float)(y0 + rows) || cx + r < -9.0f || cx - r > (float)W + 9.0f)
        return;
    if (q->kind != SH_TURRET && q->kind < SH_STAR)
        for (k = 0; k < 11; k++) {                   /* its shadow, a little to the right and below */
            const float at = 0.052f * (float)k - 0.14f, ex = r * (0.13f + 0.95f * cosine(at)), ey = r * (0.15f + 0.95f * sine(at)) * (H_.over ? -1.0f : 1.0f);
            const uint32_t h = dot_id(k, (int32_t)q->hue);
            const float t = fm_clampf((a_ * 1.2f - (float)(h >> 24) * (1.0f / 256.0f)) * 5.0f, 0.0f, 1.0f);
            dab(px, y0, rows, cx + ex, cy + ey, DOT_SMALL, rgb_((h & 256u ? 0.42f : 0.24f) * s[0], (h & 256u ? 0.24f : 0.30f) * s[1], 0.52f * s[2]), (uint32_t)(int32_t)(32.0f * t));
        }
    for (k = 0; k < n; k++) {                        /* its own dots, as a sunflower's seeds are */
        const float rr = fm_sqrtf(((float)k + 0.5f) / (float)n), dx = x * rr, dy = y * rr, py = cy + dy * r;
        const uint32_t h = dot_id(k, (int32_t)q->hue + 300);
        float l, band, in, t, R, G, B;
        const float x1 = x * -0.737369f - y * 0.675490f;
        y = x * 0.675490f + y * -0.737369f;
        x = x1;
        if (py < (float)y0 - 2.0f || py > (float)(y0 + rows) + 2.0f)
            continue;
        t = fm_clampf((a_ * 1.2f - (float)(h >> 24) * (1.0f / 256.0f)) * 5.0f, 0.0f, 1.0f);
        if (t <= 0.03f)
            continue;
        in = shell_at(q, dx, dy, co, si, &l, &band);
        if (in <= 0.4f)
            continue;
        {
            const float *f = DSAND[h >> 8 & 7u], m = 0.55f * lit;
            if (q->kind == SH_GLASS) {
                l = dx + (H_.over ? -dy : dy) < -0.55f ? 1.25f : l * (0.80f + 0.25f * rr);          /* (light goes through it, and out at the rim) */
                R = 0.20f * l * l;
                G = 0.86f * l;
                B = 0.62f * l;
            } else if (q->kind == SH_STAR) {         /* (red, or purple) */
                const float *z = STAR[q->hue & 1u], w = 1.0f - band;
                R = l * (z[0] + (1.0f - z[0]) * w);
                G = l * (z[1] + (0.8f - z[1]) * w);
                B = l * (z[2] + (0.6f - z[2]) * w);
            } else {
                R = l * ((float)c[0] + ((float)c[3] - (float)c[0]) * band) * (1.0f / 255.0f);
                G = l * ((float)c[1] + ((float)c[4] - (float)c[1]) * band) * (1.0f / 255.0f);
                B = l * ((float)c[2] + ((float)c[5] - (float)c[2]) * band) * (1.0f / 255.0f);
            }
            dab(px, y0, rows, cx + dx * r, py, DOT_SMALL, rgb_(R * s[0] + f[0] * m, G * s[1] + f[1] * m, B * s[2] + f[2] * m), (uint32_t)(int32_t)(32.0f * t));
        }
    }
}
static void step_draw(uint16_t *px, int32_t y0, int32_t rows, const step_t_ *q)          /* a foot has been here: a heel, a ball, toes, a dot for each */
{
    static const float AT[14][2] = {{-9.4f, 0.0f}, {-7.6f, -1.9f}, {-7.6f, 1.9f}, {-5.4f, 0.2f}, {-2.6f, 1.6f}, {0.2f, 1.8f}, {2.8f, -1.6f}, {3.2f, 1.6f}, {5.4f, -3.2f}, {5.6f, 0.2f}, {10.2f, -3.8f}, {10.6f, -0.9f}, {9.6f, 1.5f}, {8.0f, 3.6f}};
    const float cx = q->x - H_.x, cy = q->y, *s = H_.sun;
    uint32_t i;
    if (cy < (float)y0 - 14.0f || cy > (float)(y0 + rows) + 14.0f || cx < -20.0f || cx > (float)W + 20.0f)
        return;
    for (i = 0; i < 14u; i++) {
        const uint32_t h = dot_id((int32_t)i, (int32_t)q->x);
        const float t = fm_clampf((q->g * 1.3f - (float)(h >> 24) * (1.0f / 256.0f)) * 4.0f, 0.0f, 1.0f);
        dab(px, y0, rows, cx + 0.78f * AT[i][0] * q->dir, cy + 0.86f * AT[i][1] * (q->side ? 1.0f : -1.0f), i < 4u || (i > 5u && i < 10u) ? DOT_ROUND : DOT_SMALL, rgb_((h & 256u ? 0.50f : 0.34f) * s[0], (h & 256u ? 0.30f : 0.34f) * s[1], (h & 512u ? 0.62f : 0.50f) * s[2]), (uint32_t)(int32_t)(23.0f * t));
    }
}
#define DX_ 5                                        /* how far apart they are: across (the sea's are longer: 6), and down */
#define DY_ 4
static OWN_FN void shore_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const float *s = H_.sun, x0 = H_.x;
    const uint32_t sand_ = rgb_(0.74f * s[0], 0.60f * s[1], 0.50f * s[2]), wet_ = rgb_(0.54f * s[0], 0.44f * s[1], 0.52f * s[2]), sea_ = rgb_(0.06f * s[0], 0.36f * s[1], 0.52f * s[2]), far_ = rgb_(0.05f * s[0], 0.20f * s[1], 0.44f * s[2]);
    const int32_t c0 = (int32_t)fm_floorf(x0) / DX_ - 1, c1 = c0 + W / DX_ + 3, d0 = (int32_t)fm_floorf(x0) / 6 - 1, d1 = d0 + W / 6 + 3;
    int32_t x, y, i, j;
    uint32_t k;
    if (H_.over)
        y0 = W - y0 - rows;
    for (x = 0; x < W; x += 2) {                     /* what is under them all: hardly seen */
        const uint32_t q = (uint32_t)((x + (int32_t)fm_floorf(x0)) >> 1) & (HC - 1u);
        const int32_t e = clamp_((int32_t)H_.edge[q] - y0, 0, rows), w = clamp_((int32_t)H_.reach[q] - y0, e, rows), f = clamp_((int32_t)H_.edge[q] - 70 - y0, 0, e);
        uint32_t *o = (uint32_t *)(void *)(px + x);
        for (y = 0; y < f; y++, o += W / 2)
            *o = far_ | far_ << 16;
        for (; y < e; y++, o += W / 2)
            *o = sea_ | sea_ << 16;
        for (; y < w; y++, o += W / 2)
            *o = wet_ | wet_ << 16;
        for (; y < rows; y++, o += W / 2)
            *o = sand_ | sand_ << 16;
    }
    for (j = (y0 - 5) / DY_; j <= (y0 + rows + 4) / DY_; j++)          /* the sand's */
        for (i = c0; i < c1; i++) {
            const uint32_t h = dot_id(i, j + 500);
            const float wx = (float)(i * DX_) + (j & 1 ? 2.5f : 0.0f) + (float)(h & 15u) * 0.16f, sy = (float)(j * DY_) + (float)(h >> 4 & 15u) * 0.16f, sx = wx - x0;
            const uint32_t q = (uint32_t)((int32_t)wx >> 1) & (HC - 1u);
            if (sx < -3.0f || sx > (float)W + 3.0f || sy < (float)y0 - 3.0f || sy > (float)(y0 + rows) + 3.0f || sy < H_.edge[q] - 4.0f)
                continue;
            dab(px, y0, rows, sx, sy, h & 0x6000u ? DOT_LARGE : DOT_ROUND, shore_at(q, sx, sy, (int32_t)wx, h), 32u);
        }
    for (i = 0; i < (int32_t)HF; i++)
        if (H_.ft[i].on)
            step_draw(px, y0, rows, &H_.ft[i]);
    for (k = 0; k < HN; k++)
        if (H_.sh[k].on)
            shell_draw(px, y0, rows, &H_.sh[k]);
    for (i = d0; i < d1; i++) {                      /* the sea's: so far back from its edge */
        for (j = 0; j < 2; j++) {
            const float at = (float)(i * 6) + (j ? 3.0f : 0.0f), e = H_.edge[(uint32_t)((int32_t)at >> 1) & (HC - 1u)];
            int32_t n = (int32_t)((e - (float)(y0 + rows) - 6.0f) * (1.0f / (2.0f * DY_))) - 1;
            for (n = n < 0 ? 0 : n; ; n++) {
                const uint32_t h = dot_id(i, n * 2 + j + 9000);
                const float wx = at + (float)(h & 15u) * 0.18f, v = (float)((n * 2 + j) * DY_) + (float)(h >> 4 & 15u) * 0.16f, sy = e - v, sx = wx - x0;
                if (sy < (float)y0 - 7.0f)
                    break;
                if (sx < -4.0f || sx > (float)W + 4.0f || sy < (float)y0 - 3.0f || sy > (float)(y0 + rows) + 3.0f)
                    continue;
                dab(px, y0, rows, sx, sy, v < 9.0f ? DOT_LARGE : h & 0x6000u ? DOT_DAB : DOT_LARGE, shore_at((uint32_t)((int32_t)wx >> 1) & (HC - 1u), sx, sy, (int32_t)wx, h), 32u);
            }
        }
    }
    if (H_.over)                                     /* (the last row first) */
        for (i = 0, j = rows - 1; i < j; i++, j--) {
            uint32_t *a = (uint32_t *)(void *)(px + i * W), *b = (uint32_t *)(void *)(px + j * W);
            for (x = 0; x < W / 2; x++) {
                const uint32_t t = a[x];
                a[x] = b[x];
                b[x] = t;
            }
        }
    for (k = 0; k < (uint32_t)(rows * W) / 2u; k++) {
        uint32_t *o = (uint32_t *)(void *)px + k;
        *o = (*o >> 8 & 0x00FF00FFu) | (*o & 0x00FF00FFu) << 8;
    }
}
#undef H_
