/* SPDX-License-Identifier: MPL-2.0 */
/* HOLLOW (part of snail.c): a very large dark place, and one's own steps in it (void.h is what is seen). (The owner's: he had read House of Leaves twenty years ago, and remembered endless
 * dark, a presence, a tunnel. This has nothing of the book's but the dark. "If you do footsteps something quite gentle please".)
 *
 *   ROOMS    a passage, a hall, a stair down, a hole one can only just get through; one becomes another while one is in it, and how large it is is heard before it is seen
 *   STEPS    ours, soft, and what comes back of them: at once from a near wall, late and dull from a far one. Now and then we stand still, and there is one more
 *   AIR      the place's own note: the larger the lower; a hair apart in the two ears, so that it beats with the pulse
 *   HALLS    only where nothing can be seen: a few long notes, let up and let down over a quarter of a minute, as if the size of it could be sung
 *   LOW      not often: something very low, that isn't the air. The torch doesn't like it */
#ifdef TYPES
#define NFOOT 8u
#define NAIR 6u
#define NLONG 4u
enum { R_PASSAGE, R_HALL, R_STAIR, R_HOLE };
typedef struct {
    struct { float wait, t, a, tau, l, r, cut, lp, send, thump, now; uint32_t ph; } f[NFOOT];
    struct { uint32_t ph[2]; float g, a[2]; } air[NAIR];
    struct { uint32_t ph[3], inc[3]; float t, len, a, now, side; } v[NLONG];
    uint32_t room, was, noise, steps, rooms, lph[2], along;
    float left, size, walk, walking, pause_t, extra, low_t, low_a, low_g, low_am, foot, long_t, grit[2], hiss[4], drop_t;
    walk_t slow[NAIR];
} hollow_t;
#else
#define Q one.hollow
static void foot(float a, float side, float wait, float cut, float send, float thump)
{
    uint32_t i;
    for (i = 0; i < NFOOT; i++)
        if (Q.f[i].a <= 0.0f) {
            const ear_t h = head(700.0f, side);
            Q.f[i].a = a;
            Q.f[i].wait = wait;
            Q.f[i].t = Q.f[i].now = Q.f[i].lp = 0.0f;
            Q.f[i].tau = span(0.045f, 0.070f);
            Q.f[i].l = h.l;
            Q.f[i].r = h.r;
            Q.f[i].cut = cut;
            Q.f[i].send = send;
            Q.f[i].thump = thump;
            Q.f[i].ph = 0u;
            return;
        }
}
static void hollow_next(void)
{
    static const float LAST[4][2] = {{26.0f, 40.0f}, {38.0f, 58.0f}, {64.0f, 118.0f}, {22.0f, 36.0f}};
    const uint32_t w = Q.room;
    Q.was = w;
    Q.room = w != R_PASSAGE && die(3) ? R_PASSAGE : w == R_PASSAGE ? (Q.rooms % 3u == 1u ? R_STAIR : die(2) ? R_HALL : R_HOLE) : w == R_STAIR ? R_HALL : R_STAIR;
    Q.left = span(LAST[Q.room][0], LAST[Q.room][1]);
    Q.rooms++;
    bursts += Q.room == R_HALL;
}
static const float SIZE[4] = {0.34f, 1.0f, 0.60f, 0.0f};          /* how large each of them is */
static COLD_FN void hollow_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    Q.noise = rnd() | 1u;
    Q.room = die(5);
    Q.room = Q.room > R_HOLE ? (uint32_t)R_STAIR : Q.room;   /* (not always the passage. "It always starts at the same part of the tunnel") */
    Q.left = span(16.0f, 30.0f) * (Q.room == R_STAIR ? 1.8f : 1.0f);
    Q.size = SIZE[Q.room];
    Q.rooms = 1u + die(3);
    Q.walk = 1.0f;
    Q.pause_t = span(28.0f, 44.0f);
    Q.low_t = span(40.0f, 60.0f);
    Q.drop_t = span(15.0f, 30.0f);
    Q.long_t = 2.0f;
    for (i = 0; i < NAIR; i++) {
        wander_init(&Q.slow[i], 13.0f + 5.0f * (float)i);
        Q.air[i].ph[0] = rnd();
        Q.air[i].ph[1] = rnd();
    }
    for (i = 0; i < NLONG; i++)
        Q.v[i].t = 99.0f;
}
static OWN_FN void hollow(void)
{
    static const float AT[NAIR] = {0.75f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f}, OPEN[NAIR] = {0.62f, 0.46f, 0.24f, 0.10f, 0.03f, 0.0f}, SHUT[NAIR] = {0.0f, 0.10f, 0.22f, 0.40f, 0.20f, 0.11f};
    const float dt = DT * E.rate;
    const shell_t *s = S();
    uint32_t i, n, j;
    float x, still;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    /* ---- where we are */
    Q.left -= dt;
    if (Q.left <= 0.0f)
        hollow_next();
    Q.size += fm_clampf(SIZE[Q.room] - Q.size, -0.1f, 0.1f) * (DT * 1.1f);
    /* ---- our steps: we stop to listen; and then, sometimes, there is one more */
    Q.pause_t -= dt;
    if (Q.pause_t <= 0.0f) {
        if (Q.walk > 0.5f) {
            Q.walk = 0.0f;
            Q.pause_t = span(5.0f, 8.5f);
            Q.extra = die(2) ? span(1.5f, 2.6f) : -1.0f;
        } else {
            Q.walk = 1.0f;
            Q.pause_t = span(26.0f, 58.0f);
        }
    }
    Q.walking += (Q.walk - Q.walking) * (DT / 0.5f);
    if (Q.extra > 0.0f && (Q.extra -= DT) <= 0.0f)
        foot(0.075f * faded(1u, 1.0f), die(2) ? 0.55f : -0.55f, 0.0f, 0.10f, 1.2f, 0.7f);
    if (Q.walk > 0.5f || Q.foot > 0.06f) {
        const float slow_ = Q.room == R_HOLE ? 0.62f : Q.room == R_STAIR ? 0.92f : 1.0f;
        Q.foot += DT * 0.98f * slow_ * fm_sqrtf(fm_clampf(E.tempo, 0.4f, 2.2f));
        if (Q.foot >= 1.0f) {
            const float side = Q.steps & 1u ? 0.16f : -0.16f, a = faded(1u, span(0.072f, 0.100f)) * (Q.room == R_HOLE ? 0.6f : 1.0f);
            Q.foot -= 1.0f;
            Q.steps++;
            foot(a, side, 0.0f, 0.22f, 0.35f + 1.1f * Q.size, 1.0f);
            /* what comes back: from one side, and then from the other, the later the duller */
            if (Q.size > 0.12f) {
                const float far_ = 0.05f + 0.42f * Q.size * Q.size;
                foot(a * (0.42f - 0.20f * Q.size), -0.8f, far_ * span(0.95f, 1.05f), 0.13f - 0.07f * Q.size, 0.9f, 0.3f);
                foot(a * (0.34f - 0.18f * Q.size), 0.85f, far_ * 1.37f, 0.12f - 0.07f * Q.size, 1.1f, 0.2f);
            }
            if (Q.steps % 4u == 1u)
                tell(1u, s->root * 2.0f, 0.18f, 0.2f);
        }
    }
    for (n = 0; n < NFOOT; n++) {
        float to, g, d, l, r;
        if (Q.f[n].a <= 0.0f)
            continue;
        if (Q.f[n].wait > 0.0f) {
            Q.f[n].wait -= DT;
            continue;
        }
        Q.f[n].t += DT;
        to = Q.f[n].t < 0.018f ? Q.f[n].a * smooth(Q.f[n].t * (1.0f / 0.018f)) : Q.f[n].a * fm_expf(-(Q.f[n].t - 0.018f) / Q.f[n].tau);
        g = Q.f[n].now;
        d = (to - g) * (1.0f / FN);
        l = Q.f[n].l;
        r = Q.f[n].r;
        for (i = 0; i < N; i++) {
            float o;
            Q.noise = Q.noise * 1664525u + 1013904223u;
            g += d;
            Q.f[n].lp += ((float)(int32_t)Q.noise * (1.0f / 2147483648.0f) - Q.f[n].lp) * Q.f[n].cut;
            o = (Q.f[n].lp * 1.5f + isin(Q.f[n].ph) * 0.55f * Q.f[n].thump) * g;
            Q.f[n].ph += (uint32_t)(74.0f * TURN);
            near_l[i] += o * l * 0.7f;
            near_r[i] += o * r * 0.7f;
            send_l[i] += o * l * Q.f[n].send;
            send_r[i] += o * r * Q.f[n].send;
        }
        Q.f[n].now = to;
        if (Q.f[n].t > 0.5f)
            Q.f[n].a = 0.0f;
    }
    still = 0.80f + 0.20f * Q.walking;
    /* ---- the air */
    for (n = 0; n < NAIR; n++) {
        const float hz = s->root * AT[n], to = faded(0u, 0.115f) * (SHUT[n] + (OPEN[n] - SHUT[n]) * smooth(fm_clampf(Q.size, 0.0f, 1.0f))) * (0.62f + 0.38f * wander(&Q.slow[n])) * (0.72f + 0.28f * E.tide) * still;
        const uint32_t ia = (uint32_t)(hz * turn), ib = (uint32_t)((hz + (n < 3u ? 0.5f * E.beat : 0.21f * (float)n)) * turn);
        uint32_t a = Q.air[n].ph[0], b = Q.air[n].ph[1];
        float g = Q.air[n].g, d;
        g = g > 0.0f || to > 1e-5f ? g : 0.0f;
        d = (fm_maxf(to, 0.0f) - g) * (DT / 3.0f) * (1.0f / FN);
        for (i = 0; i < N; i++) {
            float u, v;
            g += d;
            u = isin(a) * g;
            v = isin(b) * g;
            u += u * fm_fabsf(u) * 2.0f;
            v += v * fm_fabsf(v) * 2.0f;
            near_l[i] += u;
            near_r[i] += v;
            send_l[i] += u * 0.25f;
            send_r[i] += v * 0.25f;
            a += ia;
            b += ib;
        }
        Q.air[n].ph[0] = a;
        Q.air[n].ph[1] = b;
        Q.air[n].g = g;
    }
    {   /* and a breath of it that has no note: close, it hisses a little; far, it is only a pressure */
        const float c = 0.16f - 0.12f * Q.size, g = faded(2u, 0.020f + 0.018f * Q.size) * (0.7f + 0.3f * E.tide);
        for (i = 0; i < N; i++) {
            Q.noise = Q.noise * 1664525u + 1013904223u;
            Q.hiss[0] += ((float)(int32_t)Q.noise * (1.0f / 2147483648.0f) - Q.hiss[0]) * c;
            Q.hiss[2] += (Q.hiss[0] - Q.hiss[2]) * c;
            Q.noise = Q.noise * 1664525u + 1013904223u;
            Q.hiss[1] += ((float)(int32_t)Q.noise * (1.0f / 2147483648.0f) - Q.hiss[1]) * c;
            Q.hiss[3] += (Q.hiss[1] - Q.hiss[3]) * c;
            near_l[i] += Q.hiss[2] * g * (1.0f + 3.0f * Q.size);
            near_r[i] += Q.hiss[3] * g * (1.0f + 3.0f * Q.size);
        }
    }
    /* ---- the long notes */
    Q.long_t -= dt;
    if (Q.long_t <= 0.0f) {
        const float room = fm_clampf((Q.size - 0.45f) * 2.2f, 0.0f, 1.0f);
        Q.long_t = span(3.6f, 7.5f) / fm_clampf(crowd(), 0.6f, 1.8f);
        if (room > 0.05f)
            for (n = 0; n < NLONG; n++)
                if (Q.v[n].t > Q.v[n].len) {
                    const int32_t up_ = (int32_t)(s->ndeg * (1u + die(2)) + die(s->ndeg));
                    const float hz = s->root * fm_exp2f(step_lg(s, up_));
                    Q.v[n].t = 0.0f;
                    Q.v[n].len = span(13.0f, 21.0f);
                    Q.v[n].a = faded(3u, 0.085f) * room * span(0.7f, 1.0f) * fm_sqrtf(fm_minf(1.0f, 130.0f / hz));
                    Q.v[n].side = span(-0.8f, 0.8f);
                    Q.v[n].inc[0] = (uint32_t)(hz * turn);
                    Q.v[n].inc[1] = (uint32_t)((hz * 1.0021f + 0.15f) * turn);
                    Q.v[n].inc[2] = (uint32_t)(hz * 3.0f * turn);
                    tell(0u, hz, 0.4f, Q.v[n].len * 0.8f);
                    mark_down(Q.v[n].side, fm_clampf((fm_log2f(hz) - 7.3f) * 0.6f, -1.0f, 1.0f));
                    break;
                }
    }
    for (n = 0; n < NLONG; n++) {
        float g = Q.v[n].now, to, d, l, r;
        if (Q.v[n].t > Q.v[n].len && g < 1e-5f)
            continue;
        Q.v[n].t += dt;
        x = fm_clampf(Q.v[n].t / Q.v[n].len, 0.0f, 1.0f);
        to = Q.v[n].a * smooth(fm_minf(1.0f, x * 2.6f)) * smooth(fm_minf(1.0f, (1.0f - x) * 1.7f));
        d = (to - g) * (1.0f / FN);
        l = 0.7f - 0.4f * Q.v[n].side;
        r = 0.7f + 0.4f * Q.v[n].side;
        for (i = 0; i < N; i++) {
            float o, p;
            g += d;
            o = (isin(Q.v[n].ph[0]) + 0.10f * isin(Q.v[n].ph[2])) * g;
            p = (isin(Q.v[n].ph[1]) + 0.10f * isin(Q.v[n].ph[2])) * g;
            for (j = 0; j < 3u; j++)
                Q.v[n].ph[j] += Q.v[n].inc[j];
            near_l[i] += o * l * 0.35f;
            near_r[i] += p * r * 0.35f;
            send_l[i] += o * l;
            send_r[i] += p * r;
        }
        Q.v[n].now = to;
    }
    /* ---- it */
    Q.low_t -= dt;
    if (Q.low_t < -15.0f)
        Q.low_t = span(42.0f, 95.0f);
    else if (Q.low_t <= 0.0f && Q.low_a <= 0.0f) {
        Q.low_a = 1.0f;
        clangs++;
        tell(2u, s->root * 1.5f, 0.35f, 9.0f);
    }
    if (Q.low_t > 0.0f)
        Q.low_a = 0.0f;
    {
        const float at = -Q.low_t * (1.0f / 15.0f), to = Q.low_a > 0.0f ? faded(4u, 0.17f) * smooth(fm_minf(1.0f, at * 2.4f)) * smooth(fm_clampf((1.0f - at) * 2.0f, 0.0f, 1.0f)) : 0.0f;
        float g = Q.low_g, d = (to - g) * (1.0f / FN);
        if (g > 1e-5f || to > 1e-5f) {
            const uint32_t ia = (uint32_t)(s->root * 0.75f * TURN), ib = (uint32_t)(s->root * 0.766f * TURN);
            Q.low_am += DT * 2.3f;
            Q.low_am -= fm_floorf(Q.low_am);
            x = 0.80f + 0.20f * isin((uint32_t)(Q.low_am * 65535.0f) << 16);
            for (i = 0; i < N; i++) {
                float a, b, o;
                g += d;
                a = isin(Q.lph[0]);
                b = isin(Q.lph[1]);
                o = (a + 0.8f * b + 0.35f * a * a * b) * g * x;
                near_l[i] += o;
                near_r[i] += o * 0.92f;
                Q.lph[0] += ia;
                Q.lph[1] += ib;
            }
        }
        Q.low_g = to;
    }
}
#undef Q
#endif
