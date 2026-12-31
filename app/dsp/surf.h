/* SPDX-License-Identifier: MPL-2.0 */
/* SHORE (part of snail.c): the sea, and one breathes with it (shore.h is what is seen). (The owner's: "waves washing up on a beach ... could wash up shells?")
 *
 *   WAVES   the breath is a wave. As it goes in it comes, from one side: low at first, and further off, then nearer and brighter; it turns; and as it goes out it draws back over the sand, finer and
 *           finer. Far out there are others, that keep no time. All of it is soft: "breathing wind" was once too loud here, and this is the same thing with a reason.
 *           ("Very low bit rate, like a bad mp3; the waves are very rough": it was plain white noise at 11 kHz, all of it one. Now it is pink, at 22, and a wave is three swells over one another, each
 *           a little later than the last, on its own side, opening and shutting by itself; and the fine of it a mist of its own over that)
 *   SHELLS  notes, like something of glass or shell touched with a finger: a few to a wave, while it comes, going down as it goes out. Each one is a shell on the sand
 *   SUN     two or three warm notes held under it all, that change with every fourth wave; and lowest of all one in each ear, the beat apart */
#ifdef TYPES
#define NSHN 12u
typedef struct {
    struct { uint32_t ph[3], inc[3]; float a[3], now[3], l, r, wait; } v[NSHN];
    struct { uint32_t ph[4], inc[4]; float g, to, now, side; } w[4];           /* the held notes: two chords of two, one going as the other comes */
    uint32_t noise, waves, set, lph[2], left_, was_in;
    float pink[2][3], sw[3][2][2], late[3], g[3][2], cut[3], mist[2][3], deepest[2], mg[2], mto[2], far_[2][2], tilt[3], vary[3], side, put_t, deg, sway, low, hiss, farg;
    walk_t out[2];
} surf_t;
#else
#define Q one.surf
static COLD_FN void surf_note(float lg, float vel, float side)
{
    static const float RATIO[3] = {1.0f, 2.756f, 5.404f}, LOUD[3] = {0.60f, 0.105f, 0.022f};
    uint32_t i, best = NSHN;
    float lo = 1e9f, hz = S()->root * fm_exp2f(lg);
    for (i = 0; i < NSHN; i++) {
        const float e = Q.v[i].a[0] + Q.v[i].now[0];
        if (e < lo) {
            lo = e;
            best = i;
        }
    }
    if (best == NSHN || lo > 0.012f)
        return;
    while (hz > 900.0f)
        hz *= 0.5f;
    {
        const ear_t h = head(hz, side);
        const float a = vel * fm_minf(1.0f, 420.0f / hz + 0.25f);
        for (i = 0; i < 3u; i++) {
            Q.v[best].ph[i] = 0u;
            Q.v[best].inc[i] = (uint32_t)(hz * RATIO[i] * turn);
            Q.v[best].a[i] = hz * RATIO[i] > 4200.0f ? 0.0f : a * LOUD[i];
            Q.v[best].now[i] = 0.0f;
        }
        Q.v[best].l = h.l;
        Q.v[best].r = h.r;
    }
    tell(0u, hz, 0.6f * vel, 2.5f);
}
static COLD_FN void surf_sun(void)                                   /* other notes to hold */
{
    static const uint8_t PAIR_[6][2] = {{0, 4}, {2, 5}, {1, 4}, {0, 3}, {3, 6}, {2, 4}};
    const uint32_t p = die(6);
    uint32_t i, k;
    Q.set ^= 2u;
    for (i = 0; i < 4u; i++)
        Q.w[i].to = (i & 2u) == Q.set ? 1.0f : 0.0f;
    for (i = 0; i < 2u; i++) {
        float lg = 1.0f + step_lg(S(), (int32_t)PAIR_[p][i]), hz = S()->root * fm_exp2f(lg);
        while (hz > 260.0f)
            hz *= 0.5f;
        for (k = 0; k < 4u; k++)
            Q.w[Q.set + i].inc[k] = (uint32_t)(hz * (k < 2u ? 1.0f : 2.0f) * (k & 1u ? 1.0022f : 0.9985f) * turn);
        Q.w[Q.set + i].side = i ? 0.45f : -0.45f;
        tell(2u, hz, 0.35f, 14.0f);
    }
}
static COLD_FN void surf_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    Q.noise = rnd() | 1u;
    wander_init(&Q.out[0], 7.0f);
    wander_init(&Q.out[1], 11.0f);
    Q.side = die(2) ? 0.5f : -0.5f;
    Q.put_t = 0.5f;
    Q.deg = 7.0f;
    for (i = 0; i < 3u; i++) {
        Q.vary[i] = 0.7f + 0.6f * unit();
        Q.tilt[i] = 0.6f * (2.0f * unit() - 1.0f);
        Q.cut[i] = 0.03f;
    }
    Q.mg[0] = Q.mg[1] = Q.mto[0] = Q.mto[1] = 0.8f;
    for (i = 0; i < 2u; i++)
        Q.lph[i] = rnd();
    surf_sun();
}
static OWN_FN void surf(void)
{
    const shell_t *s = S();
    const float dt = DT * E.rate, tide = E.tide;
    float x;
    uint32_t i, k, n;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    /* ---- the wave: how loud, how bright, from where */
    Q.sway += ((E.tide_ph < 0.42f ? 1.0f : 0.0f) - Q.sway) * (DT / 0.6f);
    if (E.tide_ph < 0.25f && Q.was_in == 0u) {               /* another one */
        Q.was_in = 1u;
        Q.side = (die(2) ? 1.0f : -1.0f) * span(0.25f, 0.75f);
        Q.waves++;
        if (Q.waves > 1u && !(Q.waves & 3u))
            surf_sun();
        if (!(Q.waves & 7u))
            bursts++;
    } else if (E.tide_ph > 0.6f)
        Q.was_in = 0u;
    x = tide * tide * (3.0f - 2.0f * tide);
    {
        static const float LAG[3] = {0.12f, 0.75f, 1.60f}, OPEN[3] = {0.19f, 0.30f, 0.14f};
        float g0[3][2], dg[3][2], dc[3], h = Q.hiss, dh, f = Q.farg, df, dm[2];
        for (k = 0; k < 3u; k++) {                           /* three swells: each follows the breath a little later; coming it is low and full, going it is thinner */
            const float to = x * (0.42f + 0.58f * Q.sway);
            float side, g;
            Q.late[k] += (to - Q.late[k]) * (1.0f - fm_expf(-DT / LAG[k]));
            if (Q.was_in == 1u && x < 0.12f) {               /* (no two waves are alike) */
                Q.vary[k] += (0.65f + 0.7f * unit() - Q.vary[k]) * 0.02f;
                Q.tilt[k] += (0.85f * (2.0f * unit() - 1.0f) - Q.tilt[k]) * 0.02f;
            }
            side = fm_clampf(Q.tilt[k] + Q.side * (1.6f * tide - 0.8f), -0.8f, 0.8f);
            g = faded(k & 1u, 0.006f + 0.120f * Q.late[k] * Q.vary[k]);
            g0[k][0] = Q.g[k][0];
            g0[k][1] = Q.g[k][1];
            Q.g[k][0] = g * (1.0f - 0.55f * side);
            Q.g[k][1] = g * (1.0f + 0.55f * side);
            dg[k][0] = (Q.g[k][0] - g0[k][0]) * (0.5f / FN);
            dg[k][1] = (Q.g[k][1] - g0[k][1]) * (0.5f / FN);
            dc[k] = (0.030f + OPEN[k] * Q.late[k] * (0.7f + 0.3f * Q.vary[k]) - Q.cut[k]) * (0.5f / FN);
        }
        Q.hiss = faded(0u, 0.034f * tide * (1.0f - 0.45f * tide) * (1.35f - Q.sway));       /* the fine of it: most as it draws back */
        Q.farg = 0.060f * (0.65f + 0.35f * wander(&Q.out[0]));
        dh = (Q.hiss - h) * (0.5f / FN);
        df = (Q.farg - f) * (0.5f / FN);
        for (k = 0; k < 2u; k++) {                           /* (it comes and goes, softly, a few times a second) */
            const float was = Q.mg[k];
            if (die(24) == 0u)
                Q.mto[k] = 0.45f + 0.75f * unit();
            Q.mg[k] += (Q.mto[k] - Q.mg[k]) * 0.05f;
            dm[k] = (Q.mg[k] - was) * (0.5f / FN);
            Q.mg[k] = was;
        }
        for (i = 0; i < N2; i++) {
            h += dh;
            f += df;
            for (k = 0; k < 3u; k++)
                Q.cut[k] += dc[k];
            for (n = 0; n < 2u; n++) {
                float w, p, o, m;
                Q.noise = Q.noise * 1664525u + 1013904223u;
                w = (float)(int32_t)Q.noise * (1.0f / 2147483648.0f);
                Q.pink[n][0] = 0.9953f * Q.pink[n][0] + w * 0.099f;
                Q.pink[n][1] = 0.9270f * Q.pink[n][1] + w * 0.297f;
                Q.pink[n][2] = 0.3250f * Q.pink[n][2] + w * 0.700f;
                p = (Q.pink[n][0] + Q.pink[n][1] + Q.pink[n][2] + w * 0.185f) * 0.5f;
                Q.deepest[n] += (p - Q.deepest[n]) * 0.045f;           /* (less of what is only rumble) */
                p -= 0.82f * Q.deepest[n];
                o = 0.0f;
                for (k = 0; k < 3u; k++) {
                    float *q = Q.sw[k][n];
                    q[0] += (p - q[0]) * Q.cut[k];
                    q[1] += (q[0] - q[1]) * Q.cut[k];
                    g0[k][n] += dg[k][n];
                    o += g0[k][n] * (q[1] + 0.25f * (q[0] - q[1]));
                }
                Q.mg[n] += dm[n];
                Q.mist[n][0] += (w - Q.mist[n][0]) * 0.62f;               /* (above two and a half thousand, and nothing sharp at the top) */
                Q.mist[n][1] += (Q.mist[n][0] - Q.mist[n][1]) * 0.52f;
                m = Q.mist[n][1] - Q.mist[n][2];
                Q.mist[n][2] += m * 0.45f;
                Q.far_[n][0] += (p - Q.far_[n][0]) * 0.022f;
                Q.far_[n][1] += (Q.far_[n][0] - Q.far_[n][1]) * 0.022f;
                (n ? air_r : air_l)[i] = 1.55f * o + h * m * Q.mg[n];
                (n ? far_r : far_l)[i >> 1] += f * Q.far_[n][1];
                (n ? send_r : send_l)[i >> 1] += 0.20f * o;
            }
        }
    }
    /* ---- what it brings: more while it comes, higher; fewer as it goes, going down */
    Q.put_t -= dt * (0.45f + 0.55f * crowd());
    if (tick && Q.put_t <= 0.0f && E.age > 2.0f) {
        const int in = E.tide_ph < 0.42f;
        if (in || unit() < 0.45f) {
            Q.deg += in ? span(-1.5f, 3.2f) : span(-3.6f, 0.8f);
            Q.deg = Q.deg > 14.0f ? 9.0f : Q.deg < 4.0f ? 7.0f : Q.deg;
            surf_note(astray(1.0f + step_lg(s, (int32_t)Q.deg)), faded(2u, (in ? 0.105f : 0.075f) * span(0.7f, 1.1f)), fm_clampf(Q.side * (in ? -0.6f : 0.9f) + 0.5f * (2.0f * unit() - 1.0f), -0.9f, 0.9f));
            if (in && unit() < 0.18f)                        /* (two, touching) */
                surf_note(1.0f + step_lg(s, (int32_t)Q.deg + 2), faded(2u, 0.06f), Q.side);
        }
        Q.put_t = in ? span(0.45f, 1.7f) : span(1.1f, 2.6f);
    }
    for (n = 0; n < NSHN; n++) {
        const float l = Q.v[n].l, r = Q.v[n].r;
        for (k = 0; k < 3u; k++) {
            float g = Q.v[n].now[k], d;
            uint32_t p = Q.v[n].ph[k], ip = Q.v[n].inc[k];
            if (Q.v[n].a[k] < 2e-5f && g < 2e-5f) {
                Q.v[n].a[k] = Q.v[n].now[k] = 0.0f;
                continue;
            }
            d = (Q.v[n].a[k] - g) * (1.0f / FN) * 0.6f;      /* (some blocks to be there: a finger, not a stick) */
            for (i = 0; i < N; i++) {
                float v;
                g += d;
                v = g * isin(p);
                p += ip;
                near_l[i] += v * l * 0.7f;
                near_r[i] += v * r * 0.7f;
                send_l[i] += v * l;
                send_r[i] += v * r;
            }
            Q.v[n].ph[k] = p;
            Q.v[n].now[k] = g;
            Q.v[n].a[k] *= 1.0f - DT / (k == 0u ? 1.9f : k == 1u ? 0.7f : 0.25f);
        }
    }
    /* ---- the sun: held, and it comes up a little with every wave */
    for (n = 0; n < 4u; n++) {
        const float g0 = Q.w[n].now, l = 0.72f - 0.4f * Q.w[n].side, r = 0.72f + 0.4f * Q.w[n].side;
        float g = g0, d;
        Q.w[n].g += (Q.w[n].to - Q.w[n].g) * (DT / 3.5f);
        Q.w[n].now = faded(4u + (n & 1u), 0.046f) * Q.w[n].g * (0.62f + 0.38f * tide);
        if (g0 < 1e-5f && Q.w[n].now < 1e-5f)
            continue;
        d = (Q.w[n].now - g0) * (1.0f / FN);
        for (i = 0; i < N; i++) {
            const float a = isin(Q.w[n].ph[0]) + 0.17f * isin(Q.w[n].ph[2]), b = isin(Q.w[n].ph[1]) + 0.17f * isin(Q.w[n].ph[3]);
            g += d;
            near_l[i] += g * l * (a + 0.4f * b);
            near_r[i] += g * r * (b + 0.4f * a);
            send_l[i] += g * a * 0.4f;
            send_r[i] += g * b * 0.4f;
            for (k = 0; k < 4u; k++)
                Q.w[n].ph[k] += Q.w[n].inc[k];
        }
    }
    {                                                        /* and under it one to each ear, the beat apart */
        const float g0 = Q.low, g1 = 0.060f * (0.8f + 0.2f * tide) * fm_minf(1.0f, E.age * 0.25f), d = (g1 - g0) * (1.0f / FN);
        const uint32_t a = (uint32_t)((s->root * 2.0f - 0.5f * E.beat) * turn), b = (uint32_t)((s->root * 2.0f + 0.5f * E.beat) * turn);
        float g = g0;
        for (i = 0; i < N; i++) {
            g += d;
            near_l[i] += g * isin(Q.lph[0]);
            near_r[i] += g * isin(Q.lph[1]);
            Q.lph[0] += a;
            Q.lph[1] += b;
        }
        Q.low = g1;
    }
    E.sync += (0.55f + 0.3f * tide - E.sync) * (DT / 3.0f);
}
#undef Q
#endif
