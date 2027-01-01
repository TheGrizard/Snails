/* SPDX-License-Identifier: MPL-2.0 */
/* The maze's other self (part of look.c): an old house. (The owner's: "it could be like a Tudor house with wood panelling etc and stuffed animals suits of armor and antique furniture"; "how
 * about a house that changes from Tudor to" the empty office it was.) Two pictures, MAZE and MANSION, and one place: every block of it is
 * the one or the other. Mostly all of it is what was chosen. But where the way goes round and round, the rooms it comes back to are, through a doorway, what they weren't */
#define OLD(x, y) (M.maze.old[(uint32_t)(y) & (MZ - 1u)] >> ((uint32_t)(x) & (MZ - 1u)) & 1u)
static void era_set(int32_t x, int32_t y, uint32_t old)
{
    uint32_t *r = &M.maze.old[(uint32_t)y & (MZ - 1u)];
    *r = (*r & ~(1u << ((uint32_t)x & (MZ - 1u)))) | old << ((uint32_t)x & (MZ - 1u));
}
/* can that block be seen from here, or soon, whichever way one looks? (Its middle, and near its corners.) The way ahead folds back on itself: what is at the far end of it may be right beside us, and a room
 * that was an office turned to oak before our eyes */
static COLD_FN int in_sight(int32_t x, int32_t y)
{
    uint32_t k, e;
    for (e = 0; e < 2u; e++) {                       /* from where we are, and from where we shall be in a moment */
        const float mx = e ? (float)(K.bx + DX[K.dout]) + 0.5f : K.mx, my = e ? (float)(K.by + DY[K.dout]) + 0.5f : K.my;
        for (k = 0; k < 5u; k++) {
            const float dx = round_((float)x + 0.5f + (k ? (k & 1u ? 0.52f : -0.52f) : 0.0f) - mx), dy = round_((float)y + 0.5f + (k ? (k & 2u ? 0.52f : -0.52f) : 0.0f) - my), r = fm_maxf(fm_fabsf(dx), fm_fabsf(dy));
            const int32_t n = (int32_t)(r * 6.0f) + 1;
            int32_t i;
            if (r < 1.6f)
                return 1;
            for (i = 1; i < n; i++) {
                const float t = (float)i / (float)n;
                const int32_t ix = (int32_t)fm_floorf(mx + dx * t), iy = (int32_t)fm_floorf(my + dy * t);
                if (AT(ix, iy) && !(((ix - x) & (int32_t)(MZ - 1u)) == 0 && ((iy - y) & (int32_t)(MZ - 1u)) == 0))
                    break;
            }
            if (i >= n)
                return 1;
        }
    }
    return 0;
}
static void era_on(int32_t x, int32_t y, int32_t d)            /* the far end of the plan has come to here, going that way */
{
    int32_t i, j;
    const uint32_t home = K.world == W_HOUSE;
    const uint32_t round_ = F.era_d != (uint32_t)d;    /* (just past a corner: what is here can't be seen from before it) */
    F.era_d = (uint32_t)d;
    if ((F.ring ? !F.era_n : F.era != home && round_) && !in_sight(x, y)) {
        F.era = F.ring ? F.era ^ 1u : home;
        F.era_n = 6u + (rnd() >> 9) % 4u;
        if ((x ^ y) & 1)                             /* (through a doorway, if one can be here) */
            M.maze.sill[((uint32_t)y & (MZ - 1u)) * MZ + ((uint32_t)x & (MZ - 1u))] = d & 1 ? (AT(x - 1, y) && AT(x + 1, y) ? 1u : 0u) : (AT(x, y - 1) && AT(x, y + 1) ? 2u : 0u);
    }
    F.era_n -= F.era_n != 0u;
    for (j = -1; j <= 1; j++)
        for (i = -1; i <= 1; i++)
            if (i * DX[d] + j * DY[d] >= 0 && OLD(x + i, y + j) != F.era && !in_sight(x + i, y + j))
                era_set(x + i, y + j, F.era);
}
static void era_born(void)
{
    uint32_t j;
    F.era = K.world == W_HOUSE;
    F.era_n = 0u;
    for (j = 0; j < MZ; j++)
        M.maze.old[j] = F.era ? 0xFFFFFFFFu : 0u;
}
/* what a column of old wall is made of: from the ceiling down, each to so far below it (1/256 of the wall's height), and how much of the light each gives back, of 256 */
enum { M_OAK, M_DEEP, M_LIT, M_DARK, M_PLASTER, M_BEAM, NMADE };
static const uint16_t OAK[NMADE][3] = {{158, 100, 62}, {124, 76, 46}, {226, 150, 94}, {60, 37, 26}, {232, 210, 170}, {68, 48, 35}};
typedef struct { uint8_t to, of; } run_t;
static uint32_t old_runs(run_t *o, float u, uint32_t which)
{
    /* four panels to a block, two high; over them a moulding; then plaster between posts, and here and there a brace */
    static const uint8_t EDGE[3][2] = {{114, 163}, {171, 236}, {0, 0}};
    const float p = u * 4.0f, f = p - (float)(int32_t)p, q = u * 2.0f, g = q - (float)(int32_t)q;
    const uint32_t post = u < 0.045f || u > 0.955f || fm_fabsf(g - 0.5f) > 0.47f, at = (uint32_t)(int32_t)q & 1u;
    const uint32_t brace = (which >> (2u + at)) & 1u;
    uint32_t n = 0, i;
#define RUN_(to_, of_) do { const int32_t t_ = (int32_t)(to_); if (t_ > (n ? (int32_t)o[n - 1u].to : 0)) { o[n].to = (uint8_t)(t_ > 255 ? 255 : t_); o[n++].of = (uint8_t)(of_); } } while (0)
    RUN_(13, M_BEAM);
    if (post)
        RUN_(94, M_BEAM);
    else {
        if (brace) {                                 /* bent, as they were: from the foot of one post to the head of the next */
            const float a = which & 16u ? g : 1.0f - g, h = 13.0f + 81.0f * (1.0f - a * a * 0.75f - 0.25f * a);
            RUN_(fm_maxf(13.0f, h - 6.5f), M_PLASTER);
            RUN_(fm_minf(94.0f, h + 6.5f), M_BEAM);
        }
        RUN_(94, M_PLASTER);
    }
    RUN_(97, M_LIT);
    RUN_(102, M_OAK);
    RUN_(104, M_DARK);
    for (i = 0; i < 2u; i++) {
        RUN_(EDGE[i][0], M_OAK);
        if (f > 0.13f && f < 0.87f) {
            if (f < 0.20f)
                RUN_(EDGE[i][1], M_DARK);            /* (its light comes from one side) */
            else if (f > 0.80f)
                RUN_(EDGE[i][1], M_LIT);
            else {
                RUN_(EDGE[i][0] + 4, M_DARK);
                RUN_(EDGE[i][1] - 4, M_DEEP);
                RUN_(EDGE[i][1], M_LIT);
            }
        } else
            RUN_(EDGE[i][1], M_OAK);
    }
    RUN_(242, M_OAK);
    RUN_(244, M_LIT);
    RUN_(255, M_DEEP);
#undef RUN_
    return n;
}
static inline uint32_t made_of(uint32_t c, uint32_t r, uint32_t g, uint32_t b)       /* a colour, and what gives back so much of each, of 32 */
{
    return ((c >> 11) * r >> 5) << 11 | ((c >> 5 & 63u) * g >> 5) << 5 | ((c & 31u) * b >> 5);
}
/* what is left of them far off, or going by fast: only their colour. Above the moulding, and below it */
static const uint8_t PLAIN[2][3] = {{182, 162, 128}, {122, 78, 50}};
static void old_walls(uint16_t *px, int32_t y0, int32_t rows)
{
    run_t run[24];
    uint32_t n = 0u, was = 0xFFFFFFFFu, made = 0xFFFFFFFFu, fac[NMADE][3];
    int32_t x;
    for (x = 0; x < W; x += 2) {                     /* (every other column: what is between is between, so its edges are soft) */
        const col_t *o = &M.maze.col[x];
        const int32_t half = o->half, top = 120 - half, tall = 2 * half, z = (int32_t)(M.maze.z[x] * 64.0f);
        const uint32_t u = F.oldu[x], w = F.oldw[x], brace = w >> (2u + (u > 127u)) & 1u, f = ((u - 1u) * 4u) & 255u;
        uint32_t i, k, kind;
        int32_t keep_, from;
        if (!u || top >= y0 + rows || 120 + half <= y0)
            continue;
        /* the same as the column before, mostly: worked out only where it isn't (where there is a brace it never is) */
        kind = f <= 33u || f >= 221u ? 0u : f < 51u ? 1u : f > 203u ? 2u : 3u;
        if (brace || u < 14u || u > 242u || (u > 60u && u < 68u) || (u > 188u && u < 196u) || (u > 121u && u < 134u) || f < 3u || (f > 29u && f < 37u) || (f > 47u && f < 55u) || (f > 199u && f < 207u) || (f > 217u && f < 225u))
            kind = 8u + kind + (u << 8);             /* (near where it changes, or across a brace: by itself) */
        if (kind != was)
            n = old_runs(run, (float)(u - 1u) * (1.0f / 254.0f), w);
        was = kind;
        /* far off, and right beside us, and a little while we turn (it goes by fast): fainter */
        keep_ = clamp_(80 - (z >> 3), 16, 64) * clamp_(35 + (z >> 1), 0, 64) >> 6;
        keep_ = keep_ * (int32_t)(64.0f * fm_clampf(1.1f * K.blur + 0.15f, 0.50f, 1.0f)) >> 8;
        k = (uint32_t)keep_ << 4 | (((u * 37u ^ w * 11u) & 15u) >> 1);
        if (k != made) {                             /* what each of its woods gives back here, of 32: a grain across it, plaster without */
            made = k;
            for (i = 0; i < NMADE; i++) {
                const uint8_t *q = PLAIN[i != M_PLASTER && i != M_BEAM];
                const uint32_t by = i == M_PLASTER ? 256u : 230u + (k & 7u) * 7u / 2u;
                for (k = 0; k < 3u; k++)
                    fac[i][k] = ((uint32_t)(q[k] * (16 - keep_) + OAK[i][k] * keep_) >> 4) * by >> 11;
                k = made;
            }
        }
        from = top;
        for (i = 0; i < n; i++) {
            const int32_t at = i + 1u == n ? (120 + half) << 8 : (top << 8) + tall * run[i].to, to = at >> 8, a = from < y0 ? y0 : from, b = to > y0 + rows ? y0 + rows : to;
            const uint32_t r = fac[run[i].of][0], g = fac[run[i].of][1], l = fac[run[i].of][2];
            uint16_t *p;
            int32_t y;
            if (from >= y0 + rows)
                break;
            from = to;
            if (a < b)
                for (p = px + (a - y0) * W + x, y = b - a; y; y--, p += W) {
                    const uint32_t c = *p;
                    *p = (uint16_t)(((c >> 11) * r >> 5) << 11 | ((c >> 5 & 63u) * g >> 5) << 5 | ((c & 31u) * l >> 5));
                }
            if (brace && i + 1u < n && to >= y0 && to < y0 + rows && (run[i].of == M_BEAM || run[i + 1u].of == M_BEAM)) {            /* (where it slants: the dot this ends in is partly this, partly the next) */
                const uint32_t t = (uint32_t)at & 255u, *q = fac[run[i + 1u].of], *m = fac[run[i].of];
                const uint32_t c = *(p = px + (to - y0) * W + x);
                *p = (uint16_t)(((c >> 11) * (m[0] * t + q[0] * (256u - t)) >> 13) << 11 | ((c >> 5 & 63u) * (m[1] * t + q[1] * (256u - t)) >> 13) << 5 | ((c & 31u) * (m[2] * t + q[2] * (256u - t)) >> 13));
                from = to + 1;
            }
        }
    }
}
/* candles, on an iron ring let down on a chain: where the office has its strip lights */
static void candles(float c, float s, float foc, float dark)
{
    float at[14][2];
    int32_t i, j;
    uint32_t k;
    M.maze.ncandle = 0u;
    for (k = 0; k < 14u; k++) {
        at[k][0] = 0.155f * cosine((float)k * (1.0f / 14.0f) + 0.03f);
        at[k][1] = 0.155f * sine((float)k * (1.0f / 14.0f) + 0.03f);
    }
    for (j = -5; j <= 5; j++)
        for (i = -5; i <= 5; i++) {
            const int32_t bx = (int32_t)K.mx + i, by = (int32_t)K.my + j;
            float dx, dy, z, l;
            uint32_t on;
            if (!(bx & by & 1) || !OLD(bx, by))
                continue;
            dx = (float)bx + 0.5f - K.mx;
            dy = (float)by + 0.5f - K.my;
            z = dx * c + dy * s;
            l = dy * c - dx * s;
            if (z < 0.35f || fm_fabsf(l) > z * 1.1f + 0.3f || z > 6.0f)
                continue;
            on = M.maze.panel[(uint32_t)(by >> 1 & (MZ / 2 - 1)) * (MZ / 2) + (uint32_t)(bx >> 1 & (MZ / 2 - 1))];
            for (k = 0; k < 14u && M.maze.ncandle < NCANDLE; k++) {
                const float ax = dx + at[k][0], ay = dy + at[k][1], az = ax * c + ay * s, w = foc / fm_maxf(az, 0.2f), x = 120.0f + (ay * c - ax * s) * w, h = 0.300f;
                const int32_t ix = (int32_t)x;
                candle_t *q = &M.maze.candle[M.maze.ncandle];
                if (az < 0.25f || ix < 0 || ix >= W || M.maze.z[ix] < az || (M.maze.col[ix].doors && over(ix, (int32_t)(119.5f - h * w), az)))
                    continue;
                q->x = (int16_t)(int32_t)(x * 8.0f);
                q->y = (int16_t)(int32_t)((119.5f - h * w) * 8.0f);
                q->r = (uint8_t)(int32_t)fm_minf(24.0f, w * 0.08f + 4.0f);
                q->lit = (uint8_t)(k & 1u || !on ? 0 : (int32_t)(255.0f * dark * fm_clampf(1.2f - 0.15f * az, 0.0f, 1.0f) * fm_clampf(1.1f * az - 0.35f, 0.0f, 1.0f) * (0.90f + 0.10f * sine(K.t * (0.31f + 0.05f * (float)k) + (float)(k * 5u + (uint32_t)bx * 3u) * 0.13f))));
                M.maze.ncandle++;
            }
        }
}
static void candle_band(uint16_t *px, int32_t y0, int32_t rows)
{
    uint32_t i;
    for (i = 0; i < M.maze.ncandle; i++) {
        const candle_t *q = &M.maze.candle[i];
        const float cx = (float)q->x * 0.125f, iron = (float)q->y * 0.125f, r = (float)q->r * 0.125f, cy = q->lit ? iron - 2.6f * r : iron, rx = q->lit ? 3.0f * r : 1.6f * r + 0.6f, ry = q->lit ? 3.6f * r : 0.55f * r + 0.6f;
        const int32_t xa = clamp_((int32_t)(cx - rx), 0, W), xb = clamp_((int32_t)(cx + rx) + 1, 0, W), ya = clamp_((int32_t)(cy - ry), y0, y0 + rows), yb = clamp_((int32_t)fm_maxf(cy + ry, iron + 1.0f) + 1, y0, y0 + rows);
        int32_t x, y;
        for (y = ya; y < yb; y++)
            for (x = xa; x < xb; x++) {
                const float dx = ((float)x + 0.5f - cx) / rx, dy = ((float)y + 0.5f - cy) / ry, e = 1.0f - dx * dx - dy * dy;
                uint16_t *p = &px[(y - y0) * W + x];
                if (q->lit && fm_fabsf((float)x + 0.5f - cx) < 0.42f * r && (float)y > cy + 0.6f * r && (float)y < iron)          /* the wax of it */
                    *p = (uint16_t)mix565(*p, 0xBD0Fu, (uint32_t)q->lit >> 3);
                if (e <= 0.0f)
                    continue;
                if (!q->lit)
                    *p = (uint16_t)mix565(*p, 0u, (uint32_t)(int32_t)(27.0f * fm_minf(1.0f, e * 2.0f)));
                else {
                    const float in = fm_maxf(0.0f, 1.0f - dx * dx * 22.0f - (dy < 0.0f ? 7.0f : 16.0f) * dy * dy);
                    *p = (uint16_t)mix565(*p, in > 0.25f ? 0xFF75u : 0xFC60u, (uint32_t)(int32_t)((in > 0.25f ? 31.0f : 8.0f * e * e) * (float)q->lit * (1.0f / 255.0f)));
                }
            }
    }
}
