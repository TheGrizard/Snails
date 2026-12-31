/* SPDX-License-Identifier: MPL-2.0 */
/* The TILES (part of snail.c; tiles.h draws them, adder.h plays them). (The owner's: "colour patterns that divide and mutate via a logic of mixing and
 * cancelling creating moving micro and macro shapes kind of like triangular tiles so quite flat and have the music synchronised".)
 *
 * The plane is tiled with triangles, at three sizes, one over another. Each has a colour out of four: none, A, B, or C, where A and B make C, B and C make A,
 * and two of the same make none (it is addition without carrying, in two bits: exclusive or). There is one rule: at every turn each triangle folds what it has out
 * over its three sides into the three beside it, and is left with what they folded into it. That is all of it. What it does: a few tiles go to pieces, fill the plane
 * with lace, at half way are seven copies of what they were, go to pieces again, and at the sixteenth turn (the plane goes round, sixteen tiles each way) have all
 * cancelled but for the ones it began with. A note dropped in on the way comes back too, so what comes home isn't quite what left.
 * What is seen is the three sizes added, by the same sum: a large one over small ones changes what they are to each other.
 *
 * It goes by the pulse, whatever is playing: sixteen pulses to a turn of the small ones, twice that for the middle ones, four times for the large */
#define TILE_STEP 16u
static grid_t TT;
static uint32_t g_rng;
static uint32_t grnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }     /* (dice of its own: the sounds that were here before it must stay as they were) */
static const uint8_t TL[3] = {TILE_L0, TILE_L1, TILE_L2};
static uint8_t *tile_row(grid_t *g, uint32_t layer) { return layer ? layer == 1u ? g->mid : g->big : g->fine; }
/* a byte is two tiles: the one that points down (bits 0, 1) and the one that points up beside it on the right (bits 2, 3) */
static COLD_FN void grid_turn(uint32_t layer)
{
    const uint32_t n = TL[layer], m = n - 1u;
    uint8_t *c = tile_row(&TT, layer), was[TILE_L0 * TILE_L0];
    uint32_t i, j, k;
    for (i = 0; i < n * n; i++)
        was[i] = c[i];
    for (j = 0; j < n; j++)
        for (i = 0; i < n; i++) {
            uint32_t here = was[j * n + i], down = (uint32_t)(was[((j - 1u) & m) * n + i] >> 2) ^ (uint32_t)(was[j * n + ((i - 1u) & m)] >> 2) ^ here >> 2,
                     up_ = here ^ was[j * n + ((i + 1u) & m)] ^ was[((j + 1u) & m) * n + i];
            c[j * n + i] = (uint8_t)((down & 3u) | (up_ & 3u) << 2);
        }
    for (k = 0; k < NSEED; k++) {                    /* and what was dropped in since the turn before */
        tseed_t *s = &TT.seed[k];
        if (s->k && s->layer == layer) {
            c[s->y * n + s->x] ^= (uint8_t)(s->k << (s->up ? 2 : 0));
            s->k = 0u;
        }
    }
}
static void grid_seed(uint32_t layer, uint32_t x, uint32_t y, uint32_t up_, uint32_t k, float at)
{
    uint32_t i;
    for (i = 0; i < NSEED; i++)
        if (!TT.seed[i].k) {
            tseed_t *s = &TT.seed[i];
            s->x = (uint8_t)(x & (TL[layer] - 1u));
            s->y = (uint8_t)(y & (TL[layer] - 1u));
            s->up = (uint8_t)up_;
            s->layer = (uint8_t)layer;
            s->at = (uint8_t)(int32_t)(fm_clampf(at, 0.0f, 0.96f) * 255.0f);
            __asm__ volatile("" ::: "memory");
            s->k = (uint8_t)k;
            return;
        }
}
static void grid_born(uint32_t seed)
{
    uint32_t i, k, x, y;
    uint8_t *p = (uint8_t *)&TT;
    for (i = 0; i < sizeof TT; i++)
        p[i] = 0u;
    TT.len = TILE_STEP;
    g_rng = seed * 2246822519u | 1u;
    for (i = 0; i < 6u; i++)
        grnd();
    /* what it begins with: a few small ones near each other, two or three of the middle size, one large */
    x = 3u + (grnd() >> 9) % 7u;
    y = 3u + (grnd() >> 9) % 6u;
    for (i = 0, k = 4u + (grnd() >> 9) % 3u; i < k; i++) {
        uint32_t at = ((y + (grnd() >> 9) % 4u) & 15u) * TILE_L0 + ((x + (grnd() >> 9) % 4u) & 15u);
        TT.fine[at] ^= (uint8_t)((1u + (grnd() >> 9) % 3u) << ((grnd() >> 9 & 1u) * 2u));
    }
    for (i = 0; i < 3u; i++)
        TT.mid[(grnd() >> 9) % (TILE_L1 * TILE_L1)] ^= (uint8_t)((1u + (grnd() >> 9) % 3u) << ((grnd() >> 9 & 1u) * 2u));
    for (i = 0; i < 2u; i++)
        TT.big[(grnd() >> 9) % (TILE_L2 * TILE_L2)] ^= (uint8_t)((1u + (grnd() >> 9) % 3u) << ((grnd() >> 9 & 1u) * 2u));
}
/* at each pulse */
static void grid_pulse(void)
{
    uint32_t i;
    TT.pulse++;
    if (++TT.at < TT.len)
        return;
    TT.at = 0u;
    TT.len = E.beat > (TT.len > TILE_STEP ? 7.8f : 8.3f) ? 2u * TILE_STEP : TILE_STEP;       /* (past 125 beats a minute they take twice as many: the picture has a speed limit, nothing in it may blink) */
    TT.turns++;
    grid_turn(0u);
    if (!(TT.turns & 1u))
        grid_turn(1u);
    if (!(TT.turns & 3u))
        grid_turn(2u);
    /* home again: something about it is changed. It is never let get crowded, nor die out */
    if (!(TT.turns & (TILE_L0 - 1u))) {
        uint32_t many = 0u, some = 0u;
        for (i = 0; i < TILE_L0 * TILE_L0 * 2u; i++) {
            uint32_t v = TT.fine[i >> 1] >> (i & 1u ? 2 : 0) & 3u;
            if (v && (grnd() >> 9) % ++many == 0u)
                some = i;
        }
        if (many > 6u)                               /* (one of them is met by its own colour) */
            grid_seed(0u, (some >> 1) & 15u, some >> 5, some & 1u, (uint32_t)(TT.fine[some >> 1] >> (some & 1u ? 2 : 0)) & 3u, 0.0f);
        if (many < 9u)
            grid_seed(0u, (some >> 1) + (grnd() >> 9) % 5u - 2u, (some >> 5) + (grnd() >> 9) % 3u - 1u, grnd() >> 9 & 1u, 1u + (grnd() >> 9) % 3u, 0.0f);
    }
    if (!(TT.turns & 31u)) {
        for (i = 0; i < TILE_L1 * TILE_L1; i++)
            if (TT.mid[i])
                break;
        if (i == TILE_L1 * TILE_L1 || !(grnd() >> 9 & 3u))
            grid_seed(1u, grnd() >> 9, grnd() >> 17, grnd() >> 9 & 1u, 1u + (grnd() >> 9) % 3u, 0.0f);
    }
}
static float grid_way(void) { return ((float)TT.at + (float)(E.beat_ph >> 8) * (1.0f / 16777216.0f)) / (float)TT.len; }     /* how far this turn has got, 0..1 */
/* a tile sounds: it lightens for a moment */
static void grid_lit(uint32_t x, uint32_t y, uint32_t up_, float vel)
{
    tlit_t *l = &TT.lit[TT.nlit++ % NLIT];
    l->x = (uint8_t)(x & (TILE_L0 - 1u));
    l->y = (uint8_t)(y & (TILE_L0 - 1u));
    l->up = (uint8_t)up_;
    l->vel = (uint8_t)(int32_t)(fm_clampf(vel, 0.0f, 1.0f) * 255.0f);
    l->n = (uint8_t)(l->n + 1u);
}
/* with any other sound, its notes fall on the tiles: across by where, up by how high */
static void grid_note(float x, float y)
{
    int32_t j = 5 - (int32_t)(5.9f * fm_clampf(y, -1.0f, 1.0f)), i = (int32_t)((x * 0.5f + 0.5f) * 11.9f) - (j >> 1);
    uint32_t up_ = grnd() >> 9 & 1u;
    grid_lit((uint32_t)i, (uint32_t)j, up_, 0.8f);
    if (!((grnd() >> 9) % 5u))
        grid_seed(0u, (uint32_t)i, (uint32_t)j, up_, 1u + (grnd() >> 9) % 3u, grid_way());
}
/* what a tile will be when this turn is over */
static uint32_t grid_next(uint32_t layer, uint32_t x, uint32_t y, uint32_t up_)
{
    const uint32_t n = TL[layer], m = n - 1u;
    const uint8_t *c = tile_row(&TT, layer), *r = c + (y & m) * n;
    if (up_)
        return (uint32_t)(r[x & m] ^ r[(x + 1u) & m] ^ c[((y + 1u) & m) * n + (x & m)]) & 3u;
    return (uint32_t)((c[((y - 1u) & m) * n + (x & m)] ^ r[(x - 1u) & m] ^ r[x & m]) >> 2) & 3u;
}
static uint32_t grid_is(uint32_t layer, uint32_t x, uint32_t y, uint32_t up_) { return (uint32_t)(tile_row(&TT, layer)[(y & (TL[layer] - 1u)) * TL[layer] + (x & (TL[layer] - 1u))] >> (up_ ? 2 : 0)) & 3u; }
/* what is seen in the middle of a small tile now: the three sizes, added. (What comes in over its sides gets to the middle when the turn is about a third done) */
static uint32_t grid_seen(uint32_t x, uint32_t y, uint32_t up_, uint32_t *small)
{
    const float way = grid_way();
    uint32_t v = way > 0.35f ? grid_next(0u, x, y, up_) : grid_is(0u, x, y, up_), k;
    *small = v;
    for (k = 1u; k < 3u; k++) {                      /* (its middle, in thirds of a small tile, in the larger ones) */
        const uint32_t big = 3u * (k == 2u ? TILE_M * TILE_M : TILE_M), a = 3u * x + 1u + up_, b = 3u * y + 1u + up_, in_ = a % big + b % big >= big, of = k == 1u ? 1u : 3u;
        v ^= ((float)(TT.turns & of) + way) / (float)(of + 1u) > 0.38f ? grid_next(k, a / big, b / big, in_) : grid_is(k, a / big, b / big, in_);
    }
    return v;
}
