/* SPDX-License-Identifier: MPL-2.0 */
/* STRATUS (part of snail.c): a sound bath, to go with the view from ALOFT. (The owner's: "maybe another sound bath to go with it".)
 *
 *   BOWLS   seven of them, tuned to the shell. They are rubbed, hardly ever struck: one takes some seconds to begin to sing, and half a minute to stop. A bowl
 *           is never quite round, so each of its notes is two, a little apart, and swells and sinks as they go in and out of step; and the sound goes round
 *           its rim, so it goes round the head. Of the one that leads, one ear has a note and the other the same note a pulse higher: a true binaural beat
 *   GONG    large, soft, and seldom. Nothing happens at first; then the low of it comes up, and the rest of it out of that, higher and higher, and it
 *           all goes back down again, over a quarter of a minute. It is the only thing here that is not in tune with anything
 *   GROUND  one deep note and its fifth, that come and go with the breath
 *
 * All of it breathes: a bowl is taken up as the breath goes in, and let go of as it goes out. Nothing slides, nothing is quick, nothing is high for long */
#ifdef TYPES
#define NBOWL 7u
#define NBP 4u                           /* partials to a bowl, two of each to an ear's worth */
#define NGO 16u
typedef struct { uint32_t ph[NBP][2], inc[NBP][2]; float a[NBP], now[NBP], push, lv, lg, side, rim, rimd, gl, gr, tau, t, hold, tap; uint32_t deg, lead, taps; } bowl_t;
typedef struct {
    bowl_t b[NBOWL];
    uint32_t gph[NGO], ginc[NGO], low[4], next, root_deg;
    float ga[NGO], gnow[NGO], gt, gong_t, glv, gside, take_t, change_t, lowl, lowr, lp[4], cut;
    walk_t open, round;
} stratus_t;
#else
#define Q one.stratus
/* where a bowl's notes are: a bowl of glass is nearly all the first; one of metal has more */
static const float BOWLP[NBP] = {1.0f, 2.76f, 5.21f, 8.10f};
static const float GONGP[NGO] = {1.0f, 1.49f, 1.83f, 2.34f, 2.67f, 3.12f, 3.49f, 4.06f, 4.57f, 5.21f, 5.83f, 6.71f, 7.52f, 8.60f, 9.71f, 11.3f};
static void bowl_take(uint32_t i, float push, int struck)    /* taken up, or tapped */
{
    bowl_t *b = &Q.b[i];
    uint32_t k;
    float hz = S()->root * fm_exp2f(b->lg);
    if (b->lv < 1e-4f && b->now[0] < 1e-4f)
        for (k = 0; k < NBP; k++) {
            float f = hz * BOWLP[k] * (k ? 1.0f + 0.004f * (float)((b->deg * 7u + k * 3u) % 5u) : 1.0f), apart = b->lead && !k ? E.beat : 0.18f + 0.13f * (float)k + 0.05f * (float)i;
            b->ph[k][0] = b->ph[k][1] = 0u;
            b->inc[k][0] = (uint32_t)(f * turn);
            b->inc[k][1] = (uint32_t)((f + apart) * turn);
        }
    b->push = push;
    b->t = 0.0f;
    b->hold = struck ? 0.0f : span(4.0f, 8.0f);
    b->tau = struck ? 7.0f : 9.0f;
    if (struck) {                                            /* (a felted beater: seven blocks, 40 ms, to be all there) */
        b->taps = 7u;
        b->tap = push * (1.0f / 7.0f);
    }
    tell(b->lg < 1.9f ? 2u : b->lead ? 1u : 0u, hz, push, 6.0f);
}
static COLD_FN void bowls_tune(void)                                 /* which notes: low to high, no two next to each other; and now and then others */
{
    static const uint8_t UP_[NBOWL] = {0, 2, 3, 5, 6, 8, 10};
    uint32_t i, n = S()->ndeg;
    for (i = 0; i < NBOWL; i++) {
        bowl_t *b = &Q.b[i];
        if (b->now[0] > 2e-3f || b->push > 0.0f)
            continue;                                        /* (not while it sings) */
        b->deg = UP_[i] + (i ? die(2) : 0u);
        b->lg = astray(1.0f + step_lg(S(), (int32_t)(b->deg % n + n * (b->deg / n))));
        while (S()->root * fm_exp2f(b->lg) > 560.0f)
            b->lg -= 1.0f;
        b->side = i ? (i & 1u ? -1.0f : 1.0f) * span(0.25f, 0.85f) : 0.0f;
        b->rimd = span(0.10f, 0.30f) * (die(2) ? 1.0f : -1.0f);
    }
}
static COLD_FN void stratus_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    wander_init(&Q.open, 31.0f);
    wander_init(&Q.round, 17.0f);
    bowls_tune();
    for (i = 0; i < NGO; i++)
        Q.ginc[i] = (uint32_t)(S()->root * 1.13f * GONGP[i] * TURN);
    Q.gong_t = span(16.0f, 26.0f);
    Q.take_t = 0.4f;
    Q.change_t = span(70.0f, 120.0f);
    Q.cut = 0.4f;
}
static OWN_FN void stratus(void)
{
    const shell_t *s = S();
    float dt = DT * E.rate, x;
    uint32_t i, k, n, up_ = 0, quiet = 0;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    for (i = 0; i < NBOWL; i++)
        up_ += Q.b[i].push > 0.0f;
    /* the next: at the beginning of a breath in, if it is time; one, or two together */
    Q.take_t -= dt;
    Q.change_t -= dt;
    if (Q.change_t <= 0.0f) {
        bowls_tune();
        Q.change_t = span(60.0f, 130.0f);
    }
    if (Q.take_t <= 0.0f && up_ < 4u && (inhale || E.age < 2.0f || Q.take_t < -9.0f)) {
        uint32_t many = up_ < 2u && unit() < 0.45f ? 2u : 1u;
        for (n = 0; n < many; n++) {
            uint32_t best = NBOWL;
            float e = 1e9f;
            for (i = 0; i < NBOWL; i++) {                    /* (the one that has been quiet longest, more or less) */
                float q = Q.b[i].push > 0.0f ? 1e9f : Q.b[i].now[0] * 4.0f + 0.35f * unit();
                if (q < e) {
                    e = q;
                    best = i;
                }
            }
            if (best < NBOWL) {
                uint32_t lead = 1u;
                for (i = 0; i < NBOWL; i++)
                    lead = Q.b[i].lead && (Q.b[i].push > 0.0f || Q.b[i].now[0] > 0.02f) ? 0u : lead;
                if (Q.b[best].now[0] < 1e-3f)
                    Q.b[best].lead = lead;
                bowl_take(best, span(0.55f, 0.95f), unit() < 0.14f);
            }
        }
        Q.take_t = span(3.0f, 9.0f) / fm_clampf(crowd(), 0.5f, 2.0f);
        Q.next++;
    }
    for (i = 0; i < NBOWL; i++) {
        bowl_t *b = &Q.b[i];
        float to, rim, gl, gr, dl, dr, hz = s->root * fm_exp2f(b->lg), heavy = 1.0f / (1.0f + hz * 0.0016f);
        ear_t h;
        if (b->push <= 0.0f && b->now[0] < 5e-5f) {
            for (k = 0; k < NBP; k++)
                b->now[k] = b->a[k] = 0.0f;
            b->lv = 0.0f;
            quiet++;
            continue;
        }
        b->t += dt;
        if (b->push > 0.0f && b->t > b->hold && (b->t > b->hold + 6.0f || E.tide_ph > 0.4f))
            b->push = 0.0f;                                  /* (let go of, as the breath goes out) */
        if (b->taps) {
            b->taps--;
            for (k = 0; k < NBP; k++)
                b->a[k] += b->tap * (k ? 0.24f / (float)(k * k) : 0.55f);
        }
        b->lv += ((b->push > 0.0f && b->hold > 0.0f ? b->push : 0.0f) - b->lv) * (DT / 0.7f);
        for (k = 0; k < NBP; k++) {
            /* rubbed, the first of them begins, and the others only once it sings */
            to = b->lv * (k == 0u ? 0.62f : k == 1u ? 0.20f * b->a[0] : k == 2u ? 0.075f * b->a[0] : 0.022f * b->a[0]);
            if (to > b->a[k])
                b->a[k] += (to - b->a[k]) * (DT / (2.6f + 0.6f * (float)k));
            else
                b->a[k] *= 1.0f - DT * E.rate / (b->tau / (1.0f + 0.75f * (float)k));
        }
        b->rim += b->rimd * DT;
        b->rim -= fm_floorf(b->rim);
        rim = isin((uint32_t)(b->rim * 65536.0f) << 16);     /* where on its rim the sound is */
        h = head(fm_maxf(hz, 300.0f), fm_clampf(b->side + 0.30f * rim, -1.0f, 1.0f));
        gl = h.l * heavy * faded(i, 0.42f) * (0.90f + 0.10f * rim);
        gr = h.r * heavy * faded(i, 0.42f) * (0.90f + 0.10f * rim);
        dl = (gl - b->gl) * (1.0f / FN);
        dr = (gr - b->gr) * (1.0f / FN);
        for (k = 0; k < NBP; k++) {
            float g = b->now[k], d = (b->a[k] - g) * (1.0f / FN), l = b->gl, r = b->gr, own = b->lead && !k ? 0.0f : 0.42f;      /* (how much of each of the two is in the other ear as well: none, for the one that beats in the head) */
            uint32_t p = b->ph[k][0], q = b->ph[k][1], ip = b->inc[k][0], iq = b->inc[k][1];
            if (g < 3e-5f && b->a[k] < 3e-5f)
                continue;
            for (n = 0; n < N; n++) {
                float u = isin(p), v = isin(q);
                g += d;
                l += dl;
                r += dr;
                near_l[n] += (u + own * v) * g * l;
                near_r[n] += (v + own * u) * g * r;
                send_l[n] += u * g * l * 0.55f;
                send_r[n] += v * g * r * 0.55f;
                p += ip;
                q += iq;
            }
            b->ph[k][0] = p;
            b->ph[k][1] = q;
            b->now[k] = b->a[k];
        }
        b->gl = gl;
        b->gr = gr;
    }
    /* the gong: each of its notes comes up later than the one below it, and goes sooner */
    Q.gong_t -= dt;
    if (Q.gong_t <= 0.0f) {
        Q.gt = 0.001f;
        Q.gside = span(-0.6f, 0.6f);
        Q.glv = span(0.55f, 1.0f);
        Q.gong_t = span(48.0f, 95.0f);
        bursts++;
        tell(2u, s->root * 1.13f, 0.4f * Q.glv, 8.0f);
    }
    if (Q.gt > 0.0f) {
        float any = 0.0f;
        Q.gt += DT;
        for (i = 0; i < NGO; i++) {
            float j = (float)i * (1.0f / 15.0f), from = 0.2f + 4.2f * j, up = 2.0f + 1.2f * j, u = (Q.gt - from) / up, to = 0.0f, g = Q.gnow[i], d;
            uint32_t p = Q.gph[i], ip = Q.ginc[i];
            if (u > 0.0f)
                to = (u < 1.0f ? smooth(u) : fm_expf(-(Q.gt - from - up) / (9.0f - 6.3f * j))) * Q.glv * 0.105f * (1.0f - 0.62f * j) * (0.75f + 0.25f * isin((uint32_t)((Q.gt * (0.23f + 0.31f * j) + j * 5.0f) * 4096.0f) << 20));
            to = faded(7u, to);
            if (to < 1e-5f && g < 1e-5f) {
                Q.gnow[i] = 0.0f;
                continue;
            }
            any = 1.0f;
            d = (to - g) * (1.0f / FN);
            {
                float side = fm_clampf(Q.gside + (i & 1u ? 0.5f : -0.5f) * j * 1.4f, -0.9f, 0.9f), l = 0.72f - 0.45f * side, r = 0.72f + 0.45f * side;
                for (n = 0; n < N; n++) {
                    float v = isin(p) * (g += d);
                    far_l[n] += v * l;
                    far_r[n] += v * r;
                    p += ip;
                }
            }
            Q.gph[i] = p;
            Q.gnow[i] = to;
        }
        if (any == 0.0f && Q.gt > 12.0f)
            Q.gt = 0.0f;
    }
    /* the ground */
    {
        float to = faded(5u, 0.150f) * fm_minf(1.0f, E.age * 0.08f) * (0.45f + 0.55f * E.tide), d = (to - Q.lowl) * (1.0f / FN), g = Q.lowl;
        uint32_t a = (uint32_t)(s->root * 2.0f * turn), b = (uint32_t)(s->root * 3.0f * turn), c = (uint32_t)((s->root * 2.0f + 0.15f) * turn), e = (uint32_t)((s->root * 3.0f + 0.21f) * turn);
        for (n = 0; n < N; n++) {
            g += d;
            near_l[n] += (isin(Q.low[0]) + 0.45f * isin(Q.low[1])) * g;
            near_r[n] += (isin(Q.low[2]) + 0.45f * isin(Q.low[3])) * g;
            Q.low[0] += a;
            Q.low[1] += b;
            Q.low[2] += c;
            Q.low[3] += e;
        }
        Q.lowl = to;
    }
    /* and it is brighter, and duller, as a whole: as if a cloud went over */
    x = fm_clampf(0.42f + 0.20f * wander(&Q.open) - 0.12f * E.depth, 0.16f, 0.8f);
    Q.cut += (x - Q.cut) * (DT / 3.0f);
    for (n = 0; n < N; n++) {
        near_l[n] = Q.lp[0] += (near_l[n] - Q.lp[0]) * Q.cut;
        near_r[n] = Q.lp[1] += (near_r[n] - Q.lp[1]) * Q.cut;
    }
    (void)quiet;
    E.sync += (0.35f + 0.45f * E.tide - E.sync) * (DT / 3.0f);
}
#undef Q
#endif
