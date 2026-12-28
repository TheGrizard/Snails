/* SPDX-License-Identifier: MPL-2.0 */
/* TILES (part of look.c): triangles that fold over into one another, at three sizes, and what they are to each other is what is seen. The rule, and why it does
 * what it does, is in grid.h: the sound keeps the tiles, and this only draws them.
 *
 * Nothing changes colour here: colours move. A tile folds out over its sides, so at each moment of a turn what came in from a neighbour has got so far from the side
 * they share, and where two of them have met, their sum. Drawn a row at a time, as places along it where the colour turns into another; the dot it does so in is
 * part of each, so its edges are clean without any being drawn. Flat: no lines, no light */
#define T_ M.tiles
#define NPAPER 10u
/* none, A, B, C (A and B make it). Of a like lightness, so that nothing blinks */
static const uint8_t PAPER[NPAPER][12] = {
    {248, 222, 178, 244, 112, 88, 38, 168, 164, 250, 178, 62},       /* cream, coral, sea, marigold */
    {58, 84, 142, 250, 134, 110, 72, 186, 176, 252, 206, 120},       /* dusk, peach, mint, honey */
    {255, 200, 176, 232, 92, 124, 92, 140, 220, 252, 170, 80},       /* shell, raspberry, cornflower, apricot */
    {38, 122, 128, 250, 178, 92, 244, 118, 118, 156, 214, 170},      /* lagoon, melon, salmon, leaf */
    {226, 236, 214, 104, 180, 142, 250, 150, 104, 246, 208, 98},     /* milk, sage, clementine, primrose */
    {106, 80, 148, 242, 122, 150, 250, 186, 104, 118, 182, 214},      /* plum, rose, papaya, sky */
    {252, 214, 112, 240, 128, 72, 74, 174, 190, 232, 104, 134},      /* sun, orange, pool, fuchsia */
    {38, 102, 114, 116, 200, 178, 250, 146, 130, 250, 214, 140},       /* petrol, aqua, flamingo, sand */
    {240, 180, 188, 116, 122, 206, 250, 142, 96, 128, 200, 186},     /* blossom, iris, mango, jade */
    {150, 206, 214, 246, 136, 120, 252, 200, 108, 92, 146, 196},     /* morning, coral, lemon, denim */
};
static void tiles_born(void)
{
    uint32_t i;
    T_.pal = (rnd() >> 9) % NPAPER;
    T_.to = (T_.pal + 1u + (rnd() >> 9) % (NPAPER - 1u)) % NPAPER;
    T_.f = 0.0f;
    T_.hold = 24.0f;
    T_.px = unit();
    T_.py = unit();
    for (i = 0; i < NLIT; i++) {
        T_.age[i] = 9.0f;
        T_.seen[i] = 255u;
    }
}
static void tiles(const view_t *v, float dt)
{
    uint32_t i, k;
    float f, way;
    snail_grid(&T_.g, &way);
    T_.p[0] = smooth_(fm_clampf(way * 1.12f, 0.0f, 1.0f));
    T_.p[1] = smooth_(fm_clampf(((float)(T_.g.turns & 1u) + way) * 0.5f * 1.06f, 0.0f, 1.0f));
    T_.p[2] = smooth_(((float)(T_.g.turns & 3u) + way) * 0.25f);
    T_.way = way;
    /* the colours: half a minute as they are, a quarter of one becoming others */
    T_.hold -= dt * v->pace;
    if (T_.hold <= 0.0f) {
        T_.f += dt * v->pace * (1.0f / 14.0f);
        if (T_.f >= 1.0f) {
            T_.pal = T_.to;
            T_.to = (T_.pal + 1u + (rnd() >> 9) % (NPAPER - 1u)) % NPAPER;
            T_.f = 0.0f;
            T_.hold = 20.0f + (float)(rnd() >> 28);
        }
    }
    f = smooth_(T_.f);
    for (i = 0; i < 5u; i++) {
        float c[3], l = fm_minf(1.0f, K.lit * 1.06f) * (0.90f + 0.10f * K.tide);
        for (k = 0; k < 3u; k++)
            c[k] = (i < 4u ? (float)PAPER[T_.pal][i * 3u + k] * (1.0f - f) + (float)PAPER[T_.to][i * 3u + k] * f : 255.0f) * l;
        T_.lut[i] = (uint16_t)((uint32_t)(int32_t)(c[0] * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(c[1] * (63.0f / 255.0f) + 0.5f) << 5 | (uint32_t)(int32_t)(c[2] * (31.0f / 255.0f) + 0.5f));
    }
    /* it all drifts, a little way, and back */
    T_.px += dt * 0.0061f;
    T_.py += dt * 0.0043f;
    T_.ox = 34.0f * sine(T_.px);
    T_.oy = 26.0f * sine(T_.py);
    for (i = 0; i < NLIT; i++) {
        T_.age[i] = T_.seen[i] != T_.g.lit[i].n ? 0.0f : T_.age[i] + dt;
        T_.seen[i] = T_.g.lit[i].n;
    }
}
static inline void turns_to(int32_t x, uint32_t v)           /* from here on (24.8), so much more */
{
    int32_t p = x >> 8;
    if (p >= W)
        return;
    if (p < 0) {
        T_.now ^= v;
        return;
    }
    T_.tog[p] = (uint8_t)(T_.tog[p] ^ v);
    T_.part[p] = (uint8_t)(255 - (x & 255));
}
static inline void lies(int32_t a, int32_t b, uint32_t v)
{
    if (v && b > a) {
        turns_to(a, v);
        turns_to(b, v);
    }
}
/* one size of them, along one row: y in dots */
static void tile_line(uint32_t layer, float y)
{
    static const uint8_t SEEDS_AT[3] = {0, 1, 3};
    const uint32_t n = layer == 0u ? TILE_L0 : layer == 1u ? TILE_L1 : TILE_L2, m = n - 1u;
    const uint8_t *c = layer == 0u ? T_.g.fine : layer == 1u ? T_.g.mid : T_.g.big, *r0, *ra, *rb;
    const float side = layer == 0u ? 20.0f : layer == 1u ? 80.0f : 320.0f, yy = (y + T_.oy) / (side * 0.8660254f), fj = fm_floorf(yy), v = yy - fj, p = T_.p[layer];
    const int32_t j = (int32_t)fj, S = (int32_t)(side * 256.0f), P = (int32_t)(p * side * 256.0f), half_v = (int32_t)(v * side * 128.0f), wd = S - 2 * half_v, wu = 2 * half_v;
    const int32_t base = (int32_t)(((float)j * 0.5f * side - T_.ox) * 256.0f);
    int32_t i = -base / S - 2, x = base + i * S, k;
    const uint32_t top = v < p, bottom = 1.0f - v < p;
    r0 = c + ((uint32_t)j & m) * n;
    ra = c + ((uint32_t)(j - 1) & m) * n;
    rb = c + ((uint32_t)(j + 1) & m) * n;
    for (; x < W * 256; i++, x += S) {
        const uint32_t a = (uint32_t)i & m, l = (uint32_t)(i - 1) & m, r = (uint32_t)(i + 1) & m, here = r0[a], own = here & 3u, up_ = here >> 2 & 3u;
        int32_t xl = x + half_v, xr = xl + wd, q = P < wd ? P : wd;
        if (top)
            lies(xl, xr, ra[a] >> 2 & 3u);
        else
            lies(xl + P, xr - P, own);
        lies(xl, xl + q, r0[l] >> 2 & 3u);
        lies(xr - q, xr, up_);
        xl = xr;
        xr = xl + wu;
        q = P < wu ? P : wu;
        if (bottom)
            lies(xl, xr, rb[a] & 3u);
        else
            lies(xl + P, xr - P, up_);
        lies(xl, xl + q, own);
        lies(xr - q, xr, r0[r] & 3u);
    }
    for (k = 0; k < (int32_t)NSEED; k++) {           /* what has been dropped in grows out from its middle */
        const tseed_t *s = &T_.g.seed[k];
        float way, t;
        int32_t at, xl, xr, e;
        if (!s->k || s->layer != layer || s->y != ((uint32_t)j & m))
            continue;
        way = ((float)(T_.g.turns & SEEDS_AT[layer]) + T_.way) / (float)(SEEDS_AT[layer] + 1u);
        t = (float)s->at * (1.0f / 255.0f);
        t = (1.0f - smooth_(fm_clampf((way - t) / (1.0f - t), 0.0f, 1.0f))) * (1.0f / 3.0f);
        if ((s->up ? 1.0f - v : v) < t)
            continue;
        e = (int32_t)(t * side * 256.0f);
        at = -base / S - 2;
        for (at += (int32_t)((uint32_t)(s->x - at) & m); base + at * S < W * 256; at += (int32_t)n) {
            xl = base + at * S + half_v + (s->up ? wd : 0);
            xr = xl + (s->up ? wu : wd);
            lies(xl + e, xr - e, s->k);
        }
    }
}
static void tiles_row(uint16_t *o, float y)
{
    uint32_t now, k;
    int32_t x;
    const uint16_t *lut = T_.lut;
    for (x = 0; x < W / 4; x++)
        ((uint32_t *)(void *)T_.tog)[x] = 0u;
    T_.now = 0u;
    for (k = 0; k < 3u; k++)
        tile_line(k, y);
    now = T_.now & 3u;
    for (x = 0; x < W; x++) {
        uint32_t t = T_.tog[x];
        if (t) {
            uint32_t was = lut[now];
            now ^= t;
            o[x] = (uint16_t)mix565(was, lut[now], (uint32_t)T_.part[x] >> 3);
        } else
            o[x] = lut[now];
    }
    {   /* the ones that sound */
        const float yy = (y + T_.oy) * (1.0f / (20.0f * 0.8660254f)), fj = fm_floorf(yy), v = yy - fj;
        const int32_t j = (int32_t)fj;
        const float base = (float)j * 10.0f - T_.ox;
        for (k = 0; k < NLIT; k++) {
            const tlit_t *l = &T_.g.lit[k];
            float a = T_.age[k], xl, xr;
            int32_t i, t;
            if (a > 2.4f || l->y != ((uint32_t)j & (TILE_L0 - 1u)))
                continue;
            a = (a < 0.16f ? smooth_(a * (1.0f / 0.16f)) : fm_expf(-(a - 0.16f) * 1.9f)) * (float)l->vel * (1.0f / 255.0f);
            t = (int32_t)(a * 25.0f + 0.5f);
            i = (int32_t)(-base * (1.0f / 20.0f)) - 2;
            i += (int32_t)((uint32_t)(l->x - i) & (TILE_L0 - 1u));
            xl = base + 20.0f * (float)i + 10.0f * v + (l->up ? 20.0f * (1.0f - v) : 0.0f);
            xr = xl + 20.0f * (l->up ? v : 1.0f - v);
            if (t > 0)
                for (x = xl < 0.0f ? 0 : (int32_t)(xl + 0.5f); x < W && (float)x + 0.5f < xr; x++)
                    o[x] = (uint16_t)mix565(o[x], lut[4], (uint32_t)t);
        }
    }
}
static void tiles_band(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t y, x;
    for (y = y0; y < y0 + rows; y++, px += W) {
        uint16_t *b = T_.row;
        tiles_row(px, (float)y + 0.25f);             /* (twice, half a dot apart, and what is between: the level edges are as clean as the leaning ones) */
        tiles_row(b, (float)y + 0.75f);
        for (x = 0; x < W; x++) {
            uint32_t p = px[x], q = b[x];
            px[x] = (uint16_t)swap((p & q) + (((p ^ q) & 0xF7DEu) >> 1));
        }
    }
}
#undef T_
