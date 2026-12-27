/* SPDX-License-Identifier: MPL-2.0 */
/* LIMINAL (part of snail.c): a building with nobody in it. (The owner's: "a liminal sound personality", to go with the maze, "a liminal space".)
 *
 *   LIGHTS   strip lights, humming: one tube to each ear, not quite at one pitch. Now and then a tube somewhere goes, or comes on
 *   MUSIC    a tune for nobody, two rooms away. The shell writes it (easy chords, a melody that means well) and has it played on an electric
 *            piano, a bass and something like a clarinet; it goes on to a tape that has been going round for thirty years, and all that is ever
 *            heard of it is what comes through the walls: more when a door opens, less when it shuts. It sticks, and plays one bar over and
 *            over; it stops, in the middle; after a while it starts again, somewhere else. When it comes back it isn't quite the same tune
 *   PEOPLE   there are none. But somebody walks about upstairs, and stops; a door shuts, a long way off; and a telephone rings that is never
 *            answered
 *
 * With the MAZE on the screen the music has a place in it, and is walked towards and away from (snail_place). */
#ifdef TYPES
#define NEP 14u
#define TAPE_N 2048u                     /* a tenth of a second of the tape: enough for it to be unsteady in */
typedef struct { uint32_t ph, inc, wait; float a, b, da, db, m, dm, amp; } ep_t;
typedef struct {
    ep_t ep[NEP];
    struct { uint32_t ph, inc; float env, to, amp, vib; } reed[2];
    int16_t tape[TAPE_N];
    uint32_t tw, reed_now, step, bar, stuck, hph[4], turns, walks, rings, kn[3], bph[3];
    int8_t tune[4][16], prog[2][4];       /* four bars: 127 nothing new, or steps of the scale. And two rounds of chords */
    float wow1, wow2, key, playing, want, quiet, door, open, side, dist, lp[2], hp, ear[2], hum[2], hum_to[2], hum_t;
    float walk_t, walk_side, walk_dt, ring_t, ring_side, bell, thud_t, room_t, k[3], ks[3], kd[3], khz[3], pan[3], nlp[3], reel, gl, gr;
    walk_t age, sway;
} liminal_t;
#else
#define Q one.liminal
static inline float tube(uint32_t p)                         /* what a strip light sings: twice the mains and its overtones */
{
    return 0.17f * isin(p) + 0.80f * isin(p * 2u) + 0.32f * isin(p * 4u) + 0.19f * isin(p * 6u) + 0.10f * isin(p * 8u);
}

static const int8_t EASY[8][5] = {{0, 4, 7, 11, 14}, {9, 0, 4, 7, 11}, {2, 5, 9, 0, 4}, {7, 0, 5, 9, 14}, {5, 9, 0, 4, 7}, {4, 7, 11, 2, 0}, {10, 2, 5, 8, 0}, {5, 8, 0, 2, 7}};       /* one, six, two, five, four, three, flat seven, minor four: easy listening's */
static const int8_t EASY_ROUND[6][4] = {{0, 1, 2, 3}, {0, 5, 4, 7}, {4, 5, 2, 3}, {0, 6, 4, 7}, {4, 7, 0, 1}, {2, 3, 5, 1}};

static void tune_new(void)
{
    static const uint8_t CELL[6][7] = {{0, 6, 8, 16}, {4, 6, 10, 16}, {0, 3, 6, 12, 16}, {2, 4, 6, 8, 16}, {0, 10, 12, 14, 16}, {6, 8, 16}};
    uint32_t b, i, c0 = die(6), c1 = die(6);
    int32_t at = 2 + (int32_t)die(3);
    for (b = 0; b < 4u; b++) {
        const uint8_t *c = CELL[b == 0u || b == 2u ? c0 : b == 1u ? c1 : 5u];
        for (i = 0; i < 16u; i++)
            Q.tune[b][i] = 127;
        for (i = 0; i < 7u && c[i] < 16u; i++) {
            at += unit() < 0.24f ? (at > 3 ? -3 : 3) : at > 7 ? -1 : at < 0 ? 1 : unit() < 0.5f ? 1 : -1;
            Q.tune[b][c[i]] = (int8_t)at;
        }
    }
    for (b = 0; b < 2u; b++) {
        uint32_t r = die(6);
        for (i = 0; i < 4u; i++)
            Q.prog[b][i] = EASY_ROUND[r][i];
    }
}
static void ep(float semis, float vel, float secs, uint32_t wait)
{
    ep_t *v = 0;
    float lo = 1e9f, hz = S()->root * fm_exp2f(Q.key + semis * (1.0f / 12.0f)), A = 0.0045f * SR2, B, t0;
    uint32_t i;
    for (i = 0; i < NEP; i++) {
        float e = Q.ep[i].b * Q.ep[i].amp + (Q.ep[i].a > 1e-5f ? 1.0f : 0.0f);
        if (e < lo) {
            lo = e;
            v = &Q.ep[i];
        }
    }
    if (!v || lo > 0.03f)
        return;
    B = secs * SR2;
    t0 = A * B / (B - A) * fm_logf(B / A);
    v->a = (1.0f / A - 1.0f / B) / (fm_expf(-t0 / B) - fm_expf(-t0 / A));
    v->b = 0.0f;
    v->da = fm_expf(-1.0f / A);
    v->db = fm_expf(-1.0f / B);
    v->ph = 0u;
    v->inc = (uint32_t)(hz * turn * 0.5f);
    v->wait = wait;
    v->m = (0.75f + 1.1f * vel) * fm_minf(1.0f, 520.0f / hz);         /* how hard it was hit is how long it barks */
    v->dm = fm_expf(-1.0f / (0.30f * SR2));
    v->amp = vel * fm_minf(1.0f, 420.0f / hz + 0.25f);
    tell(hz < 160.0f ? 2u : 0u, hz, 0.4f * vel + 0.2f * Q.open, secs * 0.7f);
}
static float easy_scale(int32_t deg)                        /* a major scale, in semitones */
{
    static const int8_t IN[7] = {0, 2, 4, 5, 7, 9, 11};
    int32_t o = 0;
    while (deg < 0) { deg += 7; o--; }
    while (deg > 6) { deg -= 7; o++; }
    return (float)(IN[deg] + 12 * o);
}
static void band(void)                                       /* once a sixteenth: what they play */
{
    uint32_t s = Q.step & 15u, b = Q.bar & 3u, i;
    const int8_t *c = EASY[(uint32_t)Q.prog[(Q.bar >> 2) % 4u == 2u][b]];
    float at;
    if (s == 0u || s == 6u || (s == 11u && unit() < 0.5f))
        for (i = 1; i < 5u; i++) {                           /* four fingers, not quite together */
            at = (float)c[i] + 36.0f;
            while (at > 48.0f + 5.0f) at -= 12.0f;
            while (at < 41.0f) at += 12.0f;
            ep(at - 12.0f, s ? 0.34f : 0.50f, s ? 0.55f : 1.3f, i * 17u + die(30));
        }
    if (s == 0u || s == 6u || s == 8u)
        ep((float)c[0] + (s == 6u ? 7.0f : 0.0f) + (c[0] > 6 ? -12.0f : 0.0f) + 12.0f, s == 6u ? 0.42f : 0.66f, 0.7f, 0u);
    i = (uint32_t)Q.tune[b][s];
    if ((int32_t)(int8_t)i != 127 && (Q.bar >> 2) % 4u != 3u) {              /* (the last time round it is left out: you find you are humming it) */
        uint32_t n = Q.reed_now ^= 1u;
        float hz;
        at = easy_scale((int32_t)(int8_t)i) + 36.0f + ((Q.bar >> 2) % 4u == 2u ? 5.0f : 0.0f);
        hz = S()->root * fm_exp2f(Q.key + at * (1.0f / 12.0f));
        hz = hz > 900.0f ? hz * 0.5f : hz;
        Q.reed[n].inc = (uint32_t)(hz * turn * 0.5f);
        Q.reed[n].to = 1.0f;
        Q.reed[n].env = 0.0f;
        Q.reed[n].vib = 0.0f;
        Q.reed[n ^ 1u].to = 0.0f;
        tell(1u, hz, 0.45f + 0.3f * Q.open, 0.6f);
    } else if (s == 14u && unit() < 0.5f)
        Q.reed[Q.reed_now].to = 0.0f;
}
static void knock(uint32_t n, float amp, float hz, float secs, float side)       /* something blunt, through a ceiling */
{
    Q.k[n] = fm_minf(Q.k[n] + amp, 1.0f);
    Q.kd[n] = fm_expf(-1.0f / (secs * SN_SR));
    Q.khz[n] = hz;
    Q.pan[n] = side;
}
static void liminal_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    wander_init(&Q.age, 21.0f);
    wander_init(&Q.sway, 34.0f);
    tune_new();
    Q.reel = 520.0f;
    Q.want = 1.0f;
    Q.quiet = span(38.0f, 70.0f);
    Q.side = span(-0.8f, 0.8f);
    Q.dist = 2.5f;
    Q.door = 0.55f;                                          /* (a door is open, to begin with: it is heard what this is) */
    Q.open = 0.4f;
    Q.room_t = span(12.0f, 20.0f);
    Q.hum_to[0] = Q.hum_to[1] = 1.0f;
    Q.hum_t = span(8.0f, 20.0f);
    Q.walk_t = span(35.0f, 70.0f);
    Q.ring_t = span(80.0f, 170.0f);
    Q.thud_t = span(14.0f, 30.0f);
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
}
static void liminal(void)
{
    static float bus[N2];
    uint32_t i, v;
    float dt = DT * E.rate, wow, dwow, f0, f1, cut, c, hc, gl, gr, lag, trem, hz, level, near_;
    /* rooms: a door opens somewhere between us and it, or shuts */
    Q.room_t -= dt;
    if (Q.room_t <= 0.0f) {
        Q.door = Q.door < 0.4f || unit() < 0.25f ? span(0.45f, 1.0f) : span(0.06f, 0.26f);        /* (never shut twice running: it would be as good as gone) */
        Q.room_t = Q.door > 0.4f ? span(9.0f, 24.0f) : span(12.0f, 28.0f);
        if (Q.door < 0.3f && Q.open > 0.4f && unit() < 0.7f)
            knock(2, 0.42f, 62.0f, 0.16f, Q.side);           /* (and is heard to) */
    }
    if (places_used && place_to[0].dist >= 0.0f) {           /* the maze: it is somewhere in there */
        Q.side += (place_to[0].side - Q.side) * (DT / 0.15f);
        Q.dist += (place_to[0].dist - Q.dist) * (DT / 0.3f);
        Q.door = fm_clampf(1.25f - 0.22f * Q.dist, 0.05f, 1.0f);
        Q.room_t = 5.0f;
    } else
        Q.dist += (2.5f - Q.dist) * (DT / 2.0f);
    Q.open += (Q.door - Q.open) * (DT / 0.9f);
    /* the tape: it plays, it sticks, it stops; it starts again somewhere else */
    Q.quiet -= dt;
    if (Q.quiet <= 0.0f) {
        if (Q.want > 0.5f) {
            Q.want = 0.0f;
            Q.quiet = span(9.0f, 26.0f);
        } else {
            Q.want = 1.0f;
            Q.quiet = span(40.0f, 110.0f);
            if (!places_used)
                Q.side = span(-0.9f, 0.9f);
            Q.turns++;
            if (Q.turns % 3u == 0u)
                tune_new();
            else {                                           /* (one note of it is not what it was) */
                uint32_t b = die(4), s = die(16);
                for (i = 0; i < 16u && Q.tune[b][s] == 127; i++)
                    s = (s + 1u) & 15u;
                if (Q.tune[b][s] != 127)
                    Q.tune[b][s] = (int8_t)(Q.tune[b][s] + (die(2) ? 1 : -1) * (int32_t)(1u + die(2)));
            }
        }
    }
    Q.playing += (Q.want - Q.playing) * (DT / 0.55f);
    if (tick) {
        if (Q.playing > 0.3f || Q.want > 0.5f)
            band();
        Q.step++;
        if (!(Q.step & 15u)) {
            if (Q.stuck) {                                   /* the same bar, again */
                Q.stuck--;
            } else {
                Q.bar++;
                if (unit() < 0.07f)
                    Q.stuck = 2u + die(4);
            }
        }
    }
    for (i = 0; i < N2; i++)
        bus[i] = es_l[i] = es_r[i] = 0.0f;
    for (v = 0; v < NEP; v++) {
        ep_t *p = &Q.ep[v];
        float a = p->a, b = p->b, m = p->m;
        uint32_t ph = p->ph;
        if (a < 1e-8f && b * p->amp < 3e-5f) {
            p->a = p->b = 0.0f;
            continue;
        }
        i = p->wait;
        p->wait = 0u;
        for (; i < N2; i++) {
            float s = isin(ph);
            b = (b + a) * p->db;
            a *= p->da;
            m *= p->dm;
            bus[i] += b * p->amp * isin(ph + (uint32_t)(int32_t)(s * m * 6.0e8f));
            ph += p->inc;
        }
        p->a = fm_flush(a);
        p->b = fm_flush(b);
        p->m = fm_flush(m);
        p->ph = ph;
    }
    for (v = 0; v < 2u; v++) {                               /* the clarinet, or whatever it was */
        float e0 = Q.reed[v].env, e1, d;
        uint32_t inc;
        e1 = e0 + (Q.reed[v].to - e0) * (DT / (Q.reed[v].to > 0.5f ? 0.05f : 0.09f));
        if (e0 < 1e-4f && e1 < 1e-4f)
            continue;
        Q.reed[v].vib += DT;
        inc = Q.reed[v].inc + (uint32_t)(int32_t)((float)Q.reed[v].inc * 0.0035f * fm_minf(1.0f, Q.reed[v].vib * 1.6f) * isin((uint32_t)(Q.reed[v].vib * 4.7f * 65536.0f) << 16));
        d = (e1 - e0) * (1.0f / (float)N2);
        for (i = 0; i < N2; i++) {
            e0 += d;
            bus[i] += 0.34f * e0 * (isin(Q.reed[v].ph) + (0.10f + 0.24f * e0) * isin(Q.reed[v].ph * 3u) + 0.10f * e0 * isin(Q.reed[v].ph * 5u));
            Q.reed[v].ph += inc;
        }
        Q.reed[v].env = e1;
    }
    /* on to the tape, and off it again: never quite at one speed (when it stops it runs down, a little) */
    Q.wow1 += DT * 0.31f;
    Q.wow1 -= fm_floorf(Q.wow1);
    Q.wow2 += DT * 3.7f;
    Q.wow2 -= fm_floorf(Q.wow2);
    wow = 520.0f + 150.0f * isin((uint32_t)(Q.wow1 * 65536.0f) << 16) + 4.0f * isin((uint32_t)(Q.wow2 * 65536.0f) << 16) + 90.0f * wander(&Q.age);
    dwow = fm_clampf(wow - Q.reel, -4.0f, 4.0f) * (1.0f / (float)N2);
    f0 = Q.reel;
    Q.reel += dwow * (float)N2;
    lag = 13.0f * fm_fabsf(Q.side);
    /* what the walls let through */
    cut = 330.0f + 2900.0f * Q.open * Q.open;
    c = cut * (FM_TWO_PI / SR2);
    c = fm_clampf(c / (1.0f + c), 0.02f, 0.9f);
    hc = 170.0f * (FM_TWO_PI / SR2);
    near_ = (0.42f + 0.58f * Q.open) * Q.playing;
    f1 = 1.0f - 0.55f * fm_fabsf(Q.side);
    gl = near_ * (Q.side > 0.0f ? f1 : 1.0f);
    gr = near_ * (Q.side > 0.0f ? 1.0f : f1);
    trem = 1.0f - 0.10f * isin((uint32_t)(Q.wow2 * 65536.0f) << 16);
    for (i = 0; i < N2; i++) {
        float x = bus[i] * trem, q, a, b, y, z;
        uint32_t k, w = Q.tw++ & (TAPE_N - 1u);
        x = fm_clampf(x * 0.42f, -1.4f, 1.4f);
        x -= x * x * x * 0.16f;                              /* (worn: loud things are squashed) */
        Q.tape[w] = (int16_t)(int32_t)(x * 22000.0f);
        f0 += dwow;
        q = (float)w - f0;
        q += q < 0.0f ? (float)TAPE_N : 0.0f;
        k = (uint32_t)(int32_t)q;
        a = (float)Q.tape[k & (TAPE_N - 1u)];
        a += ((float)Q.tape[(k + 1u) & (TAPE_N - 1u)] - a) * (q - (float)(int32_t)k);
        b = (float)Q.tape[(k - (uint32_t)(int32_t)lag) & (TAPE_N - 1u)];
        a *= 1.0f / 22000.0f;
        b *= 1.0f / 22000.0f;
        Q.lp[0] += (a - Q.lp[0]) * c;
        Q.lp[1] += (Q.lp[0] - Q.lp[1]) * c;
        Q.hp += (Q.lp[1] - Q.hp) * hc;
        y = Q.lp[1] - Q.hp;                                  /* the nearer ear */
        Q.ear[0] += (b - Q.ear[0]) * c * 0.8f;
        Q.ear[1] += (Q.ear[0] - Q.ear[1]) * c * 0.7f;
        z = Q.ear[1] - Q.hp;                                 /* the further: later, and duller */
        Q.gl += (gl - Q.gl) * 0.004f;
        Q.gr += (gr - Q.gr) * 0.004f;
        es_l[i] = (Q.side > 0.0f ? z : y) * Q.gl;
        es_r[i] = (Q.side > 0.0f ? y : z) * Q.gr;
    }
    for (i = 0; i < N; i++) {
        float a = es_l[2u * i] + es_l[2u * i + 1u], b = es_r[2u * i] + es_r[2u * i + 1u];
        send_l[i] = a * (0.80f - 0.38f * Q.open);
        send_r[i] = b * (0.80f - 0.38f * Q.open);
    }
    for (i = 0; i < N2; i++) {
        air_l[i] = es_l[i] * (0.50f + 0.58f * Q.open);
        air_r[i] = es_r[i] * (0.50f + 0.58f * Q.open);
    }
    /* the lights: a tube an ear, and a second pair, further along, that come and go */
    Q.hum_t -= dt;
    if (Q.hum_t <= 0.0f) {
        i = die(2);
        Q.hum_to[i] = Q.hum_to[i] > 0.5f ? span(0.05f, 0.35f) : span(0.7f, 1.0f);
        Q.hum_t = span(9.0f, 34.0f);
        if (Q.hum_to[i] > 0.5f)
            knock(1, 0.10f, 420.0f, 0.012f, i ? 0.6f : -0.6f);         /* (the starter: tick) */
    }
    hz = S()->root * 2.0f;
    level = 0.055f * (1.0f + 0.15f * wander(&Q.sway)) * faded(6u, 1.0f);
    for (v = 0; v < 4u; v++) {
        float h = v < 2u ? 1.0f : 1.5f, g = level * (v < 2u ? 1.0f : 0.34f), g0, d;
        uint32_t inc = (uint32_t)(hz * h * TURN) + (v & 1u ? E.beat_inc : 0u);
        float *o = v & 1u ? near_r : near_l;
        if (v < 2u) {
            g0 = Q.hum[v] * g;
            Q.hum[v] += (Q.hum_to[v] - Q.hum[v]) * (DT / 0.6f);
            d = (Q.hum[v] * g - g0) * (1.0f / FN);
        } else {
            g0 = g * (1.0f - Q.hum[v & 1u] * 0.8f);
            d = 0.0f;
        }
        for (i = 0; i < N; i++) {
            g0 += d;
            o[i] += tube(Q.hph[v]) * g0;
            Q.hph[v] += inc;
        }
    }
    /* upstairs */
    Q.walk_t -= DT;
    if (Q.walk_t <= 0.0f) {
        if (!Q.walks) {
            Q.walks = 6u + die(12);
            Q.walk_side = span(-0.8f, 0.8f);
            Q.walk_dt = span(0.58f, 0.74f);
        }
        knock(0, span(0.34f, 0.50f), Q.walks & 1u ? 74.0f : 82.0f, 0.075f, Q.walk_side);
        Q.walk_side = fm_clampf(Q.walk_side + 0.09f * (Q.turns & 1u ? 1.0f : -1.0f), -0.95f, 0.95f);
        Q.walks--;
        Q.walk_t = Q.walks ? Q.walk_dt * span(0.96f, 1.05f) : span(40.0f, 120.0f);
    }
    Q.thud_t -= dt;
    if (Q.thud_t <= 0.0f) {
        knock(2, span(0.25f, 0.5f), 58.0f, 0.18f, span(-0.9f, 0.9f));
        Q.thud_t = span(25.0f, 80.0f);
    }
    for (v = 0; v < 3u; v++) {
        uint32_t inc = (uint32_t)(Q.khz[v] * TURN);
        float gl_ = 0.5f - 0.35f * Q.pan[v], gr_ = 0.5f + 0.35f * Q.pan[v];
        if (Q.k[v] < 1e-5f && Q.ks[v] < 1e-5f) {
            Q.k[v] = Q.ks[v] = Q.nlp[v] = 0.0f;
            continue;
        }
        for (i = 0; i < N; i++) {
            float x;
            Q.ks[v] += (Q.k[v] - Q.ks[v]) * 0.04f;           /* (nothing here has an edge) */
            Q.k[v] *= Q.kd[v];
            Q.nlp[v] += ((2.0f * unit() - 1.0f) - Q.nlp[v]) * (v == 1u ? 0.5f : 0.07f);
            x = Q.ks[v] * ((v == 1u ? 0.0f : isin(Q.kn[v])) + (v == 1u ? 0.8f : 1.6f) * Q.nlp[v]);
            Q.kn[v] += inc;
            send_l[i] += x * gl_ * 0.9f;
            send_r[i] += x * gr_ * 0.9f;
            far_l[i] += x * gl_ * 0.28f;
            far_r[i] += x * gr_ * 0.28f;
        }
    }
    /* the telephone */
    Q.ring_t -= DT;
    if (Q.ring_t <= 0.0f) {
        if (!Q.rings) {
            Q.rings = 2u * (3u + die(4));
            Q.ring_side = span(-0.8f, 0.8f);
        }
        Q.rings--;
        Q.ring_t = Q.rings ? (Q.rings & 1u ? 1.6f : 3.0f) : span(150.0f, 330.0f);
    }
    {
        float to = Q.rings & 1u ? 0.0105f : 0.0f;
        uint32_t i0 = (uint32_t)(S()->root * 8.0f * TURN), i1 = (uint32_t)(S()->root * 9.0f * TURN), i2 = (uint32_t)(17.0f * TURN);
        if (to > 0.0f || Q.bell > 1e-6f)
            for (i = 0; i < N; i++) {
                float x;
                Q.bell += (to - Q.bell) * 0.0012f;
                x = Q.bell * (isin(Q.bph[0]) * (0.6f + 0.4f * isin(Q.bph[2])) + 0.7f * isin(Q.bph[1]));
                Q.bph[0] += i0;
                Q.bph[1] += i1;
                Q.bph[2] += i2;
                send_l[i] += x * (1.0f - 0.6f * Q.ring_side);
                send_r[i] += x * (1.0f + 0.6f * Q.ring_side);
            }
        else
            Q.bell = 0.0f;
    }
    E.sync += (0.35f + 0.4f * Q.open - E.sync) * (DT / 2.0f);
}
#undef Q
#endif
