/* SPDX-License-Identifier: MPL-2.0 */
/* TILES (part of look.c): triangles that fold over into one another, at three sizes, and what they are to each other is what is seen. The rule, and why it does
 * what it does, is in grid.h: the sound keeps the tiles, and this only draws them.
 *
 * Nothing changes colour here: colours move. A tile folds out over its sides, so at each moment of a turn what came in from a neighbour has got so far from the side
 * they share, and where two of them have met, their sum. Drawn a row at a time, as places along it where the colour turns into another; the dot it does so in is
 * part of each, so its edges are clean without any being drawn. Flat: no lines, no light */
#define T_ M.tiles
#define NPAPER 24u
/* four colours: none, A, B, C (A and B make it). Any of them may be the ground: they are dealt round. They lie in such an order that each is nothing like the one before it */
static const uint8_t PAPER[NPAPER][12] = {
    {248, 222, 178, 244, 112, 88, 38, 168, 164, 250, 178, 62},       /* cream, coral, sea, marigold */
    {74, 72, 158, 236, 98, 170, 92, 176, 226, 180, 132, 232},        /* indigo, orchid, sky, lilac */
    {196, 220, 92, 62, 150, 92, 250, 232, 150, 240, 146, 60},        /* lime, grass, butter, tangerine */
    {206, 62, 86, 250, 150, 160, 252, 206, 168, 150, 60, 116},       /* cherry, candy, peach, wine */
    {150, 218, 230, 40, 130, 178, 246, 246, 236, 84, 192, 190},      /* ice, ocean, snow, lagoon */
    {214, 132, 66, 120, 84, 66, 244, 196, 120, 176, 76, 58},         /* desert, bark, wheat, brick */
    {106, 80, 148, 242, 122, 150, 250, 186, 104, 118, 182, 214},     /* plum, rose, papaya, sky */
    {40, 142, 116, 246, 220, 96, 236, 112, 110, 150, 220, 180},      /* emerald, canary, melon, mint */
    {250, 176, 200, 240, 90, 120, 255, 226, 206, 120, 110, 200},     /* bubblegum, watermelon, shell, iris */
    {58, 84, 142, 250, 134, 110, 72, 186, 176, 252, 206, 120},       /* dusk, peach, mint, honey */
    {250, 212, 74, 244, 128, 50, 84, 176, 220, 250, 246, 226},       /* sun, orange, pool, milk */
    {128, 60, 130, 70, 160, 150, 238, 130, 90, 210, 180, 220},       /* aubergine, jade, apricot, mauve */
    {176, 206, 170, 90, 130, 100, 236, 214, 170, 206, 140, 110},     /* sage, moss, linen, clay */
    {238, 84, 110, 70, 110, 200, 250, 200, 90, 80, 190, 170},        /* raspberry, cobalt, custard, turquoise */
    {38, 122, 128, 250, 178, 92, 244, 118, 118, 156, 214, 170},      /* lagoon, melon, salmon, leaf */
    {222, 190, 240, 150, 110, 210, 250, 170, 150, 130, 210, 230},    /* lavender, violet, flamingo, powder */
    {244, 156, 60, 200, 60, 90, 250, 226, 160, 90, 120, 170},        /* clementine, ruby, vanilla, slate */
    {60, 110, 80, 190, 210, 110, 240, 170, 180, 120, 170, 130},      /* pine, pear, blossom, fern */
    {255, 200, 176, 232, 92, 124, 92, 140, 220, 252, 170, 80},       /* shell, raspberry, cornflower, apricot */
    {70, 130, 210, 120, 220, 210, 250, 240, 180, 60, 90, 160},       /* azure, aqua, lemon, navy */
    {150, 70, 70, 236, 170, 120, 120, 150, 140, 248, 216, 170},      /* oxblood, sand, eucalyptus, oat */
    {130, 220, 150, 250, 120, 170, 120, 120, 220, 252, 226, 120},    /* spring, pink, periwinkle, primrose */
    {240, 180, 188, 116, 122, 206, 250, 142, 96, 128, 200, 186},     /* blossom, iris, mango, jade */
    {90, 100, 120, 246, 190, 80, 230, 110, 90, 160, 190, 210},       /* storm, amber, ember, mist */
};
static uint8_t paper_at = 255u;                      /* how far down the list REC has got: it goes all the way through before anything comes again */
static uint32_t paper_next(void)                     /* (and which of the four is the ground, in the two bits above) */
{
    paper_at = (uint8_t)(paper_at == 255u ? (rnd() >> 9) % NPAPER : (paper_at + 1u) % NPAPER);
    return paper_at | (rnd() >> 9 & 3u) << 8;
}
static COLD_FN void tiles_born(void)
{
    uint32_t i;
    T_.pal = paper_next();
    T_.to = T_.pal;
    T_.f = 0.0f;
    T_.hold = 100.0f;
    T_.px = unit();
    T_.py = unit();
    for (i = 0; i < NLIT; i++) {
        T_.age[i] = 9.0f;
        T_.seen[i] = 255u;
    }
}
static OWN_FN void tiles(const view_t *v, float dt)
{
    uint32_t i, k;
    float f, way;
    snail_grid(&T_.g, &way);
    T_.p[0] = smooth_(fm_clampf(way * 1.12f, 0.0f, 1.0f));
    T_.p[1] = smooth_(fm_clampf(((float)(T_.g.turns & 1u) + way) * 0.5f * 1.06f, 0.0f, 1.0f));
    T_.p[2] = smooth_(((float)(T_.g.turns & 3u) + way) * 0.25f);
    T_.way = way;
    T_.white = v->sound == SOUND_ADDER ? 20.0f : 13.0f;                /* (another sound may have far more to say) */
    /* the colours are the shell's own, and REC's to change (the owner's); left alone for a minute and a half or so they become others, over a quarter of a minute */
    T_.hold -= dt * v->pace;
    if (T_.hold <= 0.0f) {
        if (T_.f <= 0.0f)
            T_.to = paper_next();
        T_.f += dt * v->pace * (1.0f / 14.0f);
        if (T_.f >= 1.0f) {
            T_.pal = T_.to;
            T_.f = 0.0f;
            T_.hold = 90.0f + (float)(rnd() >> 27);
        }
    }
    f = smooth_(T_.f);
    for (i = 0; i < 5u; i++) {
        const uint8_t *was = PAPER[T_.pal & 255u] + ((i + (T_.pal >> 8)) & 3u) * 3u, *to = PAPER[T_.to & 255u] + ((i + (T_.to >> 8)) & 3u) * 3u;
        float c[3], l = fm_minf(1.0f, K.lit * 1.06f) * (0.90f + 0.10f * K.tide);
        for (k = 0; k < 3u; k++)
            c[k] = (i < 4u ? (float)was[k] * (1.0f - f) + (float)to[k] * f : 255.0f) * l;
        T_.lut[i] = (uint16_t)((uint32_t)(int32_t)(c[0] * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(c[1] * (63.0f / 255.0f) + 0.5f) << 5 | (uint32_t)(int32_t)(c[2] * (31.0f / 255.0f) + 0.5f));
    }
    /* it all drifts, a little way, and back */
    T_.px += dt * 0.0061f;
    T_.py += dt * 0.0043f;
    T_.ox = 34.0f * sine(T_.px);
    T_.oy = 26.0f * sine(T_.py);
    for (i = 0; i < NLIT; i++) {
        const tlit_t *l = &T_.g.lit[i];
        T_.age[i] += dt;
        if (T_.seen[i] == l->n)
            continue;
        T_.seen[i] = l->n;
        for (k = 0; k < NLIT; k++) {                 /* (never one just where another is still bright: a hundred bows a second had it blinking) */
            const uint32_t dx = (uint32_t)(l->x - T_.g.lit[k].x + 2) & (TILE_L0 - 1u), dy = (uint32_t)(l->y - T_.g.lit[k].y + 1) & (TILE_L0 - 1u);
            if (T_.age[k] < 1.1f && dx < 5u && dy < 3u)
                break;
        }
        T_.age[i] = k < NLIT ? 9.0f : 0.0f;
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
            t = (int32_t)(a * T_.white + 0.5f);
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
/* One of them is always black. The others turn, mix and cancel; it doesn't. It is a little bigger than it was */
static void tile_dark(uint16_t *o, float y)
{
    const float n = F.p > 0.72f ? 4.0f : F.p > 0.36f ? 2.0f : 1.0f, t = (y + T_.oy) * (1.0f / (20.0f * 0.8660254f)) - 7.0f;
    const float xl = 20.0f * 1.0f + 70.0f - T_.ox + 10.0f * t, xr = xl + 20.0f * (n - t);
    const uint32_t m = (uint32_t)(int32_t)(32.0f * fm_minf(1.0f, F.tri * 1.2f));
    int32_t x;
    if (t < 0.0f || t >= n || !m)
        return;
    for (x = xl < 0.0f ? 0 : (int32_t)(xl + 0.5f); x < W && (float)x + 0.5f < xr; x++)
        o[x] = (uint16_t)mix565(o[x], 0u, m);
}
static OWN_FN void tiles_band(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t y, x;
    for (y = y0; y < y0 + rows; y++, px += W) {
        uint16_t *b = T_.row;
        tiles_row(px, (float)y + 0.25f);             /* (twice, half a dot apart, and what is between: the level edges are as clean as the leaning ones) */
        tiles_row(b, (float)y + 0.75f);
        if (F.tri > 0.03f) {
            tile_dark(px, (float)y + 0.25f);
            tile_dark(b, (float)y + 0.75f);
        }
        for (x = 0; x < W; x++) {
            uint32_t p = px[x], q = b[x];
            px[x] = (uint16_t)swap((p & q) + (((p ^ q) & 0xF7DEu) >> 1));
        }
    }
}
#undef T_
