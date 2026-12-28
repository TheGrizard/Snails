/* SPDX-License-Identifier: MPL-2.0 */
/* NIGHT SHIFT (part of snail.c): what is heard in the room where the cameras are looked at (watch.h). (The owner's: "eerie bleak horror", "it needs to be scary", "footsteps
 * something quite gentle please".)
 *
 *   MAINS    the hum of the place, hardly there: a low note and its octaves, one ear's a pulse above the other's
 *   TUNE     something that plays by itself on another floor: twelve steps of a slow waltz, on steel tines, off a worn tape, through a ceiling. It goes round. It is the
 *            same game as the pictures: when it comes round again a note of it may be somewhere else, or gone. When hardly any are left it stops; and after a while it
 *            begins again, all of it, as if nothing had been the matter
 *   DREAD    as one room becomes another, two or three low notes too near to each other come up under it, and go
 *   KNOCK    something is put down, somewhere else in the building; soft, and a long way off. (On the screen, the next room that has been seen before isn't quite as it was)
 *   STEPS    somebody walks about upstairs, in socks. They stop. Now and then there is one more
 *   NOTHING  and now and then all of it stops, but for the mains, for longer than is comfortable
 *
 * Nobody speaks, nothing slides, and nothing is ever sudden */
#ifdef TYPES
#define NTINE 6u
#define NTHUD 5u
#define NDREAD 3u
typedef struct { uint32_t ph[3], inc[3]; float a[3], now[3], tau, t, l, r; } tine_t;
typedef struct { uint32_t ph[3], inc[3]; float a, now, t, tau, l, r, send, wait; } thud_t;
typedef struct {
    tine_t v[NTINE];
    thud_t k[NTHUD];
    struct { uint32_t ph[2], inc[2]; float g, a; } d[NDREAD];
    int8_t first[12], tune[12];
    uint8_t late[12];
    uint32_t hum[8], turns, breaths, step, count, round, rest, left, walk, wander_seed;
    float key, dread_t, knock_t, walk_t, walk_dt, walk_side, still_t, still, wow1, wow2, open, lp[4], hp[2], drop, drop_t, humg, dreadg;
    walk_t sway, door;
} night_t;
#else
#define Q one.night
static void night_tune(void)                                 /* a waltz: down in the first bar, up in the second, the first again, and home. 127: nothing */
{
    static const int8_t MINOR[7] = {0, 2, 3, 5, 7, 8, 11};
    static const uint8_t BEATS[5] = {7, 5, 7, 4, 3};         /* (which of the three are played) */
    int32_t at = 4 + (int32_t)die(4), i, b, bars[4][3];
    for (b = 0; b < 4; b++)
        for (i = 0; i < 3; i++) {
            bars[b][i] = 127;
            if (b == 2 && i < 2 && die(4)) {
                bars[2][i] = bars[0][i];
                continue;
            }
            if (!(BEATS[b == 3 ? 3u + die(2) : die(3)] >> (2 - i) & 1) && i)
                continue;
            at += (b & 1 ? 1 : -1) * (1 + (int32_t)die(2)) * (die(4) ? 1 : -1);
            at = at > 9 ? 6 : at < -2 ? 1 : at;
            at = b == 3 && i == 0 ? (die(3) ? 0 : 2) : at;
            bars[b][i] = MINOR[(at + 14) % 7] + 12 * ((at + 14) / 7 - 2);
        }
    for (i = 0; i < 12; i++) {
        Q.first[i] = Q.tune[i] = (int8_t)bars[i / 3][i % 3];
        Q.late[i] = 0u;
    }
}
static void tine(float semis, float vel, float side)
{
    tine_t *v = &Q.v[0];
    float lo = 1e9f, hz = S()->root * fm_exp2f(3.0f + Q.key + semis * (1.0f / 12.0f));
    uint32_t i;
    for (i = 0; i < NTINE; i++)
        if (Q.v[i].now[0] < lo && Q.v[i].t > 0.05f) {
            lo = Q.v[i].now[0];
            v = &Q.v[i];
        }
    v->inc[0] = (uint32_t)(hz * turn);
    v->inc[1] = (uint32_t)((hz * 1.003f + 0.4f) * turn);     /* (two tines to a note, that were in tune once) */
    v->inc[2] = (uint32_t)(hz * 5.42f > 4200.0f ? hz * 2.76f * turn : hz * 5.42f * turn);
    for (i = 0; i < 3u; i++)
        if (lo < 1e-4f)
            v->ph[i] = 0u;
    v->a[0] = vel;
    v->a[1] = vel * 0.6f;
    v->a[2] = vel * 0.10f;
    v->tau = 1.9f * fm_sqrtf(400.0f / hz);
    v->t = 0.0f;
    v->l = 0.72f - 0.35f * side;
    v->r = 0.72f + 0.35f * side;
    tell(0u, hz, 0.35f * vel, 1.4f);
}
static void thud(float hz, float a, float tau, float side, float far_, float wait)
{
    uint32_t i, j;
    for (i = 0; i < NTHUD; i++)
        if (Q.k[i].a <= 0.0f) {
            thud_t *k = &Q.k[i];
            const ear_t h = head(900.0f, side);
            for (j = 0; j < 3u; j++)
                k->ph[j] = 0u;
            k->inc[0] = (uint32_t)(hz * TURN);
            k->inc[1] = (uint32_t)(hz * 2.31f * TURN);
            k->inc[2] = (uint32_t)(hz * 4.17f * TURN);
            k->a = a;
            k->tau = tau;
            k->t = 0.0f;
            k->now = 0.0f;
            k->l = h.l;
            k->r = h.r;
            k->send = far_;
            k->wait = wait;
            return;
        }
}
static void night_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    while (S()->root * fm_exp2f(Q.key) > 58.0f)
        Q.key -= 1.0f / 12.0f;
    night_tune();
    wander_init(&Q.sway, 23.0f);
    wander_init(&Q.door, 14.0f);
    for (i = 0; i < NTINE; i++)
        Q.v[i].t = 9.0f;
    Q.knock_t = span(24.0f, 32.0f);
    Q.walk_t = span(40.0f, 60.0f);
    Q.still_t = span(100.0f, 150.0f);
    Q.still = 1.0f;
    Q.drop = 1.0f;
    Q.drop_t = 9.0f;
    Q.rest = 3u;
    Q.dread_t = 99.0f;
}
/* when the tune has been round: something about it is different */
static void night_round(void)
{
    uint32_t i, n, many = 0u;
    Q.round++;
    for (i = 0; i < 12u; i++)
        many += Q.tune[i] != 127;
    if (many <= 3u) {                                        /* there is hardly any of it left */
        Q.rest = 24u + die(16);
        for (i = 0; i < 12u; i++) {
            Q.tune[i] = Q.first[i];
            Q.late[i] = 0u;
        }
        Q.round = 0u;
        if (!die(3))
            night_tune();
        return;
    }
    if (Q.round < 2u || unit() < 0.22f)
        return;
    for (n = 0; n < 9u; n++) {
        i = die(12);
        if (Q.tune[i] == 127)
            continue;
        if (unit() < 0.42f)
            Q.tune[i] = 127;                                 /* gone */
        else if (unit() < 0.5f) {                            /* somewhere else: next door, in time, or a step off, in tune */
            const uint32_t j = (i + 1u) % 12u;
            if (Q.tune[j] != 127)
                continue;
            Q.tune[j] = Q.tune[i];
            Q.tune[i] = 127;
        } else if (unit() < 0.6f)
            Q.tune[i] = (int8_t)(Q.tune[i] + (die(2) ? 1 : -1));
        else
            Q.late[i] = (uint8_t)(1u + die(2));
        return;
    }
}
static void night(void)
{
    const float dt = DT * E.rate, root = S()->root * fm_exp2f(Q.key);
    float tl[N], tr[N], x, cut, wow, still_to;
    uint32_t i, n, j;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = tl[i] = tr[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    /* ---- nothing */
    Q.still_t -= dt;
    if (Q.still_t < -15.0f)
        Q.still_t = span(110.0f, 190.0f);
    still_to = Q.still_t < 0.0f ? 0.0f : 1.0f;
    Q.still += (still_to - Q.still) * (DT / 1.6f);
    /* ---- it is time for the next room: every other breath */
    if (inhale && ++Q.breaths % 2u == 0u) {
        static const float NEAR_[4][3] = {{0.0f, 1.0f, 7.0f}, {-4.0f, 0.0f, 6.0f}, {-2.0f, 5.0f, 6.0f}, {0.0f, 3.0f, 11.0f}};
        const uint32_t w = die(4);
        Q.turns++;
        Q.dread_t = 0.0f;
        Q.dreadg = span(0.6f, 1.0f);
        for (n = 0; n < NDREAD; n++) {
            const float hz = root * fm_exp2f(1.0f + NEAR_[w][n] * (1.0f / 12.0f));
            Q.d[n].a = faded(2u, n ? 0.115f : 0.170f) * (0.5f + 0.5f * fm_minf(1.0f, E.age * 0.01f));
            if (Q.d[n].g < 1e-4f) {
                Q.d[n].inc[0] = (uint32_t)(hz * turn);
                Q.d[n].inc[1] = (uint32_t)((hz + 0.31f + 0.13f * (float)n) * turn);
            }
        }
        tell(2u, root * 2.0f, 0.3f, 6.0f);
        bursts += Q.turns % 5u == 0u;
    }
    Q.dread_t += DT;
    for (n = 0; n < NDREAD; n++) {
        const float at = Q.dread_t - 0.8f * (float)n, to = at <= 0.0f ? 0.0f : Q.d[n].a * Q.dreadg * Q.still * (at < 3.4f ? smooth(at / 3.4f) : fm_expf(-(at - 3.4f) * 0.34f));
        const float *t = S()->tab[0];
        float g = Q.d[n].g, d = (to - g) * (1.0f / FN);
        uint32_t a = Q.d[n].ph[0], b = Q.d[n].ph[1];
        if (g < 1e-5f && to < 1e-5f) {
            Q.d[n].g = 0.0f;
            continue;
        }
        for (i = 0; i < N; i++) {
            float u, v;
            g += d;
            u = (isin(a) * 0.8f + look(t, a) * 0.3f) * g;
            v = (isin(b) * 0.8f + look(t, b) * 0.3f) * g;
            near_l[i] += u;
            near_r[i] += v;
            send_l[i] += u * 0.5f;
            send_r[i] += v * 0.5f;
            a += Q.d[n].inc[0];
            b += Q.d[n].inc[1];
        }
        Q.d[n].ph[0] = a;
        Q.d[n].ph[1] = b;
        Q.d[n].g = to;
    }
    /* ---- the tune: a step every four pulses */
    if (tick && ++Q.count >= 4u) {
        Q.count = 0u;
        if (Q.rest)
            Q.rest--;
        else {
            const int8_t s = Q.tune[Q.step];
            if (s != 127 && Q.still > 0.5f)
                Q.left = (uint32_t)Q.late[Q.step] + 1u;
            if (++Q.step >= 12u) {
                Q.step = 0u;
                Q.rest = Q.round > 2u && !die(4) ? 14u + die(14) : 3u;         /* (and sometimes it isn't there for a while) */
                night_round();
            }
        }
    }
    if (Q.left && tick && --Q.left == 0u) {
        const uint32_t at = (Q.step + 11u) % 12u;
        const int8_t s = Q.tune[at] != 127 ? Q.tune[at] : Q.first[at];
        if (s != 127)
            tine((float)s, faded(0u, (at % 3u ? 0.22f : 0.29f)) * span(0.85f, 1.1f), 0.5f * wander(&Q.sway));
    }
    Q.wow1 += DT * 0.61f;
    Q.wow1 -= fm_floorf(Q.wow1);
    Q.wow2 += DT * 0.083f;
    Q.wow2 -= fm_floorf(Q.wow2);
    wow = 1.0f + 0.0011f * isin((uint32_t)(Q.wow1 * 65535.0f) << 16) + 0.0016f * isin((uint32_t)(Q.wow2 * 65535.0f) << 16);
    for (n = 0; n < NTINE; n++) {
        tine_t *v = &Q.v[n];
        v->t += DT;
        if (v->a[0] <= 0.0f && v->now[0] < 1e-5f)
            continue;
        for (j = 0; j < 3u; j++) {
            const float to = v->t < 0.012f ? v->a[j] * 0.5f : v->a[j] * fm_expf(-(v->t - 0.012f) / (v->tau * (j == 2u ? 0.12f : 1.0f)));
            float g = v->now[j], d = (to - g) * (1.0f / FN);
            const uint32_t inc = (uint32_t)((float)v->inc[j] * wow);
            uint32_t p = v->ph[j];
            for (i = 0; i < N; i++) {
                const float o = isin(p) * (g += d);
                tl[i] += o * v->l;
                tr[i] += o * v->r;
                p += inc;
            }
            v->ph[j] = p;
            v->now[j] = to;
        }
        if (v->now[0] < 2e-5f)
            v->a[0] = v->a[1] = v->a[2] = 0.0f;
    }
    /* the tape lets go of it for a moment; and what is left of it on this side of a ceiling. A door up there opens a little, and shuts */
    Q.drop_t -= dt;
    if (Q.drop_t <= 0.0f) {
        Q.drop_t = Q.drop < 0.9f ? span(5.0f, 17.0f) : span(0.15f, 0.5f);
        Q.drop = Q.drop < 0.9f ? 1.0f : span(0.15f, 0.6f);
    }
    Q.open += (fm_clampf(0.40f + 0.35f * wander(&Q.door), 0.05f, 0.8f) - Q.open) * (DT / 1.5f);
    cut = 0.20f + 0.34f * Q.open;
    x = (0.55f + 0.6f * Q.open) * Q.still;
    for (i = 0; i < N; i++) {
        float l, r;
        Q.lp[2] += (Q.drop - Q.lp[2]) * 0.0016f;
        Q.lp[0] += (tl[i] * Q.lp[2] - Q.lp[0]) * cut;
        Q.lp[1] += (tr[i] * Q.lp[2] - Q.lp[1]) * cut;
        Q.hp[0] += (Q.lp[0] - Q.hp[0]) * 0.09f;
        Q.hp[1] += (Q.lp[1] - Q.hp[1]) * 0.09f;
        l = (Q.lp[0] - Q.hp[0]) * x;
        r = (Q.lp[1] - Q.hp[1]) * x;
        near_l[i] += l * 0.36f;
        near_r[i] += r * 0.36f;
        send_l[i] += l * 0.62f;
        send_r[i] += r * 0.62f;
    }
    /* ---- something is put down */
    Q.knock_t -= dt;
    if (Q.knock_t <= 0.0f) {
        const float side = span(-0.95f, 0.95f), hz = span(58.0f, 84.0f), a = span(0.30f, 0.46f) * faded(3u, 1.0f);
        thud(hz, a, 0.16f, side, 1.5f, 0.0f);
        if (unit() < 0.45f)                                  /* (it was heavy: the other end of it) */
            thud(hz * 1.12f, a * 0.55f, 0.13f, side, 1.5f, span(0.22f, 0.42f));
        tell(1u, hz * 2.0f, 0.4f, 0.4f);
        clangs++;
        Q.knock_t = span(13.0f, 30.0f) / fm_clampf(crowd(), 0.6f, 1.8f);
    }
    /* ---- somebody, upstairs */
    Q.walk_t -= dt;
    if (Q.walk_t <= 0.0f) {
        if (!Q.walk) {
            Q.walk = 4u + die(6);
            Q.walk_side = span(-0.9f, 0.9f);
            Q.walk_dt = span(0.62f, 0.84f);
            Q.wander_seed = die(2);
        }
        thud(span(66.0f, 76.0f), span(0.085f, 0.125f) * faded(4u, 1.0f), 0.085f, Q.walk_side, 0.9f, 0.0f);
        Q.walk_side = fm_clampf(Q.walk_side + (Q.wander_seed ? 0.17f : -0.17f), -1.0f, 1.0f);
        Q.walk--;
        Q.walk_t = Q.walk > 1u ? Q.walk_dt * span(0.92f, 1.10f) : Q.walk == 1u ? (die(2) ? span(3.0f, 5.5f) : Q.walk_dt) : span(38.0f, 85.0f);        /* (and then, sometimes, one more) */
    }
    for (n = 0; n < NTHUD; n++) {
        thud_t *k = &Q.k[n];
        float to, g, d;
        if (k->a <= 0.0f)
            continue;
        if (k->wait > 0.0f) {
            k->wait -= DT;
            continue;
        }
        k->t += DT;
        to = k->t < 0.024f ? k->a * smooth(k->t * (1.0f / 0.024f)) : k->a * fm_expf(-(k->t - 0.024f) / k->tau);
        g = k->now;
        d = (to - g) * (1.0f / FN);
        for (i = 0; i < N; i++) {
            float o;
            g += d;
            o = (isin(k->ph[0]) + 0.36f * isin(k->ph[1]) * g / k->a + 0.10f * isin(k->ph[2]) * g * g / (k->a * k->a)) * g;
            for (j = 0; j < 3u; j++)
                k->ph[j] += k->inc[j];
            near_l[i] += o * k->l * 0.5f;
            near_r[i] += o * k->r * 0.5f;
            send_l[i] += o * k->l * k->send;
            send_r[i] += o * k->r * k->send;
        }
        k->now = to;
        if (to < 2e-5f)
            k->a = 0.0f;
    }
    /* ---- the mains */
    {
        static const float PART[4] = {1.0f, 0.42f, 0.22f, 0.10f};
        const float to = faded(5u, 0.024f) * fm_minf(1.0f, E.age * 0.15f) * (0.8f + 0.2f * E.tide), d = (to - Q.humg) * (1.0f / FN), hz = 50.0f;
        for (n = 0; n < 4u; n++) {
            const uint32_t a = (uint32_t)(hz * (float)(n + 1u) * 1.0f * TURN), b = (uint32_t)((hz * (float)(n + 1u) + (n == 1u ? E.beat : 0.07f * (float)n)) * TURN);
            float g = Q.humg;
            for (i = 0; i < N; i++) {
                g += d;
                near_l[i] += isin(Q.hum[2u * n]) * g * PART[n];
                near_r[i] += isin(Q.hum[2u * n + 1u]) * g * PART[n];
                Q.hum[2u * n] += a;
                Q.hum[2u * n + 1u] += b;
            }
        }
        Q.humg = to;
    }
    E.sync += (0.2f + 0.3f * E.tide - E.sync) * (DT / 3.0f);
}
#undef Q
#endif
