/* SPDX-License-Identifier: MPL-2.0 */
/* RUSH, TUBE and MANSION (part of snail.c): three places that were only pictures. (The owner's: "Rush tube and mansion there is no sound ... they don't have their own sound on the sound knob".)
 * They share their hands: sixteen notes that are touched and die away, two noises, and the low pair. What is theirs is what they do with them.
 *
 *   RUSH      glass, going up, and getting faster; and it never arrives. Four runs at once, each twice as fast as the one under it; all of them get quicker, all the time, and the quickest fades out as
 *             a new slow one comes in below. The notes climb in the same way: each is itself in four octaves, and the top one goes as a bottom one comes. The air does it too
 *   TUBE      a platform. The air in the tunnel; somebody plays, a long way down a passage, the same few notes, nearly; then a train (tube.h says when), joints under its wheels, slower and slower; a
 *             chime; doors; and away
 *   MANSION   a tall clock, never in a hurry. A fire, on the other side. A lute, some rooms away, going round and round eight chords, a little otherwise each time; it stops to turn a page. A board
 *             gives, upstairs. Now and then the clock strikes, and it is not always the right hour */
#ifdef TYPES
#define NSV 16u
typedef struct {
    struct { uint32_t ph[4], inc[4]; float a[4], now[4], fall[4], l, r, send, wait; } v[NSV];
    float lp[2][2][2], g[2][2], cut[2][2], crack[2], low, u, p[4], base_t, t, len, near_, speed, joint, joint2, hum, air, phrase_t, side, clock, board_t, strike_t, beat_t, rest;
    uint32_t noise, lph[2], hph[2], count[4], phase, seen, base, tock, boards, strikes, beat, motif, mlen;
    int32_t deg, line, tune[8];
} scenes_t;
#else
#define Q one.scenes
enum { V_GLASS, V_LUTE, V_PAN, V_BELL, V_TICK, V_KNOCK };
/* one is touched. far: 0 here .. 1 only what the walls make of it */
static COLD_FN void touched(uint32_t kind, float hz, float vel, float side, float far, float wait)
{
    static const float RATIO[6][4] = {{1.0f, 2.0f, 4.0f, 8.0f}, {1.0f, 2.003f, 3.008f, 4.02f}, {1.0f, 2.0f, 2.99f, 4.1f}, {1.0f, 2.0f, 2.41f, 5.43f}, {1.0f, 1.83f, 2.71f, 0.0f}, {1.0f, 1.59f, 2.14f, 0.0f}};
    static const float LOUD[6][4] = {{1.0f, 1.0f, 1.0f, 1.0f}, {0.50f, 0.30f, 0.14f, 0.06f}, {0.55f, 0.20f, 0.08f, 0.02f}, {0.40f, 0.24f, 0.13f, 0.02f}, {0.60f, 0.30f, 0.12f, 0.0f}, {0.70f, 0.30f, 0.12f, 0.0f}};
    static const float FALL[6][4] = {{1.1f, 0.9f, 0.6f, 0.3f}, {0.95f, 0.60f, 0.34f, 0.20f}, {0.70f, 0.42f, 0.20f, 0.10f}, {3.4f, 2.3f, 1.4f, 0.4f}, {0.030f, 0.022f, 0.016f, 0.01f}, {0.085f, 0.055f, 0.030f, 0.01f}};
    uint32_t i, k, best = NSV;
    float lo = 0.010f;
    for (i = 0; i < NSV; i++) {
        float e = Q.v[i].wait > 0.0f ? 9.0f : 0.0f;
        for (k = 0; k < 4u; k++)
            e += Q.v[i].a[k] + Q.v[i].now[k];
        if (e < lo) {
            lo = e;
            best = i;
        }
    }
    if (best == NSV)
        return;
    vel *= E.mode == SOUND_RUSH ? 1.75f : E.mode == SOUND_TUBE ? 1.95f : 1.50f;
    {
        const ear_t h = head(hz, side);
        for (k = 0; k < 4u; k++) {
            const float f = hz * RATIO[kind][k];
            float a = f > 4300.0f || f < 20.0f ? 0.0f : vel * LOUD[kind][k];
            if (kind == V_GLASS) {                           /* (loudest about 500 Hz, and nothing at either end: so none of them is the top) */
                const float o = fm_logf(fm_maxf(f, 20.0f) * (1.0f / 480.0f)) * 1.4427f;
                a = f > 4300.0f ? 0.0f : vel * 0.62f * fm_expf(-0.55f * o * o);
            }
            Q.v[best].ph[k] = 0u;
            Q.v[best].inc[k] = (uint32_t)(f * turn);
            Q.v[best].a[k] = a;
            Q.v[best].now[k] = 0.0f;
            Q.v[best].fall[k] = 1.0f - DT / fm_maxf(FALL[kind][k], 0.008f);
        }
        Q.v[best].l = h.l * (1.0f - far);
        Q.v[best].r = h.r * (1.0f - far);
        Q.v[best].send = 0.45f + 0.55f * far;
        Q.v[best].wait = wait;
    }
}
static float degree(int32_t d) { return S()->root * fm_exp2f(step_lg(S(), d)); }
static COLD_FN void scenes_born(void)
{
    static const int8_t MOTIF[4][8] = {{0, 2, 4, 2, 5, 4, 2, 0}, {4, 5, 7, 4, 2, 4, 1, 0}, {0, 4, 3, 4, 7, 4, 2, 1}, {7, 5, 4, 2, 4, 5, 2, 0}};
    uint32_t i;
    clear(&Q, sizeof Q);
    Q.noise = rnd() | 1u;
    Q.seen = leaf_n;
    Q.motif = die(4);
    for (i = 0; i < 8u; i++)
        Q.tune[i] = 7 + (int32_t)MOTIF[Q.motif][i];
    Q.mlen = 5u + die(4);
    Q.u = unit();
    Q.side = die(2) ? 0.55f : -0.55f;
    Q.phrase_t = span(1.5f, 4.5f);
    Q.len = 14.0f;
    Q.base_t = 9.0f;
    Q.board_t = span(14.0f, 26.0f);
    Q.strike_t = span(50.0f, 90.0f);
    Q.beat_t = 2.5f;
    Q.line = 11;
    for (i = 0; i < 2u; i++)
        Q.lph[i] = rnd();
}
static OWN_FN void rush_on(float want[2][2], float cut[2][2])
{
    static const uint8_t UP[8] = {0, 2, 4, 6, 7, 9, 11, 13};
    static const int8_t MOVE[4] = {2, -3, 3, -1};
    uint32_t k;
    const float pace = fm_clampf(E.rate, 0.6f, 1.6f);
    Q.base_t -= DT * pace;
    if (Q.base_t <= 0.0f) {                                  /* another chord; a low bell under it */
        Q.deg += MOVE[die(4)];
        Q.deg = Q.deg > 5 ? 0 : Q.deg < -4 ? 1 : Q.deg;
        Q.base_t = span(8.0f, 13.0f);
        touched(V_BELL, 2.0f * degree(Q.deg), faded(3u, 0.085f), 0.0f, 0.35f, 0.0f);
        touched(V_BELL, 2.0f * degree(Q.deg + 4), faded(3u, 0.050f), 0.4f, 0.4f, 0.05f);
        bursts++;
    }
    Q.u += DT * pace * (1.0f / 60.0f);
    Q.u -= fm_floorf(Q.u);
    for (k = 0; k < 4u; k++) {
        float u = Q.u + 0.25f * (float)k, w;
        const float was = Q.p[k];
        u -= fm_floorf(u);
        w = isin((uint32_t)(int32_t)(u * 1073741760.0f) * 2u);             /* (half a turn: 0, up, 0) */
        if (u < DT * pace * (1.0f / 60.0f) * 1.5f)
            Q.p[k] = 0.5f * Q.p[(k + 1u) % 4u];              /* it comes in at the bottom, on every other one of the next */
        Q.p[k] += DT * pace * 0.36f * fm_exp2f(4.0f * u);
        if (Q.p[k] < 1.0f || was >= 1.0f)
            continue;
        Q.p[k] -= 1.0f;
        w *= w;
        if (w > 0.03f) {
            const uint32_t n = Q.count[k]++;
            float lg = step_lg(S(), Q.deg + 7 + (int32_t)UP[n & 7u]);
            lg -= fm_floorf(lg);
            touched(V_GLASS, S()->root * 2.0f * fm_exp2f(lg), faded(k & 1u, 0.105f * w * (1.0f - 0.45f * u)), (n & 1u ? 1.0f : -1.0f) * (0.12f + 0.80f * u), 0.15f + 0.25f * u, 0.0f);
            tell(0u, S()->root * 4.0f * fm_exp2f(lg), 0.5f * w, 0.6f);
        }
    }
    for (k = 0; k < 2u; k++) {                               /* the air, rising past: one band as another */
        float u = 3.0f * Q.u + 0.5f * (float)k, w;
        u -= fm_floorf(u);
        w = 4.0f * u * (1.0f - u);
        cut[k][0] = 0.022f * fm_exp2f(3.6f * u);
        cut[k][1] = 0.45f * cut[k][0];
        want[k][0] = faded(5u, 0.030f * w * w) * (k ? 1.25f : 0.75f);
        want[k][1] = faded(5u, 0.030f * w * w) * (k ? 0.75f : 1.25f);
    }
}
static OWN_FN void tube_on(float want[2][2], float cut[2][2])
{
    float to = 0.0f;
    Q.t += DT;
    if (Q.seen != leaf_n) {                                  /* the picture says */
        const uint32_t how = leaf_how;
        Q.seen = leaf_n;
        if (how >= 10u && how <= 13u && how - 10u != Q.phase) {
            Q.phase = how - 10u;
            Q.len = leaf_secs;
            Q.t = 0.0f;
        }
    } else if (Q.t > (Q.phase == 0u ? 26.0f : Q.phase == 2u ? 14.0f : Q.len)) {      /* (nobody has: by itself) */
        Q.phase = (Q.phase + 1u) & 3u;
        Q.t = 0.0f;
        Q.len = Q.phase == 1u ? 9.0f : 8.0f;
    }
    if (Q.phase == 1u) {                                     /* it comes: first only felt */
        const float x = fm_clampf(Q.t / Q.len, 0.0f, 1.0f);
        to = x * x * (3.0f - 2.0f * x);
        Q.speed = 1.0f - x * x;
    } else if (Q.phase == 2u) {                              /* it stands; a chime, the doors, and again */
        to = 0.30f;
        Q.speed = 0.0f;
        if (Q.t < DT * 1.5f) {
            touched(V_BELL, 4.0f * degree(4), 0.050f, 0.2f, 0.45f, 1.0f);
            touched(V_BELL, 4.0f * degree(2), 0.045f, 0.2f, 0.45f, 1.55f);
            touched(V_BELL, 4.0f * degree(0), 0.045f, 0.2f, 0.45f, 2.1f);
        }
    } else if (Q.phase == 3u) {
        const float x = fm_clampf(Q.t / Q.len, 0.0f, 1.0f);
        Q.speed = x * (2.0f - x);
        to = (1.0f - x) * (1.0f - x) * 1.1f;
    } else
        Q.speed = 0.0f;
    Q.near_ += (to - Q.near_) * (DT / 0.35f);
    Q.joint += DT * Q.speed * 2.3f;                          /* da-dum */
    if (Q.joint >= 1.0f) {
        const float v = 0.17f * Q.near_ * fm_minf(1.0f, Q.speed * 2.5f), at = Q.side * (Q.phase == 1u ? 1.0f - 2.0f * Q.near_ : 2.0f * Q.near_ - 1.0f);
        Q.joint -= 1.0f;
        if (v > 0.008f) {
            touched(V_KNOCK, 74.0f, v, at, 0.25f, 0.0f);
            touched(V_KNOCK, 66.0f, v * 0.8f, at, 0.25f, 0.13f / fm_maxf(Q.speed, 0.35f));
        }
    }
    want[0][0] = 0.024f + 0.215f * Q.near_ * (0.35f + 0.65f * Q.speed);
    want[0][1] = want[0][0];
    cut[0][0] = 0.018f + 0.050f * Q.near_ * (0.3f + 0.7f * Q.speed);
    cut[0][1] = 0.006f;
    {
        const float at = Q.side * (Q.phase == 1u ? 1.0f - 2.0f * Q.near_ : 2.0f * Q.near_ - 1.0f), g = 0.075f * Q.near_ * Q.speed;
        want[1][0] = g * (1.0f - 0.6f * at);
        want[1][1] = g * (1.0f + 0.6f * at);
        cut[1][0] = 0.10f + 0.12f * Q.speed;
        cut[1][1] = 0.045f;
    }
    Q.hum = 0.045f * Q.near_;
    /* somebody plays; nobody has ever seen them */
    Q.phrase_t -= DT * fm_clampf(E.rate, 0.6f, 1.5f);
    if (Q.phrase_t <= 0.0f) {
        const uint32_t n = Q.beat % (Q.mlen + 1u);
        if (n == Q.mlen) {
            Q.phrase_t = span(1.6f, 5.0f);
            Q.tune[die(Q.mlen)] += die(2) ? 1 : -1;          /* (nearly the same) */
            if (die(5) == 0u)
                Q.deg = (int32_t)die(5) - 2;
        } else {
            const float hz = 4.0f * degree((Q.tune[n] < 4 ? 4 : Q.tune[n] > 15 ? 15 : Q.tune[n]) - 7 + Q.deg);
            touched(V_PAN, hz, faded(2u, 0.13f * span(0.75f, 1.1f)), -Q.side, 0.80f, 0.0f);
            if (n == 0u || die(4) == 0u)
                touched(V_PAN, 0.5f * hz, faded(2u, 0.09f), -Q.side, 0.80f, 0.02f);
            tell(0u, hz, 0.4f, 0.8f);
            Q.phrase_t = die(3) ? 0.34f : 0.68f;
        }
        Q.beat++;
    }
}
static OWN_FN void mansion_on(float want[2][2], float cut[2][2])
{
    static const int8_t GROUND[3][8] = {{0, 4, 5, 2, 3, 0, 3, 4}, {0, 6, 5, 4, 3, 2, 4, 0}, {0, 3, 4, 0, 5, 1, 4, 0}};
    const float rate = fm_clampf(E.rate, 0.7f, 1.4f);
    Q.clock += DT * (1.0f / 1.04f);                          /* the clock keeps its own time */
    if (Q.clock >= 1.0f) {
        Q.clock -= 1.0f;
        Q.tock ^= 1u;
        touched(V_TICK, Q.tock ? 1240.0f : 985.0f, Q.tock ? 0.050f : 0.042f, -0.55f, 0.30f, 0.0f);
        touched(V_KNOCK, Q.tock ? 212.0f : 178.0f, 0.020f, -0.5f, 0.30f, 0.0f);
        if (Q.strikes) {                                     /* (it strikes) */
            if (Q.tock) {
                Q.strikes--;
                touched(V_BELL, 4.0f * degree(0), 0.075f, -0.5f, 0.45f, 0.1f);
                tell(2u, 4.0f * degree(0), 0.4f, 3.0f);
            }
        }
    }
    Q.strike_t -= DT;
    if (Q.strike_t <= 0.0f) {
        Q.strike_t = span(130.0f, 240.0f);
        Q.strikes = 2u + die(6);
        bursts++;
    }
    Q.board_t -= DT;                                         /* a board, and another */
    if (Q.board_t <= 0.0f) {
        const float hz = span(120.0f, 190.0f), at = span(-0.8f, 0.8f);
        const uint32_t n = 2u + die(3);
        uint32_t i;
        for (i = 0; i < n; i++)
            touched(V_KNOCK, hz * (1.0f + 0.05f * (float)i), 0.045f * span(0.6f, 1.0f), at, 0.60f, (0.10f + 0.05f * (float)(n - i)) * (float)i * 1.2f);
        Q.board_t = span(16.0f, 44.0f);
    }
    /* the fire */
    want[0][0] = 0.012f;
    want[0][1] = 0.028f * (0.8f + 0.2f * E.tide);
    cut[0][0] = 0.030f;
    cut[0][1] = 0.010f;
    want[1][0] = want[1][1] = 0.0f;
    cut[1][0] = 0.2f;
    cut[1][1] = 0.1f;
    if (die(90) == 0u)
        Q.crack[1] += 0.020f + 0.10f * unit() * unit() * unit();
    /* the lute */
    if (Q.rest > 0.0f) {
        Q.rest -= DT;
        return;
    }
    Q.beat_t -= DT * rate;
    if (Q.beat_t <= 0.0f) {
        const uint32_t half_ = Q.beat & 3u, bar = Q.beat >> 2 & 7u;
        const int32_t r = GROUND[Q.motif % 3u][bar], c = r > 3 ? r - 7 : r;
        const float v = faded(2u, 0.105f);
        if (half_ == 0u) {
            touched(V_LUTE, 2.0f * degree(c), v, 0.30f, 0.42f, 0.0f);
            touched(V_LUTE, 4.0f * degree(c + 2), v * 0.55f, 0.36f, 0.42f, 0.045f);
            if (die(3))
                touched(V_LUTE, 4.0f * degree(c + 4), v * 0.5f, 0.40f, 0.42f, 0.09f);
            tell(2u, 2.0f * degree(c), 0.5f, 1.8f);
        } else if (half_ == 2u && die(3))
            touched(V_LUTE, 2.0f * degree(c + 4), v * 0.6f, 0.30f, 0.42f, 0.0f);
        if (half_ == 0u || die(5) > 1u) {                    /* over it, by step, and home at the end */
            const int32_t want_ = bar == 7u && half_ >= 2u ? 7 : 7 + c + (int32_t)(2u * die(3));
            Q.line += Q.line < want_ ? 1 : Q.line > want_ ? -1 : die(2) ? 1 : -1;
            Q.line = Q.line > 13 ? 12 : Q.line < 4 ? 5 : Q.line;
            touched(V_LUTE, 4.0f * degree(Q.line), v * span(0.7f, 0.95f), 0.42f, 0.42f, half_ == 0u ? 0.13f : 0.0f);
            if (die(9) == 0u)                                /* (a turn) */
                touched(V_LUTE, 4.0f * degree(Q.line + 1), v * 0.45f, 0.42f, 0.42f, 0.21f);
            tell(0u, 4.0f * degree(Q.line), 0.5f, 1.0f);
        }
        Q.beat++;
        Q.beat_t = 0.47f * (1.0f + 0.10f * (float)(bar == 7u) + 0.03f * unit());
        if (!(Q.beat & 31u) && die(3) == 0u) {               /* (it stops, to turn a page) */
            Q.rest = span(6.0f, 16.0f);
            Q.motif++;
        }
    }
}
static OWN_FN void scenes(void)
{
    float want[2][2], cut[2][2];
    uint32_t i, k, n, b;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    if (E.mode == SOUND_RUSH)
        rush_on(want, cut);
    else if (E.mode == SOUND_TUBE)
        tube_on(want, cut);
    else
        mansion_on(want, cut);
    /* ---- noise: pink enough, in two bands, each with a top and a bottom */
    for (b = 0; b < 2u; b++) {
        const float dl = (want[b][0] - Q.g[b][0]) * (0.05f / (float)N2), dr = (want[b][1] - Q.g[b][1]) * (0.05f / (float)N2), dc = (cut[b][0] - Q.cut[b][0]) * (0.1f / (float)N2), up_ = 1.6f + 0.11f / fm_maxf(cut[b][0], 0.012f);
        float (*q)[2] = Q.lp[b];
        for (i = 0; i < N2; i++) {
            float w, v;
            Q.g[b][0] += dl;
            Q.g[b][1] += dr;
            Q.cut[b][0] += dc;
            for (n = 0; n < 2u; n++) {
                Q.noise = Q.noise * 1664525u + 1013904223u;
                w = (float)(int32_t)Q.noise * (1.0f / 2147483648.0f);
                q[n][0] += (w - q[n][0]) * Q.cut[b][0];
                v = q[n][0] - q[n][1];
                q[n][1] += v * cut[b][1];
                (n ? air_r : air_l)[i] += Q.g[b][n] * v * up_;
            }
        }
    }
    if (Q.crack[0] > 1e-5f || Q.crack[1] > 1e-5f)            /* (a spark) */
        for (i = 0; i < N2; i++) {
            const float d = Q.crack[1] * 0.10f;
            Q.crack[1] -= d;
            Q.crack[0] += d - Q.crack[0] * 0.22f;
            air_r[i] += Q.crack[0] * 0.9f;
            air_l[i] += Q.crack[0] * 0.3f;
        }
    for (i = 0; i < N; i++) {                                /* (and the place it is in) */
        send_l[i] += 0.30f * air_l[2u * i];
        send_r[i] += 0.30f * air_r[2u * i];
    }
    /* ---- what has been touched */
    for (n = 0; n < NSV; n++) {
        const float l = Q.v[n].l, r = Q.v[n].r, s = Q.v[n].send;
        if (Q.v[n].wait > 0.0f) {
            Q.v[n].wait -= DT;
            continue;
        }
        for (k = 0; k < 4u; k++) {
            float g = Q.v[n].now[k], d;
            uint32_t p = Q.v[n].ph[k], ip = Q.v[n].inc[k];
            if (Q.v[n].a[k] < 2e-5f && g < 2e-5f) {
                Q.v[n].a[k] = Q.v[n].now[k] = 0.0f;
                continue;
            }
            d = (Q.v[n].a[k] - g) * (1.0f / FN) * 0.62f;
            for (i = 0; i < N; i++) {
                float v;
                g += d;
                v = g * isin(p);
                p += ip;
                near_l[i] += v * l;
                near_r[i] += v * r;
                send_l[i] += v * s * (0.6f + 0.4f * l);
                send_r[i] += v * s * (0.6f + 0.4f * r);
            }
            Q.v[n].ph[k] = p;
            Q.v[n].now[k] = g;
            Q.v[n].a[k] *= Q.v[n].fall[k];
        }
    }
    {                                                        /* one low note in each ear, the beat apart; and in the TUBE its motors */
        const float r = S()->root * 2.0f, g1 = (E.mode == SOUND_MANSION ? 0.036f : 0.060f) * (0.75f + 0.25f * E.tide) * fm_minf(1.0f, E.age * 0.2f), d = (g1 - Q.low) * (1.0f / FN), dh = (Q.hum - Q.air) * (1.0f / FN);
        const uint32_t a = (uint32_t)((r - 0.5f * E.beat) * turn), c = (uint32_t)((r + 0.5f * E.beat) * turn), e = (uint32_t)(1.5f * r * turn), f = (uint32_t)(2.004f * r * turn);
        float g = Q.low, h = Q.air;
        for (i = 0; i < N; i++) {
            g += d;
            h += dh;
            near_l[i] += g * isin(Q.lph[0]) + h * isin(Q.hph[0]);
            near_r[i] += g * isin(Q.lph[1]) + h * isin(Q.hph[1]);
            Q.lph[0] += a;
            Q.lph[1] += c;
            Q.hph[0] += e;
            Q.hph[1] += f;
        }
        Q.low = g1;
        Q.air = Q.hum;
    }
    E.sync += (0.5f + 0.3f * E.tide - E.sync) * (DT / 3.0f);
}
#undef Q
#endif
