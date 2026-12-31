/* SPDX-License-Identifier: MPL-2.0 */
/* LIMINAL (part of snail.c): a building with nobody in it. (The owner's: "a liminal sound personality", to go with the maze, "a liminal space".)
 *
 *   LIGHTS   strip lights, very soft: one to each ear. Measured off a recording of a real one that the owner sent (none of it is in here): not a tone but a
 *            stack of them, every even overtone of the mains, loud at the first three and then ragged all the way up, with a little hiss that comes
 *            and goes with it. It flutters as it comes on, stays a while, and is gone again. (It was in tune with the music: "aren't quite right")
 *   MUSIC    a tune for nobody, two rooms away. The shell writes it (easy chords, a melody that means well) and has it played on an old
 *            upright piano nobody has tuned, and a bass, plucked: struck strings, that die away. (It was an electric piano and a held reed:
 *            "a bit loud and droney", "sounds like a synth line".) It goes on to a tape that has been going round for thirty years, and all that is ever
 *            heard of it is what comes through the walls: more when a door opens, less when it shuts. It sticks, and plays one bar over and
 *            over; it stops, in the middle; after a while it starts again, somewhere else. When it comes back it isn't quite the same tune
 *   PEOPLE   there are none. But somebody walks about upstairs, and stops; a door shuts, a long way off; and a telephone rings that is never
 *            answered
 *
 * With the MAZE on the screen the music has a place in it, and is walked towards and away from (snail_place). */
#ifdef TYPES
#define NEP 14u                          /* strings that can sound at once */
#define NPA 7u                           /* and what sounds in each: its first partial twice (two strings to a note), then the next five */
#define TAPE_N 2048u                     /* a tenth of a second of the tape: enough for it to be unsteady in */
typedef struct { uint32_t ph[NPA], inc[NPA], wait; float a[NPA], now[NPA], tau, t, hold, top; } ep_t;
typedef struct {
    ep_t ep[NEP];
    int16_t tape[TAPE_N];
    uint32_t tw, step, bar, stuck, hph[2], turns, walks, rings, kn[3], bph[3];
    int8_t tune[4][16], prog[2][4];       /* four bars: 127 nothing new, or steps of the scale. And two rounds of chords */
    float wow1, wow2, key, playing, want, quiet, door, open, side, dist, lp[2], hp, ear[2], hum[2], hum_to[2], hum_t;
    int16_t buzz[256];                    /* once round of a strip light */
    uint32_t pace, wait;                  /* so many pulses to a sixteenth of the tune */
    float hiss, blink[2], waver[2];
    float walk_t, walk_side, walk_dt, ring_t, ring_side, bell, thud_t, room_t, k[3], ks[3], kd[3], khz[3], pan[3], nlp[3], reel, gl, gr, ham, hams, haml;
    walk_t age, sway;
} liminal_t;
#else
#define Q one.liminal
#define MAINS2 120.0f                                        /* twice the mains, as it was on the recording */
static void buzz_new(void)                                   /* its overtones, 1 to 34, in dB under the loudest, as measured (the whine at the top held back) */
{
    static const uint8_t DOWN[34] = {6, 5, 0, 14, 15, 26, 17, 30, 24, 21, 24, 30, 21, 23, 27, 22, 21, 32, 38, 40, 30, 33, 37, 29, 24, 31, 27, 29, 36, 25, 30, 25, 28, 30};
    uint32_t i, k;
    float top = 0.0f, x[256];
    for (i = 0; i < 256u; i++)
        x[i] = 0.0f;
    for (k = 0; k < 34u; k++) {
        float a = fm_exp2f(-(float)DOWN[k] * 0.16610f);
        uint32_t ph = rnd();
        for (i = 0; i < 256u; i++)
            x[i] += a * isin(ph + (i * (k + 1u) << 24));
    }
    for (i = 0; i < 256u; i++)
        top = fm_maxf(top, fm_fabsf(x[i]));
    for (i = 0; i < 256u; i++)
        Q.buzz[i] = (int16_t)(int32_t)(x[i] * 32000.0f / top);
}

static const int8_t EASY[8][5] = {{0, 4, 7, 11, 14}, {9, 0, 4, 7, 11}, {2, 5, 9, 0, 4}, {7, 0, 5, 9, 14}, {5, 9, 0, 4, 7}, {4, 7, 11, 2, 0}, {10, 2, 5, 8, 0}, {5, 8, 0, 2, 7}};       /* one, six, two, five, four, three, flat seven, minor four: easy listening's */
static const int8_t EASY_ROUND[6][4] = {{0, 1, 2, 3}, {0, 5, 4, 7}, {4, 5, 2, 3}, {0, 6, 4, 7}, {4, 7, 0, 1}, {2, 3, 5, 1}};

static COLD_FN void tune_new(void)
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
/* a string, struck: its partials a little sharp of where they should be, the high ones first to go, all of them fast at first and then
 * slow. The key is where the tuner left it; `late` is in blocks, 6 ms */
static COLD_FN void ep(float semis, float vel, float secs, uint32_t late, uint32_t who)          /* 0 the left hand, 1 the right, 2 the bass */
{
    ep_t *v = 0;
    const uint32_t bass = who == 2u;
    float lo = 1e9f, hz = S()->root * fm_exp2f(Q.key + semis * (1.0f / 12.0f)), soft;
    uint32_t i, k = (uint32_t)(int32_t)(semis + 60.0f) * 2654435761u ^ snail_seed();
    for (i = 0; i < NEP; i++) {
        float e = Q.ep[i].wait ? 9.0f : Q.ep[i].top;
        if (e < lo) {
            lo = e;
            v = &Q.ep[i];
        }
    }
    if (!v || lo > 0.02f)
        return;
    k ^= k >> 15;
    k *= 0x2C1B3C6Du;
    k ^= k >> 13;
    if (!bass)
        hz *= 1.0f + ((float)(k & 255u) - 128.0f) * ((k >> 8 & 7u) == 0u ? 0.000075f : 0.000025f);         /* (one key in eight is worse) */
    soft = 0.62f - 0.40f * vel + hz * 0.0007f + (who == 1u ? 0.22f : 0.0f);                            /* (the tune under a softer hand) */
    v->top = 0.0f;
    for (i = 0; i < NPA; i++) {
        float n = i < 2u ? 1.0f : (float)i, f = hz * n * (1.0f + (bass ? 0.00005f : 0.00035f) * n * n) + (i == 1u ? 0.35f + 0.0011f * hz : 0.0f);
        float a = vel * isin((uint32_t)(n * (bass ? 0.11f : 0.065f) * 65536.0f) << 16) / n * 2.2f * fm_expf(-(n - 1.0f) * soft) * (i < 2u ? 0.55f : 1.0f);
        v->ph[i] = 0u;
        v->inc[i] = (uint32_t)(f * turn * 0.5f);
        v->a[i] = f > 6000.0f ? 0.0f : a < 0.0f ? -a : a;
        v->now[i] = 0.0f;
        v->top += v->a[i];
    }
    v->tau = (bass ? 0.55f : 1.25f) * fm_sqrtf(220.0f / hz);
    v->t = 0.0f;
    v->hold = secs;
    v->wait = late + 1u;
    if (!bass)
        Q.ham += 0.10f * vel;
    tell(who, hz, 0.4f * vel + 0.2f * Q.open, secs * 0.7f);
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
    uint32_t s = Q.step & 15u, b = Q.bar & 3u, i, round_n = (Q.bar >> 2) % 4u, sw = s & 1u ? (uint32_t)(0.16f * (float)Q.pace / (E.beat * DT)) : 0u;        /* (it swings, a little) */
    const int8_t *c = EASY[(uint32_t)Q.prog[round_n == 2u][b]];
    float at, beat = (float)Q.pace / fm_maxf(E.beat, 2.0f);
    if (s == 0u || (s == 10u && (b & 1u)) || (s == 8u && !(b & 1u)))         /* the left hand, rolled a little */
        for (i = 1; i < 4u + (s == 0u); i++) {
            at = (float)c[i] + 24.0f;
            while (at > 41.0f) at -= 12.0f;
            while (at < 29.0f) at += 12.0f;
            ep(at, (s ? 0.22f : 0.30f) + 0.06f * unit(), beat * (s ? 5.0f : 7.0f), sw + (i - 1u) * (s ? 1u : 3u) + die(2), 0u);
        }
    if (s == 0u || (s == 8u && b != 3u))
        ep((float)c[0] + (s ? 7.0f : 0.0f) + (c[0] + (s ? 7 : 0) > 9 ? -12.0f : 0.0f) + 12.0f, s ? 0.40f : 0.55f, beat * 6.0f, die(3), 2u);
    i = (uint32_t)Q.tune[b][s];
    if ((int32_t)(int8_t)i != 127 && round_n != 3u) {        /* (the last time round it is left out: you find you are humming it) */
        float arc = 0.62f + 0.14f * isin((uint32_t)(((float)(b * 16u + s) * (1.0f / 128.0f)) * 65536.0f) << 16);        /* (a phrase leans in, and away) */
        at = easy_scale((int32_t)(int8_t)i) + 36.0f + (round_n == 2u ? 5.0f : 0.0f);
        if (!(s & 7u)) {                                     /* on the beat it is a note of the chord */
            float best = 99.0f, near_by = at;
            for (i = 0; i < 4u; i++) {
                float d = (float)c[i] + 24.0f - at;
                while (d < -6.0f) d += 12.0f;
                while (d > 6.0f) d -= 12.0f;
                if (fm_fabsf(d) < best) {
                    best = fm_fabsf(d);
                    near_by = at + d;
                }
            }
            at = near_by;
        }
        while (S()->root * fm_exp2f(Q.key + at * (1.0f / 12.0f)) > 560.0f)       /* (never high: "very fast high notes ... a bit too much") */
            at -= 12.0f;
        arc *= 0.86f;
        i = sw + 2u + die(5);                                /* (behind the beat: it is in no hurry) */
        ep(at, arc, beat * 5.0f, i, 1u);
        if (s == 0u && b != 2u)
            ep(at - ((b & 1u) ? 4.0f : 9.0f), arc * 0.45f, beat * 5.0f, i + 1u, 0u);
    }
}
static void knock(uint32_t n, float amp, float hz, float secs, float side)       /* something blunt, through a ceiling */
{
    Q.k[n] = fm_minf(Q.k[n] + amp, 1.0f);
    Q.kd[n] = fm_expf(-1.0f / (secs * SN_SR));
    Q.khz[n] = hz;
    Q.pan[n] = side;
}
static COLD_FN void liminal_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    wander_init(&Q.age, 21.0f);
    wander_init(&Q.sway, 34.0f);
    tune_new();
    buzz_new();
    Q.pace = 2u;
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
static OWN_FN void liminal(void)
{
    static float bus[N2];
    uint32_t i, v;
    float dt = DT * E.rate, wow, dwow, f0, f1, cut, c, hc, gl, gr, lag, trem, level, near_;
    /* rooms: a door opens somewhere between us and it, or shuts */
    Q.room_t -= dt;
    if (Q.room_t <= 0.0f) {
        Q.door = Q.door < 0.4f || unit() < 0.25f ? span(0.45f, 1.0f) : span(0.06f, 0.26f);        /* (never shut twice running: it would be as good as gone) */
        Q.room_t = Q.door > 0.4f ? span(9.0f, 24.0f) : span(12.0f, 28.0f);
        if (Q.door < 0.3f && Q.open > 0.4f && unit() < 0.7f)
            knock(2, 0.24f, 62.0f, 0.16f, Q.side);           /* (and is heard to) */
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
    if (tick && ++Q.wait >= Q.pace) {                        /* (the pulse can be nine a second; the tune is in no hurry: a third of a second to its shortest step, or more) */
        Q.wait = 0u;
        if (Q.playing > 0.3f || Q.want > 0.5f)
            band();
        Q.step++;
        if (!(Q.step & 15u)) {
            Q.pace = E.beat > 6.2f ? 3u : E.beat > 3.1f ? 2u : 1u;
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
        uint32_t k;
        float fast, top = 0.0f;
        if (p->wait) {
            if (--p->wait)
                continue;
        } else if (p->top < 4e-4f) {
            p->top = 0.0f;
            continue;
        }
        p->t += DT;
        fast = DT / p->tau * (1.0f + 2.4f * fm_expf(-p->t * 4.0f));
        fast += p->t > p->hold ? DT / 0.11f : 0.0f;          /* (the damper) */
        for (k = 0; k < NPA; k++) {
            float g = p->now[k], d;
            uint32_t ph = p->ph[k], inc = p->inc[k];
            if (p->a[k] < 4e-5f && g < 4e-5f)
                continue;
            p->a[k] *= 1.0f - fm_minf(0.9f, fast * (k < 2u ? 1.0f + 0.35f * (float)k : 0.75f + 0.45f * (float)k));
            d = (p->a[k] - g) * (1.0f / (float)N2);          /* (a block to get there: a felt hammer) */
            for (i = 0; i < N2; i++) {
                g += d;
                bus[i] += g * isin(ph);
                ph += inc;
            }
            p->ph[k] = ph;
            p->now[k] = p->a[k];
            top += p->a[k];
        }
        p->top = top;
    }
    if (Q.ham > 1e-5f || Q.hams > 1e-5f)                     /* the felt itself, and the wood */
        for (i = 0; i < N2; i++) {
            Q.hams += (Q.ham - Q.hams) * 0.02f;
            Q.ham *= 0.9955f;
            Q.haml += ((2.0f * unit() - 1.0f) - Q.haml) * 0.16f;
            bus[i] += Q.hams * Q.haml;
        }
    else
        Q.ham = Q.hams = 0.0f;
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
    near_ = (0.86f + 0.86f * Q.open) * Q.playing;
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
        send_l[i] = a * (1.05f - 0.45f * Q.open);
        send_r[i] = b * (1.05f - 0.45f * Q.open);
    }
    for (i = 0; i < N2; i++) {
        air_l[i] = es_l[i] * (0.26f + 0.58f * Q.open);
        air_r[i] = es_r[i] * (0.26f + 0.58f * Q.open);
    }
    /* the lights: one an ear. Long there, long not; and as one comes on it catches, two or three times */
    Q.hum_t -= dt;
    if (Q.hum_t <= 0.0f) {
        i = die(2);
        Q.hum_to[i] = Q.hum_to[i] > 0.0f ? 0.0f : span(0.55f, 1.0f);
        Q.blink[i] = Q.hum_to[i] > 0.0f ? span(0.7f, 1.5f) : 0.0f;
        Q.hum_t = span(9.0f, 26.0f);
    }
    level = 0.0085f * faded(6u, 1.0f);
    for (v = 0; v < 2u; v++) {
        float g0 = Q.hum[v], d, to = Q.hum_to[v], hs = Q.hiss;
        uint32_t inc = (uint32_t)((MAINS2 + (v ? 0.37f : 0.0f)) * TURN);
        float *o = v ? near_r : near_l;
        if (Q.blink[v] > 0.0f) {
            Q.blink[v] -= DT;
            to *= isin((uint32_t)(Q.blink[v] * Q.blink[v] * 2.3f * 65536.0f) << 16) > 0.25f ? 0.7f : 0.0f;
        }
        Q.waver[v] += ((2.0f * unit() - 1.0f) * 0.5f - Q.waver[v]) * (DT / 0.12f);
        Q.hum[v] += (to * (1.0f + Q.waver[v]) - Q.hum[v]) * (DT / (Q.blink[v] > 0.0f ? 0.035f : to > Q.hum[v] ? 1.2f : 2.5f));
        if (g0 < 1e-4f && Q.hum[v] < 1e-4f)
            continue;
        d = (Q.hum[v] - g0) * (1.0f / FN);
        for (i = 0; i < N; i++) {
            uint32_t p = Q.hph[v], k = p >> 24;
            float a = (float)Q.buzz[k], n = 2.0f * unit() - 1.0f, y = isin(p);
            a = (a + ((float)Q.buzz[(k + 1u) & 255u] - a) * (float)(p >> 16 & 255u) * (1.0f / 256.0f)) * (1.0f / 32000.0f);
            hs += (n - hs) * 0.55f;
            g0 += d;
            o[i] += (a + (n - hs) * 0.16f * y * y) * g0 * level;
            Q.hph[v] += inc;
        }
        Q.hiss = hs;
    }
    /* upstairs */
    Q.walk_t -= DT;
    if (Q.walk_t <= 0.0f) {
        if (!Q.walks) {
            Q.walks = 6u + die(12);
            Q.walk_side = span(-0.8f, 0.8f);
            Q.walk_dt = span(0.58f, 0.74f);
        }
        knock(0, span(0.19f, 0.28f), Q.walks & 1u ? 74.0f : 82.0f, 0.075f, Q.walk_side);
        Q.walk_side = fm_clampf(Q.walk_side + 0.09f * (Q.turns & 1u ? 1.0f : -1.0f), -0.95f, 0.95f);
        Q.walks--;
        Q.walk_t = Q.walks ? Q.walk_dt * span(0.96f, 1.05f) : span(40.0f, 120.0f);
    }
    Q.thud_t -= dt;
    if (Q.thud_t <= 0.0f) {
        knock(2, span(0.14f, 0.28f), 58.0f, 0.18f, span(-0.9f, 0.9f));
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
