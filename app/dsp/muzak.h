/* SPDX-License-Identifier: MPL-2.0 */
/* LIFT (part of snail.c): in a lift, and what is played in lifts (lift.h is what is seen). (The owner's: "being on a lift and the numbers changing and having lift music and the doors opening on
 * different floors".)
 *
 *   MUSIC    each shell writes a tune of its own, in no hurry, over easy chords: a guitar with nylon strings, a bass, and either a vibraphone or a flute, taking turns. It comes out of one small
 *            speaker overhead. It means well. But the longer one rides the less it is what it was: a note of it is wrong and stays wrong, it plays a bar again, it runs a little slow, and when
 *            one looks up it is in another key
 *   THE LIFT a motor a long way up; the rails, now and then, in the shaft; a soft bell when it stops; the doors, on rollers
 *   FLOORS   when they open there is somewhere else out there, and it is larger than in here: heard as room, before anything in it is
 *
 * It leads, and the picture follows (view_t's lift). */
#ifdef TYPES
#define NLV 14u                          /* notes at once */
#define NLP 5u                           /* and the partials of each */
#define LTAPE 2048u
typedef struct { uint32_t ph[NLP], inc[NLP], wait, who; float a[NLP], now[NLP], tau, t, hold, top; } lv_t;
typedef struct {
    lv_t v[NLV];
    int16_t tape[LTAPE];
    int8_t tune[4][16], prog[2][4];      /* four times two bars of eighths: 127 nothing new, or steps of the scale */
    uint32_t tw, step, bar, wait, pace, again, ph, rides, floor, mph[3], bph[2], noise, fph[4], who;
    float left, key, gone, wow, wow2, reel, lp[3], hp[2], speed, motor, bell, bellg, door, doorn[2], doorg, rail, rails, railt, raillp, open, out, surf, outg, outlp[2], fg[2], air;
    walk_t age;
    float bus[N];
} lift_t;
#else
#define Q one.lift
static COLD_FN void lift_tune(void)
{
    static const uint8_t CELL[7][8] = {{0, 3, 6, 10, 16}, {2, 4, 6, 8, 11, 16}, {0, 4, 6, 9, 12, 16}, {1, 3, 6, 8, 16}, {0, 3, 4, 7, 10, 12, 16}, {2, 6, 8, 16}, {0, 6, 16}};
    uint32_t b, i, c0 = die(5), c1 = die(5);
    int32_t at = 4 + (int32_t)die(3);
    for (b = 0; b < 4u; b++) {
        const uint8_t *c = CELL[b == 0u || b == 2u ? c0 : b == 1u ? c1 : 6u];
        for (i = 0; i < 16u; i++)
            Q.tune[b][i] = 127;
        for (i = 0; i < 8u && c[i] < 16u; i++) {
            at += unit() < 0.22f ? (at > 5 ? -4 : 3) : at > 9 ? -1 : at < 1 ? 1 : unit() < 0.45f ? 1 : -1;
            Q.tune[b][c[i]] = (int8_t)at;
        }
    }
    for (b = 0; b < 2u; b++) {
        const uint32_t r = die(6);
        for (i = 0; i < 4u; i++)
            Q.prog[b][i] = EASY_ROUND[r][i];
    }
}
/* a note: 0 the guitar, 1 the bass, 2 the vibraphone, 3 the flute */
static COLD_FN void lift_note(uint32_t who, float semis, float vel, float secs, uint32_t late)
{
    static const float RATIO[4][NLP] = {{1.0f, 2.001f, 3.003f, 4.007f, 5.012f}, {1.0f, 2.0f, 3.0f, 4.0f, 0.0f}, {1.0f, 3.98f, 9.9f, 1.003f, 0.0f}, {1.0f, 2.0f, 3.0f, 0.0f, 0.0f}};
    static const float LOUD[4][NLP] = {{0.60f, 0.42f, 0.16f, 0.09f, 0.05f}, {0.80f, 0.34f, 0.12f, 0.05f, 0.0f}, {0.42f, 0.10f, 0.015f, 0.30f, 0.0f}, {0.50f, 0.085f, 0.03f, 0.0f, 0.0f}};
    static const float TAU[4] = {0.46f, 0.62f, 1.10f, 9.0f};
    lv_t *v = 0;
    float lo = 1e9f, hz = S()->root * fm_exp2f(Q.key + semis * (1.0f / 12.0f));
    uint32_t i;
    for (i = 0; i < NLV; i++) {
        const float e = Q.v[i].wait ? 9.0f : Q.v[i].top;
        if (e < lo) {
            lo = e;
            v = &Q.v[i];
        }
    }
    if (!v || lo > 0.03f)
        return;
    v->top = 0.0f;
    v->who = who;
    for (i = 0; i < NLP; i++) {
        const float f = hz * RATIO[who][i];
        v->ph[i] = 0u;
        v->inc[i] = (uint32_t)(f * turn);
        v->a[i] = f > 4600.0f || f < 20.0f ? 0.0f : vel * LOUD[who][i];
        v->now[i] = 0.0f;
        v->top += v->a[i];
    }
    v->tau = TAU[who] * (who == 3u ? 1.0f : fm_sqrtf(240.0f / hz));
    v->t = 0.0f;
    v->hold = secs;
    v->wait = late + 1u;
    tell(who == 1u ? 2u : who ? 1u : 0u, hz, 0.55f * vel, secs * 0.8f);
}
static void lift_band_(void)                         /* once an eighth: what they play. The guitar leans off the beat, as they do in Rio */
{
    static const uint16_t STRUM = 1u << 0 | 1u << 3 | 1u << 6 | 1u << 10 | 1u << 13;
    const uint32_t s = Q.step & 15u, b = Q.bar & 3u, round_n = (Q.bar >> 2) % 4u, second = s >> 3;
    const int8_t *c = EASY[(uint32_t)Q.prog[round_n == 2u][b]];
    const float beat = (float)Q.pace / fm_maxf(E.beat, 2.0f);
    uint32_t i;
    float at;
    if (STRUM >> s & 1u)
        for (i = 1; i < 5u; i++) {
            at = (float)c[i] + 24.0f;
            while (at > 43.0f) at -= 12.0f;
            while (at < 31.0f) at += 12.0f;
            lift_note(0u, at, (s ? 0.20f : 0.25f) + 0.05f * unit(), beat * 2.6f, (i - 1u) * 1u + die(2));
        }
    if (s == 0u || s == 8u || s == 7u || s == 15u) {         /* and the bass: one, five, and the step before each */
        at = (float)c[0] + 12.0f + ((second ^ (s == 7u || s == 15u)) ? 7.0f : 0.0f);
        while (at > 21.0f) at -= 12.0f;
        lift_note(1u, at, s & 7u ? 0.26f : 0.42f, beat * (s & 7u ? 0.9f : 5.5f), die(2));
    }
    i = (uint32_t)Q.tune[b][s];
    if ((int32_t)(int8_t)i != 127 && round_n != 3u) {        /* (the last time round it is left out) */
        const uint32_t who = 2u + (Q.who ^ (round_n == 2u));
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
        while (S()->root * fm_exp2f(Q.key + at * (1.0f / 12.0f)) > 800.0f)
            at -= 12.0f;
        for (i = 1; i < 8u && s + i < 16u && Q.tune[b][s + i] == 127; i++)
            ;
        lift_note(who, at, (who == 3u ? 0.30f : 0.44f) * (0.85f + 0.2f * unit()), beat * (float)i * 0.94f, 1u + die(4));
        if (who == 2u && !(s & 3u) && unit() < 0.4f)
            lift_note(2u, at - (b & 1u ? 4.0f : 5.0f), 0.20f, beat * 3.0f, 2u + die(4));
    }
}
static void lift_ph(uint32_t ph)
{
    static const float LAST[5] = {15.0f, 2.6f, 2.8f, 12.0f, 2.8f};
    Q.ph = ph;
    Q.left = LAST[ph] * (ph == 0u ? span(0.8f, 1.5f) : ph == 3u ? span(0.8f, 1.35f) : 1.0f);
    if (ph == 0u) {                                          /* off again, and it is a little less what it was */
        const float odd = fm_clampf(((float)Q.rides - 1.0f) * 0.08f, 0.0f, 1.0f);
        Q.rides++;
        if (Q.rides > 19u) {                                 /* (and in the end it is a lift in a building again) */
            Q.rides = 1u;
            Q.gone = Q.key = 0.0f;
            lift_tune();
            Q.who ^= 1u;
        } else if (Q.rides > 2u) {
            uint32_t n, b, s, k;
            for (n = 0; n < 1u + (Q.rides > 8u); n++) {
                b = die(4);
                s = die(16);
                for (k = 0; k < 16u && Q.tune[b][s] == 127; k++)
                    s = (s + 1u) & 15u;
                if (Q.tune[b][s] != 127)
                    Q.tune[b][s] = (int8_t)(Q.tune[b][s] + (die(2) ? 1 : -1) * (int32_t)(1u + die(3)));
            }
            Q.gone = odd;
            if (unit() < 0.35f + 0.3f * odd)                 /* (another key: a step away. It is done in the dark, between two notes) */
                Q.key = fm_clampf(Q.key + (die(2) ? 1.0f : -1.0f) * (1.0f / 12.0f), -0.26f, 0.26f);
        }
        Q.floor++;
    }
    if (ph == 2u) {                                          /* it has stopped: the bell */
        Q.bell = 0.034f * faded(3u, 1.0f);
        Q.surf = unit();
        clangs++;
    }
    if (ph == 2u || ph == 4u)
        Q.door = 1.0f;
}
static void lift_begin(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    wander_init(&Q.age, 19.0f);
    lift_tune();
    Q.who = die(2);
    Q.pace = 1u;
    Q.reel = 300.0f;
    Q.noise = rnd() | 1u;
    lift_ph(0u);
    Q.left = span(11.0f, 15.0f);
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
}
static OWN_FN void lift_run(void)
{
    float *const bus = Q.bus;
    const float dt = DT * E.rate;
    const shell_t *s = S();
    uint32_t i, v;
    float to, wow, dw, f, c, h, spk, trem, inside;
    /* ---- the lift */
    Q.left -= dt;
    if (Q.left <= 0.0f)
        lift_ph((Q.ph + 1u) % 5u);
    to = Q.ph == 2u ? 0.55f : Q.ph == 3u ? 1.0f : 0.0f;
    Q.open += (to - Q.open) * (DT / 0.8f);
    Q.speed += ((Q.ph == 0u ? 1.0f : Q.ph == 1u ? 0.25f : 0.0f) - Q.speed) * (DT / 0.9f);
    /* ---- the band */
    if (tick && ++Q.wait >= Q.pace) {
        Q.wait = 0u;
        lift_band_();
        Q.step++;
        if (!(Q.step & 15u)) {
            Q.pace = E.beat > 5.4f ? 2u : 1u;
            if (Q.again)
                Q.again--;
            else {
                Q.bar++;
                if (unit() < 0.22f * Q.gone)                 /* (the same two bars, again) */
                    Q.again = 1u + die(3);
            }
        }
    }
    for (i = 0; i < N; i++)
        bus[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    Q.wow2 += DT * 4.7f;
    Q.wow2 -= fm_floorf(Q.wow2);
    trem = isin((uint32_t)(Q.wow2 * 65536.0f) << 16);
    for (v = 0; v < NLV; v++) {
        lv_t *p = &Q.v[v];
        uint32_t k;
        float top = 0.0f, fast;
        if (p->wait) {
            if (--p->wait)
                continue;
        } else if (p->top < 4e-4f) {
            p->top = 0.0f;
            continue;
        }
        p->t += DT;
        fast = DT / p->tau + (p->t > p->hold ? DT / (p->who == 2u ? 0.35f : p->who == 3u ? 0.09f : 0.07f) : 0.0f);
        for (k = 0; k < NLP; k++) {
            float g = p->now[k], d, want;
            uint32_t ph = p->ph[k], inc = p->inc[k];
            if (p->a[k] < 4e-5f && g < 4e-5f)
                continue;
            p->a[k] *= 1.0f - fm_minf(0.9f, fast * (p->who == 2u ? (k == 1u ? 5.0f : k == 2u ? 14.0f : 1.0f) : p->who == 3u ? 1.0f : 1.0f + 0.7f * (float)k));
            want = p->a[k] * (p->who == 2u ? 1.0f + 0.28f * trem : p->who == 3u ? (1.0f + 0.10f * trem) * fm_minf(1.0f, p->t * 14.0f) : 1.0f);
            if (p->who == 3u)
                inc = (uint32_t)((float)inc * (1.0f + 0.0035f * trem * fm_minf(1.0f, p->t * 2.0f)));
            d = (want - g) * (1.0f / FN);
            for (i = 0; i < N; i++) {
                g += d;
                bus[i] += g * isin(ph);
                ph += inc;
            }
            p->ph[k] = ph;
            p->now[k] = want;
            top += p->a[k];
        }
        p->top = top;
    }
    /* ---- out of a small speaker overhead: a tape somewhere, that doesn't run quite true; no bottom, no top, and it doesn't care to be loud */
    Q.wow += DT * 0.42f;
    Q.wow -= fm_floorf(Q.wow);
    wow = 300.0f + (20.0f + 110.0f * Q.gone) * isin((uint32_t)(Q.wow * 65536.0f) << 16) + (0.4f + 2.2f * Q.gone) * trem + 120.0f * Q.gone * wander(&Q.age);
    dw = fm_clampf(wow - Q.reel, -2.0f, 2.0f) * (1.0f / FN);
    f = Q.reel;
    Q.reel += dw * FN;
    c = (3100.0f - 1300.0f * Q.gone) * (FM_TWO_PI / SN_SR);
    c = c / (1.0f + c);
    h = 300.0f * (FM_TWO_PI / SN_SR);
    inside = 1.0f - 0.35f * Q.open;
    for (i = 0; i < N; i++) {
        const uint32_t w = Q.tw++ & (LTAPE - 1u);
        float x = fm_clampf(bus[i] * 0.62f, -1.3f, 1.3f), q, a, y;
        uint32_t k;
        x -= x * x * x * 0.17f;
        Q.tape[w] = (int16_t)(int32_t)(x * 22000.0f);
        f += dw;
        q = (float)w - f;
        q += q < 0.0f ? (float)LTAPE : 0.0f;
        k = (uint32_t)(int32_t)q;
        a = (float)Q.tape[k & (LTAPE - 1u)];
        a = (a + ((float)Q.tape[(k + 1u) & (LTAPE - 1u)] - a) * (q - (float)(int32_t)k)) * (1.0f / 22000.0f);
        Q.lp[0] += (a - Q.lp[0]) * c;
        Q.lp[1] += (Q.lp[0] - Q.lp[1]) * c;
        Q.hp[0] += (Q.lp[1] - Q.hp[0]) * h;
        spk = Q.lp[1] - 0.80f * Q.hp[0];
        /* (the walls are a step away each side: it is a little box) */
        y = (float)Q.tape[(w - 23u) & (LTAPE - 1u)] * (1.0f / 22000.0f);
        Q.lp[2] += (y - Q.lp[2]) * 0.20f;
        near_l[i] += inside * (0.80f * spk + 0.10f * Q.lp[2]);
        near_r[i] += inside * (0.76f * spk - 0.07f * Q.lp[2]);
        send_l[i] = spk * (0.12f + 0.30f * Q.open);
        send_r[i] = spk * (0.12f + 0.30f * Q.open);
    }
    /* ---- the motor: two low notes, a hair apart, that come up as it goes; and the rails */
    {
        const float m0 = Q.motor, m1 = 0.030f * Q.speed * faded(5u, 1.0f), d = (m1 - m0) * (1.0f / FN), hz = 49.0f;
        const uint32_t a = (uint32_t)(hz * TURN), b = (uint32_t)((hz + 0.7f) * TURN), e = (uint32_t)(hz * 3.0f * TURN);
        float g = m0;
        Q.railt -= DT * Q.speed;
        if (Q.railt <= 0.0f) {
            Q.railt = 1.9f;
            Q.rail = span(0.05f, 0.085f) * fm_minf(1.0f, Q.speed * 1.5f);
        }
        if (g > 1e-6f || m1 > 1e-6f)
            for (i = 0; i < N; i++) {
                const float t3 = 0.16f * isin(Q.mph[2]);
                g += d;
                near_l[i] += g * (isin(Q.mph[0]) + t3);
                near_r[i] += g * (isin(Q.mph[1]) + t3);
                Q.mph[0] += a;
                Q.mph[1] += b;
                Q.mph[2] += e;
            }
        Q.motor = m1;
    }
    /* ---- the bell, and the doors, and the rails: nothing with an edge */
    {
        const uint32_t a = (uint32_t)(s->root * 12.0f * TURN), b = (uint32_t)(s->root * 16.02f * TURN);
        const float fall = fm_expf(-1.0f / (0.85f * SN_SR));
        const float dg = 0.030f * (Q.ph == 2u || Q.ph == 4u ? smooth(fm_clampf(Q.left * 0.7f, 0.0f, 1.0f)) * smooth(fm_clampf((2.8f - Q.left) * 1.4f, 0.0f, 1.0f)) : 0.0f) * faded(6u, 1.0f), side = Q.ph == 4u ? 1.0f - Q.open : Q.open;
        for (i = 0; i < N; i++) {
            float x, y, n;
            Q.noise = Q.noise * 1664525u + 1013904223u;
            n = (float)(int32_t)Q.noise * (1.0f / 2147483648.0f);
            if (Q.bell > 1e-6f || Q.bellg > 1e-6f) {
                Q.bellg += (Q.bell - Q.bellg) * 0.006f;
                Q.bell *= fall;
                x = Q.bellg * (isin(Q.bph[0]) + 0.45f * isin(Q.bph[1]));
                Q.bph[0] += a;
                Q.bph[1] += b;
                near_l[i] += x * 0.75f;
                near_r[i] += x * 0.65f;
                send_l[i] += x * 0.8f;
                send_r[i] += x * 0.8f;
            }
            Q.doorg += (dg - Q.doorg) * 0.0008f;
            Q.doorn[0] += (n - Q.doorn[0]) * 0.05f;
            Q.doorn[1] += (Q.doorn[0] - Q.doorn[1]) * 0.05f;
            y = Q.doorg * (Q.doorn[1] * 5.0f);
            near_l[i] += y * (1.0f - 0.4f * side * Q.doorn[0]);
            near_r[i] += y * (1.0f + 0.4f * side * Q.doorn[0]);
            Q.rails += (Q.rail - Q.rails) * 0.02f;
            Q.rail *= 0.9975f;
            Q.raillp += (n - Q.raillp) * 0.07f;
            x = Q.rails * (Q.raillp * 1.1f);
            near_l[i] += x * 0.3f;
            near_r[i] += x * 0.3f;
            send_l[i] += x * 1.3f;
            send_r[i] += x * 1.3f;
        }
        Q.bell = fm_flush(Q.bell);
        Q.bellg = fm_flush(Q.bellg);
        Q.rail = fm_flush(Q.rail);
        Q.rails = fm_flush(Q.rails);
    }
    /* ---- out there: how large it is; and two long notes of the key, a fifth apart, as if somebody had left them on */
    Q.out += DT * 0.11f;
    Q.out -= fm_floorf(Q.out);
    {
        const float g0 = Q.outg, g1 = 0.034f * Q.open * Q.open * faded(7u, 1.0f), d = (g1 - g0) * (1.0f / FN), swell = 0.6f + 0.4f * isin((uint32_t)(Q.out * 65536.0f) << 16);
        const float r = s->root * fm_exp2f(Q.key + (float)((Q.floor * 5u) % 12u) * (1.0f / 12.0f)), cut = 0.035f + 0.05f * Q.surf * swell;
        const uint32_t a = (uint32_t)(r * 2.0f * TURN), b = (uint32_t)((r * 2.0f + 0.31f) * TURN), e = (uint32_t)(r * 3.0f * TURN);
        float g = g0;
        if (g0 > 1e-6f || g1 > 1e-6f)
            for (i = 0; i < N; i++) {
                float n, x;
                Q.noise = Q.noise * 1664525u + 1013904223u;
                n = (float)(int32_t)Q.noise * (1.0f / 2147483648.0f);
                g += d;
                Q.outlp[0] += (n - Q.outlp[0]) * cut;
                Q.outlp[1] += (n * (i & 1u ? 1.0f : -1.0f) - Q.outlp[1]) * cut;
                x = 0.45f * isin(Q.fph[2]);
                far_l[i] += g * (isin(Q.fph[0]) + x + Q.outlp[0] * (0.7f + 1.4f * Q.surf) * swell);
                far_r[i] += g * (isin(Q.fph[1]) + x + Q.outlp[1] * (0.7f + 1.4f * Q.surf) * swell);
                send_l[i] += g * isin(Q.fph[0]) * 0.8f;
                send_r[i] += g * isin(Q.fph[1]) * 0.8f;
                Q.fph[0] += a;
                Q.fph[1] += b;
                Q.fph[2] += e;
            }
        Q.outg = g1;
    }
    E.sync += (0.35f + 0.4f * Q.open - E.sync) * (DT / 2.0f);
}
#undef Q
#endif
