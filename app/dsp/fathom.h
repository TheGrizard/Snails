/* SPDX-License-Identifier: MPL-2.0 */
/* FATHOM (part of snail.c): the bottom of the sea. (The owner's: "some underwater deep sea drones and distant noises and clangs".)
 *
 *   PRESSURE  the drone: six voices on the shell's own steps, each let up out of the dark over a quarter of a minute and let down again, never all of
 *             them, each a hair apart in the two ears. Under them two low notes, one to an ear, as far apart as the pulse: a true binaural beat
 *   METAL     what is down there, struck, a long way off: a hull, a pipe, a hatch, a chain running out. Each is a body: a dozen modes at the
 *             places that plates, bars and shells have them, in pairs that are not quite the same (nothing that size is even), so it wavers as it
 *             dies. Nothing hits it hard: the blow is a push of some hundredths of a second, and the water keeps the edge of it. It is heard
 *             twice more, off the bottom and off the top; and after some seconds, maybe, something answers, further away
 *   STRAIN    the same bodies, leaned on: they stick and they slip, eight to thirty times a second, and creak. Their notes stay where they are
 *   IT        something very large, that purrs: two low notes swelling at the pulse. It passes, from one side to the other
 *   WATER     hardly any: a low rush, far under the rest, and seldom a few large bubbles
 *
 * With SUNKEN on the screen the blows come from the tower that the light comes from, and it is where it is seen (snail_place). */
#ifdef TYPES
#define FVO 6u
#define FBODY 3u
#define FMODE 12u
#define FECHO 2048u                      /* a fifth of a second: the way by the bottom, and by the top */
#define FBUB 5u
typedef struct { uint32_t ph[2], inc[2], n; float a, lv, t, len, side, lg, l, r; } fvo_t;
typedef struct { float x[FMODE], y[FMODE], c[FMODE], s[FMODE], k[FMODE], push, dp, soft_, lp, lp2, side, dist, l, r, hz, was[8], shade; uint32_t kind; } fbody_t;
typedef struct { uint32_t ph; float inc, a, d, l, r; int32_t wait; } fbub_t;
typedef struct {
    fvo_t v[FVO];
    fbody_t b[FBODY];
    fbub_t bub[FBUB];
    int16_t echo[FECHO];
    uint32_t w, next, chain, chain_b, lean_b, slips, bubs;
    uint32_t low[2], it[3];
    float strike_t, answer_t, chain_t, chain_dt, lean_t, slip_t, slip_dt, bub_t, voice_t, it_t, it_side, it_dist, it_on, it_way, wash, wash2, cut, bub_side, el, er, lowa, mlp[FBODY], out[4];
    walk_t dark, tide;
} fathom_t;
#else
#define Q one.fathom
/* where the modes of things are: a plate, a bar with its ends free, a shell, a chain's link */
static const float FMODES[4][FMODE / 2u] = {
    {1.0f, 1.58f, 2.14f, 2.92f, 3.65f, 5.03f},
    {1.0f, 2.756f, 5.404f, 8.933f, 1.51f, 3.83f},
    {1.0f, 1.21f, 1.83f, 2.55f, 3.42f, 4.36f},
    {1.0f, 1.47f, 2.31f, 3.12f, 3.89f, 5.2f},
};
static void fbody(uint32_t i, uint32_t kind, float hz, float secs, float side, float dist)
{
    fbody_t *b = &Q.b[i];
    uint32_t k;
    b->kind = kind;
    b->hz = hz;
    b->side = side;
    b->dist = dist;
    for (k = 0; k < FMODE; k++) {
        float n = FMODES[kind][k / 2u], f = hz * n * (1.0f + (k & 1u ? 0.0016f + 0.0050f * unit() : 0.0f)) + (k & 1u ? 0.22f : 0.0f), ring = secs / (0.7f + 0.3f * n * fm_sqrtf(n)), g = fm_expf(-6.9f / (ring * SN_SR)), w = f * (FM_TWO_PI / SN_SR);
        b->x[k] = b->y[k] = 0.0f;
        b->c[k] = g * fm_cosf(w);
        b->s[k] = g * fm_sinf(w);
        b->k[k] = f > 3600.0f ? 0.0f : (0.35f + 0.65f * unit()) * fm_expf(-(n - 1.0f) * (kind == 3u ? 0.30f : kind == 1u ? 0.17f : 0.09f)) * (k & 1u ? 0.75f : 1.0f);
    }
}
/* a low note of the shell's, between these two */
static COLD_FN float fnote(float lo, float hi)
{
    float hz = S()->root * fm_exp2f(step_lg(S(), (int32_t)die(S()->ndeg)));
    uint32_t i;
    for (i = 0; i < 8u && hz > hi; i++) hz *= 0.5f;
    for (i = 0; i < 8u && hz < lo; i++) hz *= 2.0f;
    return hz;
}
static void fpush(uint32_t i, float a, float secs)           /* a blow: so much of a push, over so long */
{
    Q.b[i].soft_ = fm_clampf(0.0040f / secs, 0.20f, 0.60f);
    Q.b[i].push = fm_minf(Q.b[i].push + a, 1.6f);
    Q.b[i].dp = fm_expf(-1.0f / (secs * SN_SR));
}
static COLD_FN uint32_t fquiet(void)                                 /* the body that has died away most */
{
    uint32_t i, k, n = 0;
    float best = 1e9f;
    for (i = 0; i < FBODY; i++) {
        float e = Q.b[i].push * 9.0f;
        for (k = 0; k < FMODE; k++)
            e += Q.b[i].x[k] * Q.b[i].x[k] + Q.b[i].y[k] * Q.b[i].y[k];
        if ((Q.chain && Q.chain_b == i) || (Q.slips && Q.lean_b == i))
            e += 1e6f;
        if (e < best) {
            best = e;
            n = i;
        }
    }
    return n;
}
static COLD_FN void fstrike(int answer)
{
    uint32_t i = fquiet(), kind = answer ? (die(3) ? 0u : 2u) : die(20), seen = places_used && place_to[0].dist >= 0.0f;
    float side = seen ? place_to[0].side : span(-0.95f, 0.95f), dist = seen ? place_to[0].dist : span(4.0f, 11.0f), a;
    if (answer) {                                            /* (from the other way, and further) */
        side = -side * span(0.4f, 1.0f);
        dist += 6.0f;
    }
    if (kind < 11u) {                                        /* a hull */
        float hz = fnote(84.0f, 168.0f);
        fbody(i, answer ? kind : 0u, hz, span(7.0f, 12.0f), side, dist);
        a = span(0.7f, 1.0f);
        fpush(i, a, 0.012f);
        tell(1u, hz, a, 4.0f);
    } else if (kind < 15u) {                                  /* a pipe */
        float hz = fnote(116.0f, 232.0f);
        fbody(i, 1u, hz, span(5.0f, 8.0f), side, dist);
        a = span(0.45f, 0.75f);
        fpush(i, a, 0.008f);
        tell(1u, hz, a, 3.0f);
    } else if (kind < 19u) {                                  /* a hatch: it shuts, and it bounces */
        float hz = fnote(120.0f, 240.0f);
        fbody(i, 2u, hz, span(4.0f, 7.0f), side, dist);
        a = span(0.6f, 0.9f);
        fpush(i, a, 0.010f);
        tell(1u, hz, a, 3.0f);
        Q.chain = 1u + die(2);
        Q.chain_b = i;
        Q.chain_t = span(0.24f, 0.42f);
        Q.chain_dt = 0.55f;
    } else if (!Q.chain) {                                   /* a chain, running out: one blow in twenty, low, soft and in no hurry (it was one in ten, twice as high and twice as long: "too loud and busy") */
        float hz = fnote(200.0f, 370.0f);
        fbody(i, 3u, hz, 1.3f, side, dist + 4.0f);
        a = 0.5f;
        fpush(i, 0.09f, 0.007f);
        tell(1u, hz, 0.3f, 0.5f);
        Q.chain = 4u + die(5);
        Q.chain_b = i;
        Q.chain_t = Q.chain_dt = span(0.34f, 0.50f);
    } else
        return;
    clangs++;
    if (!answer) {
        if (unit() < 0.55f)
            Q.answer_t = span(3.2f, 6.5f);
        if (++Q.next % 5u == 0u)
            bursts++;
    }
}
static COLD_FN void fathom_born(void)
{
    uint32_t i;
    clear(&Q, sizeof Q);
    wander_init(&Q.dark, 26.0f);
    wander_init(&Q.tide, 15.0f);
    for (i = 0; i < FBODY; i++)
        fbody(i, 0u, 60.0f, 1.0f, 0.0f, 9.0f);
    for (i = 0; i < FVO; i++)
        Q.v[i].t = Q.v[i].len = 1.0f;
    Q.strike_t = span(6.0f, 9.0f);
    Q.answer_t = -1.0f;
    Q.lean_t = span(20.0f, 34.0f);
    Q.bub_t = span(24.0f, 50.0f);
    Q.it_t = span(26.0f, 44.0f);
    Q.it_dist = 12.0f;
    Q.cut = 0.1f;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
}
static OWN_FN void fathom(void)
{
    const shell_t *s = S();
    float dt = DT * E.rate, el[N], er[N], deep_l[N], deep_r[N], x, y, cut;
    uint32_t i, k, n, up_ = 0;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = el[i] = er[i] = deep_l[i] = deep_r[i] = 0.0f;
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    /* ---- pressure */
    for (i = 0; i < FVO; i++)
        up_ += Q.v[i].t < Q.v[i].len;
    Q.voice_t -= dt;
    if (Q.voice_t <= 0.0f && up_ < 5u)
        for (i = 0; i < FVO; i++)
            if (Q.v[i].t >= Q.v[i].len && Q.v[i].lv < 1e-4f) {
                fvo_t *v = &Q.v[i];
                uint32_t deg = 0, low = up_ == 0u || (Q.next + i) % 3u == 0u;
                float oct;
                for (n = 0; n < 6u; n++) {                   /* (one that isn't up already) */
                    deg = low ? (die(3) ? 0u : (uint32_t)die(s->ndeg)) : (uint32_t)die(s->ndeg);
                    oct = low ? 0.0f : 1.0f + (float)die(2) + (unit() < 0.25f ? 1.0f : 0.0f);
                    v->lg = astray(oct + step_lg(s, (int32_t)deg));
                    for (k = 0; k < FVO; k++)
                        if (k != i && Q.v[k].t < Q.v[k].len && fm_fabsf(Q.v[k].lg - v->lg) < 0.05f)
                            break;
                    if (k == FVO)
                        break;
                }
                v->t = 0.0f;
                v->len = span(20.0f, 42.0f);
                v->a = (low ? 0.21f : 0.20f) * span(0.7f, 1.0f) / (1.0f + 0.28f * fm_maxf(0.0f, v->lg - 1.0f));
                v->side = low ? 0.25f * (2.0f * unit() - 1.0f) : span(-0.9f, 0.9f);
                v->n = die(2);
                Q.voice_t = up_ < 2u ? span(1.0f, 3.0f) : span(4.0f, 11.0f);
                tell(0u, s->root * fm_exp2f(v->lg), v->a, v->len / fm_maxf(E.rate, 0.25f) * 0.7f);
                break;
            }
    for (i = 0; i < FVO; i++) {
        fvo_t *v = &Q.v[i];
        float hz, to, dl, dr, p;
        ear_t h;
        if (v->t >= v->len && v->lv < 1e-4f) {
            v->lv = v->l = v->r = 0.0f;
            continue;
        }
        v->t += dt;
        p = fm_clampf(v->t / v->len, 0.0f, 1.0f);
        to = v->t >= v->len ? 0.0f : p < 0.35f ? smooth(p * (1.0f / 0.35f)) : p > 0.55f ? smooth((1.0f - p) * (1.0f / 0.45f)) : 1.0f;
        v->lv += (to - v->lv) * (DT / 0.4f);
        hz = s->root * fm_exp2f(v->lg);
        h = head(hz, v->side);
        p = faded(i, v->a) * v->lv * (0.86f + 0.14f * E.tide);
        dl = (p * h.l - v->l) * (1.0f / FN);
        dr = (p * h.r - v->r) * (1.0f / FN);
        v->inc[0] = (uint32_t)(hz * turn);
        v->inc[1] = (uint32_t)((hz + 0.11f + 0.07f * (float)i) * turn);
        {
            const float *t = s->tab[v->n];                   /* the shell's two low waves; the water takes the top off them */
            uint32_t a = v->ph[0], b = v->ph[1], ia = v->inc[0], ib = v->inc[1];
            float l = v->l, r = v->r;
            for (k = 0; k < N; k++) {
                l += dl;
                r += dr;
                deep_l[k] += look(t, a) * l;
                deep_r[k] += look(t, b) * r;
                a += ia;
                b += ib;
            }
            v->ph[0] = a;
            v->ph[1] = b;
            v->l = l;
            v->r = r;
        }
    }
    /* through the water, twice: what is left of their overtones comes and goes, slowly, and there is less of it the deeper we are */
    y = 0.100f * fm_exp2f(1.1f * wander(&Q.dark) - 0.9f * E.depth);
    Q.cut += (y - Q.cut) * (DT / 2.0f);
    for (i = 0; i < N; i++) {
        Q.out[0] += (deep_l[i] - Q.out[0]) * Q.cut;
        Q.out[1] += (deep_r[i] - Q.out[1]) * Q.cut;
        Q.out[2] += (Q.out[0] - Q.out[2]) * Q.cut * 1.6f;
        Q.out[3] += (Q.out[1] - Q.out[3]) * Q.cut * 1.6f;
        near_l[i] += Q.out[2] * 1.25f;
        near_r[i] += Q.out[3] * 1.25f;
    }
    /* ---- metal: when */
    Q.strike_t -= dt;
    if (Q.strike_t <= 0.0f) {
        fstrike(0);
        Q.strike_t = span(9.0f, 24.0f) * (unit() < 0.2f ? 1.8f : 1.0f) / fm_clampf(crowd(), 0.5f, 2.0f);
    }
    if (Q.answer_t > 0.0f && (Q.answer_t -= dt) <= 0.0f) {
        fstrike(1);
        Q.answer_t = -1.0f;
    }
    if (Q.chain && (Q.chain_t -= DT) <= 0.0f) {
        fbody_t *b = &Q.b[Q.chain_b];
        Q.chain--;
        if (b->kind == 3u) {                                 /* link after link, faster, and then it runs out of chain */
            fpush(Q.chain_b, (0.04f + 0.06f * unit()) * (Q.chain ? 1.0f : 1.6f), 0.007f);
            Q.chain_dt = fm_maxf(0.17f, Q.chain_dt * 0.92f);
            Q.chain_t = Q.chain_dt * span(0.75f, 1.3f);
        } else {
            fpush(Q.chain_b, 0.28f * (float)(Q.chain + 1u), 0.010f);
            Q.chain_t = 0.19f;
        }
    }
    /* ---- strain: something leans on one of them, for some seconds. Each slip is one small push, and they come unevenly */
    Q.lean_t -= dt;
    if (Q.lean_t <= 0.0f) {
        if (!Q.slips) {
            i = fquiet();
            fbody(i, die(2) ? 2u : 0u, fnote(120.0f, 260.0f), 0.8f, span(-0.9f, 0.9f), span(4.0f, 9.0f));
            Q.lean_b = i;
            Q.slips = 26u + die(50);
            Q.slip_dt = span(0.10f, 0.16f);
            Q.slip_t = 0.0f;
        }
        Q.lean_t = span(26.0f, 64.0f);
    }
    if (Q.slips && (Q.slip_t -= DT) <= 0.0f) {
        Q.slips--;
        fpush(Q.lean_b, (0.05f + 0.09f * unit()) * fm_minf(1.0f, 0.15f * (float)(Q.slips + 1u)), 0.004f);
        Q.slip_dt = fm_clampf(Q.slip_dt * span(0.82f, 1.20f), 0.034f, 0.17f);
        Q.slip_t = Q.slip_dt * (unit() < 0.1f ? 3.0f : 1.0f);
    }
    /* ---- metal: how it sounds */
    for (n = 0; n < FBODY; n++) {
        fbody_t *b = &Q.b[n];
        float o[N], e = b->push, far_ = 1.0f / (1.0f + 0.16f * b->dist), c = fm_clampf(1.5f * far_, 0.25f, 0.85f), l, r, dl, dr;
        ear_t h;
        for (k = 0; k < FMODE; k++)
            e += fm_fabsf(b->x[k]) + fm_fabsf(b->y[k]);
        if (e < 2e-5f)
            continue;
        for (i = 0; i < N; i++)
            o[i] = 0.0f;
        {   /* the push: a bump, no edge to it, with a little grit in it */
            static const float LOUD[4] = {0.046f, 0.048f, 0.046f, 0.13f};
            float in_[N], loud = LOUD[b->kind], p = b->push, d = b->dp, lp = b->lp, l2 = b->lp2;
            for (i = 0; i < N; i++) {
                lp += (p - lp) * 0.016f;                     /* (it takes six milliseconds to get there) */
                l2 += (lp * (0.40f + 3.4f * (unit() - 0.5f)) - l2) * b->soft_;
                in_[i] = l2 * loud;
                p *= d;
            }
            b->push = p < 1e-6f ? 0.0f : p;
            b->lp = lp;
            b->lp2 = l2;
            for (k = 0; k < FMODE; k++) {
                float x_ = b->x[k], y_ = b->y[k], cc = b->c[k], ss = b->s[k], kk = b->k[k];
                if (kk == 0.0f)
                    continue;
                for (i = 0; i < N; i++) {
                    float nx = cc * x_ - ss * y_ + in_[i] * kk;
                    y_ = ss * x_ + cc * y_;
                    x_ = nx;
                    o[i] += y_;
                }
                b->x[k] = fm_flush(x_);
                b->y[k] = fm_flush(y_);
            }
        }
        h = head(fm_maxf(b->hz * 3.0f, 900.0f), b->side);        /* (its overtones are what tells you where) */
        l = b->l;
        r = b->r;
        e = 0.85f * (0.30f + 0.70f * far_) * faded(6u, 1.0f);
        dl = (e * h.l - l) * (1.0f / FN);
        dr = (e * h.r - r) * (1.0f / FN);
        x = Q.mlp[n];
        k = (uint32_t)(int32_t)(7.0f * fm_fabsf(b->side) + 0.4f);         /* the further ear: later, by up to two thirds of a millisecond, and duller */
        cut = 1.0f - 0.62f * fm_fabsf(b->side);
        for (i = 0; i < N; i++) {
            float v, late;
            uint32_t j;
            x += (o[i] - x) * c;                             /* (water: the further, the duller) */
            for (j = 7u; j; j--)
                b->was[j] = b->was[j - 1u];
            b->was[0] = x;
            b->shade += (b->was[k] - b->shade) * cut;
            late = b->shade;
            v = x;
            l += dl;
            r += dr;
            {
                float vl = (b->side > 0.0f ? late : v) * l, vr = (b->side > 0.0f ? v : late) * r;
                near_l[i] += vl * far_;
                near_r[i] += vr * far_;
                send_l[i] += vl * (1.10f - 0.5f * far_);
                send_r[i] += vr * (1.10f - 0.5f * far_);
                el[i] += vl;
                er[i] += vr;
            }
        }
        Q.mlp[n] = x;
        b->l = l;
        b->r = r;
    }
    /* by the bottom and by the top: 74 and 131 ms, later in the other ear */
    for (i = 0; i < N; i++) {
        uint32_t w = Q.w++ & (FECHO - 1u);
        float a = (float)Q.echo[(w - 812u) & (FECHO - 1u)] * (1.0f / 16000.0f), b = (float)Q.echo[(w - 1444u) & (FECHO - 1u)] * (1.0f / 16000.0f);
        x = fm_clampf((el[i] + er[i]) * 0.5f, -1.9f, 1.9f);
        Q.echo[w] = (int16_t)(int32_t)(x * 16000.0f);
        Q.el += (a - Q.el) * 0.30f;
        Q.er += (b - Q.er) * 0.22f;
        far_l[i] += 0.55f * Q.el + 0.20f * Q.er;
        far_r[i] += 0.20f * Q.el + 0.55f * Q.er;
        send_l[i] += 0.35f * Q.el;
        send_r[i] += 0.35f * Q.er;
    }
    /* ---- it */
    if (places_used && place_to[1].dist >= 0.0f) {           /* (seen: then it is where it is) */
        Q.it_side += (place_to[1].side - Q.it_side) * (DT / 0.5f);
        Q.it_dist += (place_to[1].dist - Q.it_dist) * (DT / 1.0f);
        Q.it_on += (1.0f - Q.it_on) * (DT / 5.0f);
        Q.it_t = span(30.0f, 60.0f);
    } else {
        Q.it_t -= dt;
        if (Q.it_t <= 0.0f && Q.it_way == 0.0f) {
            Q.it_way = die(2) ? 1.0f : -1.0f;
            Q.it_side = -Q.it_way;
            Q.it_t = 34.0f;
        } else if (Q.it_t <= 0.0f) {
            Q.it_way = 0.0f;
            Q.it_t = span(30.0f, 70.0f);
        }
        if (Q.it_way != 0.0f) {
            Q.it_side = fm_clampf(Q.it_side + Q.it_way * dt * (2.0f / 34.0f), -1.0f, 1.0f);
            Q.it_dist += (5.0f + 5.0f * fm_fabsf(Q.it_side) - Q.it_dist) * (DT / 1.0f);
        }
        Q.it_on += ((Q.it_way != 0.0f ? 1.0f : 0.0f) - Q.it_on) * (DT / 5.0f);
    }
    if (Q.it_on > 1e-4f) {
        float hz = s->root * (s->root > 54.0f ? 0.75f : 1.0f), g = faded(5u, 0.19f) * Q.it_on / (1.0f + 0.10f * Q.it_dist), l0 = Q.lowa;
        uint32_t p = E.beat_ph, dp = E.beat_inc, i0 = (uint32_t)(hz * turn), i1 = (uint32_t)(hz * 1.5f * turn), i2 = (uint32_t)(hz * 3.0f * turn);
        ear_t h = head(hz * 3.0f, Q.it_side);
        p -= dp * N;
        for (i = 0; i < N; i++) {                            /* it swells once a pulse, and never shuts altogether */
            float m = 0.62f - 0.38f * icos(p), v;
            l0 += (g - l0) * 0.004f;
            v = (isin(Q.it[0]) + (0.60f + 0.40f * m) * isin(Q.it[1]) + 0.34f * m * m * isin(Q.it[2])) * m * l0;
            Q.it[0] += i0;
            Q.it[1] += i1;
            Q.it[2] += i2;
            p += dp;
            near_l[i] += v * h.l;
            near_r[i] += v * h.r;
        }
        Q.lowa = l0;
    } else
        Q.lowa = 0.0f;
    /* ---- one low note to an ear, a pulse apart */
    {
        float v = 0.052f * fm_minf(1.0f, E.age * 0.06f) * (0.75f + 0.25f * E.tide) * wet_was * dry_was;
        uint32_t a = (uint32_t)(s->root * 3.0f * turn), b = a + E.beat_inc;
        for (i = 0; i < N; i++) {
            near_l[i] += v * isin(Q.low[0]);
            near_r[i] += v * isin(Q.low[1]);
            Q.low[0] += a;
            Q.low[1] += b;
        }
    }
    /* ---- water */
    Q.bub_t -= dt;
    if (Q.bub_t <= 0.0f) {
        if (!Q.bubs) {
            Q.bubs = 2u + die(3);
            Q.bub_side = span(-0.8f, 0.8f);
        }
        for (i = 0; i < FBUB; i++)
            if (Q.bub[i].a < 1e-5f) {
                fbub_t *b = &Q.bub[i];
                float hz = span(190.0f, 420.0f);             /* (a bubble rings at three over its radius. Big ones, that stay where they are: they were small, climbed as they went, and came 28 a minute: "krell type noises", the owner) */
                b->ph = 0u;
                b->inc = hz * TURN;
                b->a = span(0.004f, 0.009f) * faded(7u, 1.0f);
                b->d = fm_expf(-1.0f / (span(0.018f, 0.045f) * SN_SR));
                b->l = 0.5f - 0.4f * Q.bub_side;
                b->r = 0.5f + 0.4f * Q.bub_side;
                b->wait = 0;
                break;
            }
        Q.bubs--;
        Q.bub_t = Q.bubs ? span(0.16f, 0.55f) : span(38.0f, 95.0f);
    }
    for (n = 0; n < FBUB; n++) {
        fbub_t *b = &Q.bub[n];
        if (b->a < 1e-5f) {
            b->a = 0.0f;
            continue;
        }
        for (i = 0; i < N; i++) {
            float v, w = (float)b->wait * (1.0f / 160.0f);
            b->wait += b->wait < 160;
            v = isin(b->ph) * b->a * w * w * 2.0f;
            b->ph += (uint32_t)b->inc;
            b->a *= b->d;
            send_l[i] += v * b->l * 1.6f;
            send_r[i] += v * b->r * 1.6f;
            near_l[i] += v * b->l * 0.5f;
            near_r[i] += v * b->r * 0.5f;
        }
    }
    x = 0.030f * (0.8f + 0.4f * wander(&Q.tide)) * faded(7u, 1.0f);
    cut = 0.035f;
    for (i = 0; i < N; i++) {
        Q.wash += ((2.0f * unit() - 1.0f) - Q.wash) * cut;
        Q.wash2 += ((2.0f * unit() - 1.0f) - Q.wash2) * cut;
        far_l[i] += Q.wash * x;
        far_r[i] += Q.wash2 * x;
    }
    for (i = 0; i < N; i++) {                                /* (as loud as the others, before the leveller: it is slow here, and would be a minute about it) */
        near_l[i] *= 0.78f;
        near_r[i] *= 0.78f;
        far_l[i] *= 0.78f;
        far_r[i] *= 0.78f;
        send_l[i] *= 0.78f;
        send_r[i] *= 0.78f;
    }
    E.sync += (0.30f + 0.5f * E.depth - E.sync) * (DT / 3.0f);
}
#undef Q
#endif
