/* SPDX-License-Identifier: MPL-2.0 */
/* ADDER (part of snail.c): the tiles, played. (The owner's: "colour patterns that divide and mutate via a logic of mixing and cancelling ... and have the music
 * synchronised"; easy-going, happy.) An adder is what the tiles are, and a snake.
 *
 *   READER   goes across the tiles, left to right, eight steps to a turn, up and down as it goes. Where it meets one that has something in it, that sounds: what
 *            colour is seen there says who plays it, how high it lies says which note, where it is says which side. The tile lightens. Where there is nothing, or it has
 *            cancelled, there is a rest. So the tune falls to pieces when the tiles do, is all over the place in the lace, and comes home, changed a little, with them
 *   GLASS    another reader, on the middle size, twice a turn: long soft notes
 *   CHORD    what the large tile in the middle is, one of four; two of them make a third. Four voices, that never slide: one after another they stop, and begin elsewhere
 *   BASS     under it, where a turn begins, and where the middle tiles say
 *
 * How it is made: the same way. Every note is a wave of triangles with the same wave taken from it. When the two are in step they cancel and there is nothing; let one
 * slip and there it is. How far they have slipped is all there is to a note: its loudness, and what it is made of, and each ear has its own. No filters, no envelopes */
#ifdef TYPES
#define NTONE 14u
#define NCHORD 4u
typedef struct { uint32_t ph, inc, late_l, late_r; float e, top, rise, tau, t, a, l, r, wide; } tone_t;
typedef struct {
    tone_t v[NTONE];
    struct { uint32_t ph[2], inc[2]; float g, to, side, semis; } c[NCHORD];
    uint32_t low[2], chord, was, next, path[4], set;
    float key, turn_t, lp[2], slow;
    walk_t open;
} adder_t;
#else
#define Q one.adder
/* four chords for four colours, five notes each, in semitones: all of them sunny; no two of a set far apart */
static const int8_t SUNNY[5][4][5] = {
    {{0, 4, 7, 11, 14}, {-3, 0, 4, 7, 11}, {-7, -3, 0, 4, 7}, {2, 5, 9, 12, 16}},
    {{0, 4, 7, 9, 14}, {5, 9, 12, 14, 19}, {-3, 0, 4, 7, 14}, {-5, -1, 2, 4, 9}},
    {{0, 4, 7, 11, 18}, {2, 6, 9, 14, 16}, {-3, 0, 4, 7, 11}, {4, 7, 11, 14, 18}},
    {{0, 7, 9, 14, 16}, {-2, 2, 5, 9, 12}, {5, 9, 12, 16, 19}, {-3, 4, 7, 12, 14}},
    {{0, 2, 7, 11, 16}, {-7, 0, 4, 9, 11}, {4, 7, 11, 12, 19}, {-5, 2, 4, 9, 11}},
};
static inline float tri(uint32_t ph) { int32_t x = (int32_t)ph; return (float)(x < 0 ? -(x + 1) : x) * (1.0f / 1073741824.0f) - 1.0f; }
static float hertz(float semis) { return S()->root * fm_exp2f(2.0f + Q.key + semis * (1.0f / 12.0f)); }
static float chord_note(int32_t i)                           /* the chord's own notes, as far up as you like */
{
    int32_t o = 0;
    while (i > 4) { i -= 5; o++; }
    while (i < 0) { i += 5; o--; }
    return (float)(SUNNY[Q.set][Q.chord][i] + 12 * o);
}
static void atone(float semis, float side, float a, float top, float rise, float tau, uint32_t who)
{
    tone_t *v = &Q.v[0];
    float best = 1e9f, hz;
    uint32_t i;
    ear_t h;
    for (i = 0; i < NTONE; i++) {
        float e = Q.v[i].t < Q.v[i].rise ? 9.0f : Q.v[i].e * Q.v[i].a;
        if (e < best) {
            best = e;
            v = &Q.v[i];
        }
    }
    if (best > 0.02f)
        return;
    hz = hertz(semis);
    while (hz > 1250.0f)
        hz *= 0.5f;
    h = head(hz, side);
    v->inc = (uint32_t)(hz * turn);
    v->ph = 0x40000000u;                                     /* (where a triangle goes through nothing) */
    v->late_l = h.late_l;
    v->late_r = h.late_r;
    v->l = h.l;
    v->r = h.r;
    v->a = a;
    v->top = top;
    v->rise = rise;
    v->tau = tau;
    v->t = 0.0f;
    v->e = 0.0f;
    v->wide = 0.12f * (2.0f * unit() - 1.0f);
    tell(who, hz, fm_clampf(a * 2.2f, 0.1f, 1.0f), tau);
}
static void path_new(void)                                   /* four turns of the way the reader goes; it keeps to them for sixteen */
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        Q.path[i] = i == 2u && die(2) ? Q.path[0] : rnd();
}
static COLD_FN void adder_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    Q.set = die(5);
    Q.key = 0.0f;
    while (S()->root * fm_exp2f(Q.key) < 47.0f)
        Q.key += 1.0f / 12.0f;
    path_new();
    wander_init(&Q.open, 19.0f);
    for (i = 0; i < NCHORD; i++)
        Q.c[i].semis = 99.0f;
    Q.chord = Q.was = grid_is(2u, 0u, 0u, 0u);
    Q.slow = 0.6f;
}
static void adder_step(uint32_t sub)
{
    const uint32_t bar = TT.turns & 3u, p = Q.path[bar];
    uint32_t small, seen;
    if (sub == 0u) {
        if (!(TT.turns & 15u))
            path_new();
        Q.chord = grid_is(2u, 0u, 0u, 0u) ^ grid_is(2u, 0u, 0u, 1u);
        if (Q.chord != Q.was) {
            Q.was = Q.chord;
            bursts += !(TT.turns & 15u);
        }
    }
    if (!(sub & 1u)) {                                       /* the reader */
        const int32_t k = (int32_t)(sub >> 1), wave = 4 - (int32_t)(p >> 3 & 7u), up_first = (p & 1u) ? 1 : -1;
        int32_t j = 6 + up_first * ((k < 4 ? k : 7 - k) + (int32_t)(p >> 7 & 1u) * (k >> 1)) * (int32_t)(1u + (p >> 1 & 1u)) - wave / 2 - up_first * 2, col = 1 + (k * 10 + 3) / 7, i;
        uint32_t up_ = (uint32_t)(k + (int32_t)(p >> 6)) & 1u;
        j = j < 1 ? 1 : j > 11 ? 11 : j;
        {   /* (if there is nothing there, what is just above it or below) */
            static const int8_t NEAR[5] = {0, 1, -1, 2, -2};
            uint32_t t;
            const int32_t at = j;
            for (t = 0, small = seen = 0u, i = 0; t < 5u && !(small && seen); t++) {
                j = at + NEAR[t];
                if (j < 1 || j > 11)
                    continue;
                i = col - (j >> 1);
                up_ ^= t & 1u;
                seen = grid_seen((uint32_t)i, (uint32_t)j, up_, &small);
            }
        }
        if (small && seen && !(stray(0.4f * late_))) {
            const int32_t step = 11 - j;
            const float side = fm_clampf(((float)col - 6.0f) * 0.17f, -1.0f, 1.0f), hard = (k & 3) == 0 ? 1.0f : k & 1 ? 0.70f : 0.84f;
            float semis = astray(0.0f) * 12.0f + chord_note(step);
            if (seen == 1u)                                  /* wood */
                atone(semis, side, faded(1u, 0.34f) * hard, 0.46f, 0.010f, 0.42f, 0u);
            else if (seen == 2u)                             /* reeds, soft */
                atone(semis - (step > 6 ? 12.0f : 0.0f), side, faded(2u, 0.27f) * hard, 0.34f, 0.055f, 0.95f, 0u);
            else                                             /* and what is a mixture of the two: small and bright */
                atone(semis + 12.0f, side, faded(3u, 0.22f) * hard, 0.20f, 0.006f, 0.55f, 1u);
            grid_lit((uint32_t)i, (uint32_t)j, up_, hard);
        }
    }
    if (sub == 4u || sub == 12u) {                           /* glass: the middle size */
        const uint32_t x = (p >> 9 & 7u), y = (p >> 12 & 7u), u = sub >> 3;
        const uint32_t c = grid_is(1u, x, y, u);
        if (c && unit() < 0.85f)
            atone(chord_note((int32_t)(c + (p >> 15 & 3u)) + 2), sub == 4u ? -0.75f : 0.75f, faded(4u, 0.20f), 0.24f, 0.40f, 2.6f, 1u);
    }
    if ((sub == 0u && (!(TT.turns & 1u) || p >> 24 & 1u)) || (sub == 10u && (grid_is(1u, bar, p >> 20, 0u) & 1u)) || (sub == 6u && (grid_is(1u, bar, p >> 20, 1u) & 2u))) {
        float low = chord_note(0) - 12.0f, hz = hertz(low);
        while (hz < 62.0f) { hz *= 2.0f; low += 12.0f; }
        while (hz > 124.0f) { hz *= 0.5f; low -= 12.0f; }
        if (sub == 6u && hz < 84.0f)
            low += 7.0f;
        atone(low, 0.0f, faded(5u, sub ? 0.19f : 0.25f), 0.5f, 0.022f, sub ? 0.7f : 1.3f, 2u);
    }
}
static OWN_FN void adder(void)
{
    uint32_t i, n;
    float x, cut;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    if (tick && E.age > 1.5f && !(TT.at * TILE_STEP % TT.len))
        adder_step(TT.at * TILE_STEP / TT.len);
    for (n = 0; n < NTONE; n++) {
        tone_t *v = &Q.v[n];
        float e0 = v->e, e1, el, er, dl, dr, gl, gr;
        uint32_t ph = v->ph, inc = v->inc, pl, pr;
        if (v->a <= 0.0f)
            continue;
        v->t += DT;
        e1 = v->t < v->rise ? v->top * smooth(v->t / v->rise) : v->top * fm_expf(-(v->t - v->rise) / (v->tau * 0.62f));
        if (v->t > v->rise && e1 < 3e-4f) {
            e1 = 0.0f;
            if (e0 <= 0.0f) {
                v->a = 0.0f;
                continue;
            }
        }
        v->e = e1;
        /* so far apart, in turns of a wave; not quite the same in both ears */
        el = e0 * (1.0f + v->wide) * 4294967040.0f;
        er = e0 * (1.0f - v->wide) * 4294967040.0f;
        dl = (e1 - e0) * (1.0f + v->wide) * (4294967040.0f / FN);
        dr = (e1 - e0) * (1.0f - v->wide) * (4294967040.0f / FN);
        gl = v->a * v->l * 0.55f;
        gr = v->a * v->r * 0.55f;
        for (i = 0; i < N; i++) {
            float a, b;
            pl = ph - v->late_l;
            pr = ph - v->late_r;
            a = (tri(pl) - tri(pl + (uint32_t)el)) * gl;
            b = (tri(pr) - tri(pr + (uint32_t)er)) * gr;
            el += dl;
            er += dr;
            ph += inc;
            near_l[i] += a;
            near_r[i] += b;
            send_l[i] += a * 0.75f;
            send_r[i] += b * 0.75f;
        }
        v->ph = ph;
    }
    /* the chord: the same again, but held, and what they are apart by goes slowly to and fro; an ear hears one a pulse from the other's lowest */
    for (n = 0; n < NCHORD; n++) {
        const float want = chord_note((int32_t)n + (n == 0u ? 0 : 1)), full = faded(6u, 0.062f) * fm_minf(1.0f, E.age * 0.12f) * (0.62f + 0.38f * E.tide);
        float g0 = Q.c[n].g, d, e_l, e_r, hz, l, r;
        uint32_t a = Q.c[n].ph[0], b = Q.c[n].ph[1], ia, ib, ol, or_;
        if (Q.c[n].semis != want && g0 < 1e-4f) {
            Q.c[n].semis = want;
            hz = hertz(want);
            while (hz > 520.0f)
                hz *= 0.5f;
            Q.c[n].inc[0] = (uint32_t)(hz * turn);
            Q.c[n].inc[1] = (uint32_t)((hz + (n ? 0.13f + 0.09f * (float)n : E.beat)) * turn);
            Q.c[n].side = n & 1u ? 0.5f : -0.5f;
            Q.turn_t = 0.0f;
        }
        x = Q.c[n].semis == want ? full : 0.0f;
        Q.c[n].to += (x - Q.c[n].to) * (DT / (x > 0.0f ? 1.6f + 0.5f * (float)n : 0.35f + 0.16f * (float)n));
        if (x == 0.0f && Q.c[n].to < 2e-4f)
            Q.c[n].to = 0.0f;
        d = (Q.c[n].to - g0) * (1.0f / FN);
        e_l = 0.20f + 0.13f * isin((uint32_t)(int32_t)(E.orbit * 65535.0f) * 65536u + n * 1431655765u) + 0.05f * E.tide;
        e_r = 0.20f + 0.13f * isin((uint32_t)(int32_t)(E.orbit * 65535.0f) * 65536u + n * 1431655765u + 0x60000000u) + 0.05f * E.tide;
        ol = (uint32_t)(e_l * 4294967040.0f);
        or_ = (uint32_t)(e_r * 4294967040.0f);
        l = 1.0f - 0.35f * Q.c[n].side;
        r = 1.0f + 0.35f * Q.c[n].side;
        ia = Q.c[n].inc[0];
        ib = Q.c[n].inc[1];
        /* (the change of what they are apart by is so slow that it may go by the block: a hundredth of a turn in a second) */
        for (i = 0; i < N; i++) {
            float u, w;
            g0 += d;
            u = (tri(a) - tri(a + ol)) * g0 * l;
            w = (tri(b) - tri(b + or_)) * g0 * r;
            near_l[i] += u;
            near_r[i] += w;
            send_l[i] += u * 0.6f;
            send_r[i] += w * 0.6f;
            a += ia;
            b += ib;
        }
        Q.c[n].ph[0] = a;
        Q.c[n].ph[1] = b;
        Q.c[n].g = Q.c[n].to;
    }
    /* the corners of so many triangles, rounded a little; less so as the breath comes in */
    cut = fm_clampf(0.62f + 0.12f * wander(&Q.open) + 0.08f * E.tide - 0.16f * E.depth, 0.35f, 0.85f);
    Q.slow += (cut - Q.slow) * (DT / 1.0f);
    for (i = 0; i < N; i++) {
        near_l[i] = Q.lp[0] += (near_l[i] - Q.lp[0]) * Q.slow;
        near_r[i] = Q.lp[1] += (near_r[i] - Q.lp[1]) * Q.slow;
    }
    E.sync += (0.5f + 0.3f * E.tide - E.sync) * (DT / 3.0f);
}
#undef Q
#endif
