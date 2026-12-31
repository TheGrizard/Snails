/* SPDX-License-Identifier: MPL-2.0 */
/* BOOK (part of snail.c): pages (book.h is what is seen). (The owner's: "Sound could be delayed papery wooshes and creaks binaural".)
 *
 *   LEAVES   a page goes over: air, and the paper bending, from one side of the head to the other as the page does, and it lies down. The picture says when; without it (another picture) the breath does
 *   AGAIN    each comes back three times, duller, from other places, and those come back themselves: a long room with a great deal of paper in it
 *   CREAKS   the binding, or a shelf, or a chair somebody has sat back in: wood that sticks and slips. Not often, never near, never the same place
 *   WHAT IT LEAVES   there are strings in it, that nobody touches: the air of each page goes through ten of them, tuned, and they go on. So every page has a chord, and it is made of nothing but
 *            paper. As one dies away the next is turned
 *   UNDER    one low note in each ear, the beat apart */
#ifdef TYPES
#define NPG 4u                                                /* pages in the air */
#define NSG 5u                                               /* strings to a chord, a pair to each */
#define NECHO 8192u                                           /* a second and a half, at 5.5 kHz */
typedef struct {
    int16_t echo[NECHO];
    struct { float t, len, vol, lp[3], res[2], c1, c2, from, to, crack, push, hz, puff; uint32_t how, noise, at; float ring[32], farlp; } pg[NPG];
    struct { float re[2], im[2], c[2], s[2], in, keep; } z[3][NSG];
    struct { float t, len, ph, rate, vol, side, res[3][2], push, w[3], k[3], ring[16]; uint32_t at; float farlp; } cr;
    struct { float t, vol; uint32_t ph; } land;
    uint32_t w, bank, turned, seen, own, was_in, due, noise, lph[2];
    float since, last, creak_t, gap, elp[3], fb, low, prev[2][2];
    int32_t deg;
} paper_t;
#else
#define Q one.paper
static volatile uint32_t leaf_n, leaf_how;
static volatile float leaf_secs;
void snail_leaf(uint32_t how, float secs)
{
    leaf_how = how;
    leaf_secs = secs;
    leaf_n++;
}
static COLD_FN void paper_chord(void)                                /* another chord, on the strings that have been quiet longest */
{
    static const uint8_t VOICE[5][NSG] = {{0, 4, 7, 9, 14}, {0, 4, 8, 11, 13}, {0, 3, 7, 10, 14}, {0, 5, 7, 11, 16}, {0, 4, 6, 9, 15}};
    static const int8_t MOVE[6] = {2, -2, 3, -3, 1, -1};
    const uint32_t v = die(5);
    uint32_t i, k;
    Q.deg += MOVE[die(6)];
    Q.deg = Q.deg > 5 ? 0 : Q.deg < -3 ? 1 : Q.deg;
    Q.bank = (Q.bank + 1u) % 3u;
    for (i = 0; i < NSG; i++) {
        float hz = S()->root * fm_exp2f(astray(1.0f + step_lg(S(), Q.deg + 7 + (int32_t)VOICE[v][i]) - 1.0f));
        while (hz > 820.0f)
            hz *= 0.5f;
        for (k = 0; k < 2u; k++) {
            const float w = (hz + (k ? 0.5f : -0.5f) * (i == 0u ? E.beat : 0.35f + 0.13f * (float)i)) * (6.2831853f / SN_SR);
            Q.z[Q.bank][i].c[k] = fm_cosf(w);
            Q.z[Q.bank][i].s[k] = fm_sinf(w);
        }
        Q.z[Q.bank][i].in = faded(i, 0.00185f * fm_minf(1.0f, 0.2f + 170.0f / hz) * span(0.7f, 1.15f));
        Q.z[Q.bank][i].keep = 1.0f - 1.0f / (SN_SR * (i == 0u ? 8.0f : 7.0f * fm_minf(1.0f, 330.0f / hz) + 1.2f));
        tell(i ? 0u : 2u, hz, 0.4f, 7.0f);
    }
}
static COLD_FN void paper_page(uint32_t how, float secs)
{
    uint32_t i, best = 0u;
    for (i = 0; i < NPG; i++) {
        if (!Q.pg[i].how) {
            best = i;
            break;
        }
        if (Q.pg[i].t > Q.pg[best].t)
            best = i;
    }
    if (Q.pg[best].how)
        return;
    clear(&Q.pg[best], sizeof Q.pg[best]);
    Q.pg[best].how = how;
    Q.pg[best].len = fm_clampf(secs, 0.8f, 6.0f);
    Q.pg[best].vol = span(0.75f, 1.1f) * (secs < 2.5f ? 0.72f : 1.0f);
    Q.pg[best].from = how == 3u ? -0.85f : 0.85f;
    Q.pg[best].to = how == 2u ? 0.35f : -Q.pg[best].from;
    Q.pg[best].noise = rnd() | 1u;
    Q.pg[best].hz = span(0.55f, 0.95f);
    if (Q.last > 3.4f && how != 2u) {
        paper_chord();
        Q.last = 0.0f;
    }
    Q.turned++;
    if ((how == 2u && die(3)) || (how == 1u && die(5) == 0u))
        Q.creak_t = fm_minf(Q.creak_t, span(0.2f, 0.9f));    /* (the binding) */
}
static COLD_FN void paper_creak(void)
{
    static const float WOOD[4][3] = {{196.0f, 437.0f, 905.0f}, {148.0f, 392.0f, 760.0f}, {233.0f, 521.0f, 1130.0f}, {171.0f, 338.0f, 842.0f}};
    const uint32_t w = die(4);
    const float up_ = span(0.9f, 1.12f);
    uint32_t i;
    clear(&Q.cr, sizeof Q.cr);
    Q.cr.len = span(0.9f, 2.3f);
    Q.cr.rate = span(9.0f, 17.0f);
    Q.cr.vol = span(0.5f, 1.0f);
    Q.cr.side = (die(2) ? 1.0f : -1.0f) * span(0.35f, 0.95f);
    for (i = 0; i < 3u; i++) {
        const float r = 1.0f - 1.0f / (SN_SR * (i == 0u ? 0.020f : i == 1u ? 0.012f : 0.006f)), a = WOOD[w][i] * up_ * (6.2831853f / SN_SR);
        Q.cr.w[i] = 2.0f * r * fm_cosf(a);
        Q.cr.k[i] = r * r;
    }
}
static COLD_FN void paper_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    Q.noise = rnd() | 1u;
    Q.seen = leaf_n;
    Q.last = 9.0f;
    Q.creak_t = span(9.0f, 16.0f);
    Q.cr.t = 9.0f;
    Q.land.t = 9.0f;
    Q.since = 13.0f;
    for (i = 0; i < 2u; i++)
        Q.lph[i] = rnd();
}
static float page_speed(uint32_t how, float x)               /* how fast it is going, 0..1; with a last breath of air as it comes down */
{
    float y, d;
    if (how == 2u) {
        if (x < 0.40f)
            return 0.75f * 6.25f * x * (0.40f - x) * 4.0f;
        if (x < 0.64f)
            return 0.0f;
        y = (x - 0.64f) * (1.0f / 0.36f);
        return 0.70f * 4.0f * y * (1.0f - y);
    }
    d = (x - 0.84f) * (1.0f / 0.15f);
    y = 4.0f * x * (1.0f - x);
    return y * y * (0.4f + 0.6f * y) + (d * d < 1.0f ? 0.38f * (1.0f - d * d) * (1.0f - d * d) : 0.0f);
}
static OWN_FN void paper(void)
{
    static const uint16_t TAP[3] = {2047u, 3389u, 5431u};    /* (0.37, 0.61 and 0.99 of a second) */
    static const float SIDE[3] = {-0.75f, 0.80f, -0.30f}, LOUD[3] = {0.52f, 0.42f, 0.36f};
    float mono[N2], slow[N], g0, g1, d;
    uint32_t i, j, k, n;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = slow[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = mono[i] = 0.0f;
    /* ---- when: the picture says; or nobody does */
    Q.since += DT;
    Q.last += DT;
    if (Q.seen != leaf_n) {
        Q.seen = leaf_n;
        if (E.age > 0.3f && leaf_how < 5u)
            paper_page(leaf_how == 4u ? 1u : leaf_how, leaf_secs);
        if (leaf_how == 4u)
            Q.creak_t = 0.25f;                               /* (its cover) */
        Q.since = 0.0f;
        Q.own = 0u;
    }
    if (Q.since > 24.0f)
        Q.own = 1u;
    if (Q.own && Q.due) {
        Q.gap -= DT;
        if (Q.gap <= 0.0f) {
            Q.due--;
            Q.gap = span(0.45f, 0.75f);
            paper_page(1u, 2.1f);
        }
    } else if (Q.own && E.tide_ph > 0.42f && Q.was_in) {
        const float q = unit();
        if (q < 0.12f)
            paper_page(2u, 5.0f);
        else if (q > 0.88f) {
            Q.due = 2u + die(2);
            Q.gap = 0.0f;
        } else
            paper_page(1u, span(2.7f, 3.5f));
    }
    Q.was_in = E.tide_ph <= 0.42f;
    /* ---- pages */
    for (n = 0; n < NPG; n++) {
        const float x0 = Q.pg[n].t / Q.pg[n].len, x1 = (Q.pg[n].t + DT) / Q.pg[n].len;
        float v, side, near_, far_, late, v1, c1, c2, r, w, vol;
        if (!Q.pg[n].how)
            continue;
        Q.pg[n].t += DT;
        if (x0 >= 1.05f) {
            Q.pg[n].how = 0u;
            continue;
        }
        v1 = page_speed(Q.pg[n].how, fm_minf(x1, 1.0f));
        v = Q.pg[n].push;                                    /* (where it had got to) */
        Q.pg[n].push = v1;
        side = Q.pg[n].how == 2u ? Q.pg[n].from + (Q.pg[n].to - Q.pg[n].from) * 4.0f * x0 * fm_maxf(1.0f - x0, 0.0f) : Q.pg[n].from + (Q.pg[n].to - Q.pg[n].from) * smooth(fm_minf(x0, 1.0f));
        near_ = 0.52f * (1.0f + 0.25f * fm_fabsf(side));             /* (never loud: it was once said of a wind in here that it was) */
        far_ = 0.52f * (1.0f - 0.72f * fm_fabsf(side));
        late = 14.0f * fm_fabsf(side);                       /* (two thirds of a millisecond, at the most) */
        c1 = (0.10f + 0.34f * v1) * Q.pg[n].hz;
        c2 = 0.035f + 0.05f * v1;
        r = 0.955f;
        w = 2.0f * r * fm_cosf(6.2831853f * (1500.0f + 1900.0f * unit()) * (1.0f / (2.0f * SN_SR)));          /* (each crease has a note of its own) */
        vol = Q.pg[n].vol;
        if (x0 < 0.93f && x1 >= 0.93f && Q.pg[n].how != 2u) {
            Q.land.t = 0.0f;
            Q.land.vol = vol;
            Q.land.ph = 0u;
        }
        for (i = 0; i < N2; i++) {
            const float sp = v + (v1 - v) * ((float)i * (1.0f / (float)N2));
            float a, o, s;
            uint32_t q;
            Q.pg[n].noise = Q.pg[n].noise * 1664525u + 1013904223u;
            a = (float)(int32_t)Q.pg[n].noise * (1.0f / 2147483648.0f);
            Q.pg[n].lp[0] += (a - Q.pg[n].lp[0]) * c1;
            Q.pg[n].lp[1] += (Q.pg[n].lp[0] - Q.pg[n].lp[1]) * c1;
            Q.pg[n].lp[2] += (Q.pg[n].lp[1] - Q.pg[n].lp[2]) * c2;
            o = (Q.pg[n].lp[1] - Q.pg[n].lp[2]) * sp * 0.62f;
            if ((Q.pg[n].noise >> 13 & 1023u) < (uint32_t)(int32_t)(13.0f * sp))           /* a crease gives */
                Q.pg[n].crack += (0.15f + a * a * 0.85f) * (a > 0.0f ? 1.0f : -1.0f);
            s = Q.pg[n].crack * 0.30f;
            Q.pg[n].crack -= s;
            s = s * 0.55f + w * Q.pg[n].res[0] - r * r * Q.pg[n].res[1];
            Q.pg[n].res[1] = Q.pg[n].res[0];
            Q.pg[n].res[0] = s;
            o = (o + 0.030f * s * (0.4f + sp)) * vol;
            mono[i] += o;
            Q.pg[n].at = (Q.pg[n].at + 1u) & 31u;
            Q.pg[n].ring[Q.pg[n].at] = o;
            q = (uint32_t)(int32_t)late;
            a = late - (float)q;
            s = Q.pg[n].ring[(Q.pg[n].at - q) & 31u] * (1.0f - a) + Q.pg[n].ring[(Q.pg[n].at - q - 1u) & 31u] * a;
            Q.pg[n].farlp += (s - Q.pg[n].farlp) * (1.0f - 0.72f * fm_fabsf(side));
            if (side > 0.0f) {
                air_r[i] += o * near_;
                air_l[i] += Q.pg[n].farlp * far_;
            } else {
                air_l[i] += o * near_;
                air_r[i] += Q.pg[n].farlp * far_;
            }
        }
    }
    for (i = 0; i < N; i++)
        slow[i] = 0.5f * (mono[2u * i] + mono[2u * i + 1u]);
    /* ---- the strings: every page's air goes through them */
    for (j = 0; j < 3u; j++) {
        const int now = j == Q.bank, next = j == (Q.bank + 1u) % 3u;
        for (n = 0; n < NSG; n++) {
            const float keep = next ? 0.99978f : Q.z[j][n].keep, in = now ? Q.z[j][n].in : 0.0f, away = 0.55f * (n & 1u ? 1.0f : -1.0f) * (float)n * 0.25f;
            for (k = 0; k < 2u; k++) {
                const float c = Q.z[j][n].c[k] * keep, s = Q.z[j][n].s[k] * keep, g = 1.0f + (k ? away : -away);
                float a = Q.z[j][n].re[k], b = Q.z[j][n].im[k], *o = k ? near_r : near_l, *q = k ? send_r : send_l;
                if (in <= 0.0f && a * a + b * b < 1e-10f)
                    continue;
                for (i = 0; i < N; i++) {
                    const float t = a * c - b * s + slow[i] * in * 4.6f;
                    b = a * s + b * c;
                    a = t;
                    o[i] += b * g * 0.55f;
                    q[i] += b * g * 0.55f;
                }
                Q.z[j][n].re[k] = a;
                Q.z[j][n].im[k] = b;
            }
        }
    }
    /* ---- it lies down */
    if (Q.land.t < 0.9f) {
        const uint32_t inc = (uint32_t)(68.0f * TURN);
        const float t = Q.land.t, t1 = t + DT;
        g0 = 0.050f * Q.land.vol * smooth(fm_minf(t * 16.0f, 1.0f)) * fm_expf(t * -7.0f);
        g1 = 0.050f * Q.land.vol * smooth(fm_minf(t1 * 16.0f, 1.0f)) * fm_expf(t1 * -7.0f);
        d = (g1 - g0) * (1.0f / FN);
        for (i = 0; i < N; i++) {
            g0 += d;
            near_l[i] += g0 * isin(Q.land.ph);
            near_r[i] += g0 * 0.7f * isin(Q.land.ph);
            Q.land.ph += inc;
        }
        Q.land.t = t1;
    }
    /* ---- wood */
    Q.creak_t -= DT;
    if (Q.creak_t <= 0.0f && E.age > 5.0f) {
        paper_creak();
        Q.creak_t = span(13.0f, 34.0f);
    }
    if (Q.cr.t < Q.cr.len + 0.2f) {
        const float x = fm_minf(Q.cr.t / Q.cr.len, 1.0f), env = 4.0f * x * (1.0f - x), side = Q.cr.side, late = 7.0f * fm_fabsf(side), near_ = 1.0f + 0.2f * fm_fabsf(side), far_ = 1.0f - 0.55f * fm_fabsf(side), rate = Q.cr.rate * (0.55f + 0.9f * env) * (1.0f / SN_SR);
        for (i = 0; i < N; i++) {
            float o = 0.0f, s, a;
            uint32_t q;
            Q.cr.ph += rate;
            if (Q.cr.ph >= 1.0f) {                           /* it slips */
                Q.cr.ph -= 1.0f + 0.35f * unit();
                Q.cr.push += env * span(0.35f, 1.0f);
            }
            s = Q.cr.push * 0.16f;                           /* (softly) */
            Q.cr.push -= s;
            for (k = 0; k < 3u; k++) {
                static const float G[3] = {0.050f, 0.040f, 0.022f};
                const float y = s + Q.cr.w[k] * Q.cr.res[k][0] - Q.cr.k[k] * Q.cr.res[k][1];
                Q.cr.res[k][1] = Q.cr.res[k][0];
                Q.cr.res[k][0] = y;
                o += y * G[k];
            }
            o *= Q.cr.vol * 0.85f;
            slow[i] += o * 0.9f;
            Q.cr.at = (Q.cr.at + 1u) & 15u;
            Q.cr.ring[Q.cr.at] = o;
            q = (uint32_t)(int32_t)late;
            a = late - (float)q;
            s = Q.cr.ring[(Q.cr.at - q) & 15u] * (1.0f - a) + Q.cr.ring[(Q.cr.at - q - 1u) & 15u] * a;
            Q.cr.farlp += (s - Q.cr.farlp) * (1.0f - 0.6f * fm_fabsf(side));
            near_l[i] += 0.5f * (side > 0.0f ? Q.cr.farlp * far_ : o * near_);
            near_r[i] += 0.5f * (side > 0.0f ? o * near_ : Q.cr.farlp * far_);
            send_l[i] += o * 0.5f;
            send_r[i] += o * 0.5f;
        }
        Q.cr.t += DT;
    }
    /* ---- and again, from other places */
    for (i = 0; i < N; i += 2u) {
        float x = 0.5f * (slow[i] + slow[i + 1u]), l = 0.0f, r = 0.0f;
        for (k = 0; k < 3u; k++) {
            const uint32_t at = Q.w - TAP[k];
            const int right = SIDE[k] > 0.0f;
            const float a = (float)Q.echo[at & (NECHO - 1u)] * (1.0f / 32768.0f), b = (float)Q.echo[(at - 3u) & (NECHO - 1u)] * (1.0f / 32768.0f), m = fm_fabsf(SIDE[k]);
            Q.elp[k] += (b - Q.elp[k]) * 0.5f;
            l += LOUD[k] * (right ? Q.elp[k] * (1.0f - 0.7f * m) : a);
            r += LOUD[k] * (right ? a : Q.elp[k] * (1.0f - 0.7f * m));
            if (k == 2u) {
                Q.fb += (a - Q.fb) * 0.55f;
                x += 0.46f * Q.fb;
            }
        }
        Q.echo[Q.w++ & (NECHO - 1u)] = (int16_t)(int32_t)(fm_clampf(x, -0.98f, 0.98f) * 32767.0f);
        near_l[i] += 0.5f * (Q.prev[0][0] + l);
        near_r[i] += 0.5f * (Q.prev[1][0] + r);
        near_l[i + 1u] += l;
        near_r[i + 1u] += r;
        send_l[i] += 0.4f * l + 0.35f * slow[i];
        send_r[i] += 0.4f * r + 0.35f * slow[i];
        send_l[i + 1u] += 0.4f * l + 0.35f * slow[i + 1u];
        send_r[i + 1u] += 0.4f * r + 0.35f * slow[i + 1u];
        Q.prev[0][0] = l;
        Q.prev[1][0] = r;
    }
    {                                                        /* one to each ear, the beat apart */
        const uint32_t a = (uint32_t)((S()->root * 2.0f - 0.5f * E.beat) * turn), b = (uint32_t)((S()->root * 2.0f + 0.5f * E.beat) * turn);
        float g = Q.low;
        g1 = faded(6u, 0.050f) * (0.75f + 0.25f * E.tide) * fm_minf(1.0f, E.age * 0.2f);
        d = (g1 - g) * (1.0f / FN);
        for (i = 0; i < N; i++) {
            g += d;
            near_l[i] += g * isin(Q.lph[0]);
            near_r[i] += g * isin(Q.lph[1]);
            Q.lph[0] += a;
            Q.lph[1] += b;
        }
        Q.low = g1;
    }
    E.sync += (0.5f + 0.3f * E.tide - E.sync) * (DT / 3.0f);
}
#undef Q
#endif
