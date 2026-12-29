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
static void era_on(int32_t x, int32_t y, int32_t d)            /* the far end of the plan has come to here, going that way */
{
    int32_t i, j;
    const uint32_t home = K.world == W_HOUSE;
    if (F.ring ? !F.era_n : F.era != home) {
        F.era = F.ring ? F.era ^ 1u : home;
        F.era_n = 6u + (rnd() >> 9) % 4u;
        if ((x ^ y) & 1)                             /* (through a doorway, if one can be here) */
            M.maze.sill[((uint32_t)y & (MZ - 1u)) * MZ + ((uint32_t)x & (MZ - 1u))] = d & 1 ? (AT(x - 1, y) && AT(x + 1, y) ? 1u : 0u) : (AT(x, y - 1) && AT(x, y + 1) ? 2u : 0u);
    }
    F.era_n -= F.era_n != 0u;
    for (j = -1; j <= 1; j++)
        for (i = -1; i <= 1; i++)
            if (i * DX[d] + j * DY[d] >= 0)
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
static const uint16_t OAK[NMADE][3] = {{150, 96, 62}, {118, 74, 48}, {212, 142, 92}, {58, 36, 26}, {216, 198, 166}, {66, 47, 36}};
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
static void old_walls(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t x;
    for (x = 0; x < W; x += 2) {                     /* (every other column: what is between is between, so its edges are soft) */
        const col_t *o = &M.maze.col[x];
        const int32_t half = o->half, top = 120 - half, tall = 2 * half;
        run_t run[24];
        uint32_t n, i;
        int32_t y, from;
        float keep_, grain;
        if (!F.oldu[x] || top >= y0 + rows || 120 + half <= y0)
            continue;
        n = old_runs(run, (float)(F.oldu[x] - 1u) * (1.0f / 254.0f), F.oldw[x]);
        keep_ = fm_clampf(1.25f - 0.13f * M.maze.z[x], 0.25f, 1.0f) * fm_clampf(1.25f * K.blur - 0.10f, 0.12f, 1.0f) * fm_clampf(0.30f + 0.62f * M.maze.z[x], 0.0f, 1.0f);    /* and while we turn: it goes by fast */            /* (far off, only its colour) */
        grain = 0.90f + 0.20f * (float)((F.oldu[x] * 37u ^ F.oldw[x] * 11u) & 15u) * (1.0f / 15.0f);
        from = top;
        for (i = 0; i < n; i++) {
            const int32_t to = i + 1u == n ? 120 + half : top + (tall * run[i].to >> 8), a = from < y0 ? y0 : from, b = to > y0 + rows ? y0 + rows : to;
            const uint16_t *m = OAK[run[i].of];
            const float flat_ = run[i].to <= 94u ? 200.0f : 118.0f, gr = run[i].of == M_PLASTER ? 1.0f : grain;
            uint32_t r, g, l;
            uint16_t *p;
            from = to;
            if (a >= b)
                continue;
            r = (uint32_t)(int32_t)((flat_ + ((float)m[0] - flat_) * keep_) * gr * (1.0f / 6.9f));
            g = (uint32_t)(int32_t)((flat_ * 0.80f + ((float)m[1] - flat_ * 0.80f) * keep_) * gr * (1.0f / 6.9f));
            l = (uint32_t)(int32_t)((flat_ * 0.64f + ((float)m[2] - flat_ * 0.64f) * keep_) * gr * (1.0f / 6.9f));
            r = r > 40u ? 40u : r;
            for (p = px + (a - y0) * W + x, y = a; y < b; y++, p += W) {
                const uint32_t c = *p, rr = (c >> 11) * r >> 5;
                *p = (uint16_t)((rr > 31u ? 31u : rr) << 11 | ((c >> 5 & 63u) * (g > 32u ? 32u : g) >> 5) << 5 | ((c & 31u) * (l > 32u ? 32u : l) >> 5));
            }
        }
    }
}
/* candles, on an iron ring let down on a chain: where the office has its strip lights */
static void candles(float c, float s, float foc, float dark)
{
    int32_t i, j;
    uint32_t k;
    M.maze.ncandle = 0u;
    for (j = -5; j <= 5; j++)
        for (i = -5; i <= 5; i++) {
            const int32_t bx = (int32_t)K.mx + i, by = (int32_t)K.my + j;
            const float dx = (float)bx + 0.5f - K.mx, dy = (float)by + 0.5f - K.my, z = dx * c + dy * s, l = dy * c - dx * s;
            uint32_t on;
            if (!(bx & by & 1) || !OLD(bx, by) || z < 0.35f || fm_fabsf(l) > z * 1.1f + 0.3f || z > 6.0f)
                continue;
            on = M.maze.panel[(uint32_t)(by >> 1 & (MZ / 2 - 1)) * (MZ / 2) + (uint32_t)(bx >> 1 & (MZ / 2 - 1))];
            for (k = 0; k < 14u && M.maze.ncandle < NCANDLE; k++) {
                const float a = (float)k * (1.0f / 14.0f) + 0.03f, ax = dx + 0.155f * cosine(a), ay = dy + 0.155f * sine(a), az = ax * c + ay * s, w = foc / fm_maxf(az, 0.2f), x = 120.0f + (ay * c - ax * s) * w, h = 0.300f;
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
