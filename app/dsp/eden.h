/* SPDX-License-Identifier: MPL-2.0 */
/* EDEN (part of snail.c): an orchestra heard while coming round. Strings in sections, a choir, a horn, a harp, a few bells far
 * off, and angels who sing as they float past. It begins under: dull, humming, the pitch not quite steady; it surfaces, opens, is
 * bright and wide for a while, slips a little way back, and comes round again. Nothing is recorded and no tune is written: the
 * harmony finds its own way, each chord tuned pure on its own root, every part moving to the nearest note in its own time.
 * Made at 22 kHz, twice the drone's rate: bows and voices need the top. */
#define NPART 6u                         /* bass, cello, viola, two violins, one high */
#define NPLY 5u                          /* players to a part */
#define NSING 3u
#define NCHO 4u                          /* the choir's parts: the strings' upper four, sung */
#define NANG 3u
#define NVO 3u                           /* notes a part can have at once: one held, the ones before it still fading */
#define NHARP 14u
typedef struct {                         /* one note of one part: a few players, never quite together */
    uint32_t ph[NPLY];
    float det[NPLY], vib[NPLY], vr[NPLY], pan[NPLY], lg, to, wait, slow, env, amp, lp[4];
    int on;
} sect_t;
typedef struct {
    uint32_t ph[3], ring;
    float t, dt, from, lg, want, vib, bow, tone, amp, note, far, l, r;
    svf_t f[3];
    float d[32], sh;
    int on, third;
} angel_t;
typedef struct { uint32_t ph, inc, wait; float a, b, da, db, l, r, br; uint32_t mul; const float *w; } harp_t;
static struct {
    sect_t st[NPART][NVO], ch[NCHO][NVO], hn[NVO];
    uint32_t sn[NPART], cn[NCHO], hnn;
    float part[NPART];                   /* where each part is: log2 above the tonic's lowest */
    angel_t an[NANG];
    harp_t hp[NHARP];
    svf_t cf[2][3];
    float key, chord_t, wake, arc, horn_t, bell_t, run_t, run_gap, run_at, agap;
    uint32_t root, qual, chords, lift, run;
    int32_t run_k, run_d;
    walk_t vow, woo[3], sec[4];
    osc_t ped[2];
    float ped_lg, ped_on;
} D;
#ifdef SNAIL_TOOL
#define ALONE(i) sn_solo[i]              /* the desktop renderer: strings, horn, choir, harp and bells, angels, the low pair */
#else
#define ALONE(i) 1.0f
#endif
static float ed_l[N2], ed_r[N2], es_l[N2], es_r[N2], send_l[N], send_r[N];
static float saw[4][SN_TAB + 1u];                         /* a bow's wave, with 48, 24, 12 and 6 overtones */

/* chords: a root above the tonic, and what stands on it. No leading note insists, nothing has to be resolved */
static const struct { uint8_t root, n, tone[5]; } CHORD[9] = {
    {0, 5, {0, 7, 4, 14, 11}}, {5, 5, {0, 7, 4, 11, 14}}, {9, 5, {0, 7, 3, 10, 14}}, {2, 5, {0, 7, 3, 10, 5}}, {7, 5, {0, 7, 5, 2, 12}},
    {4, 4, {0, 7, 3, 10, 0}}, {10, 4, {0, 7, 4, 14, 0}}, {8, 5, {0, 7, 4, 11, 14}}, {2, 4, {0, 7, 4, 9, 0}},
};
static const uint8_t GO[9][9] = {                         /* how gladly each goes to each */
    {0, 9, 6, 3, 4, 5, 2, 3, 4}, {8, 0, 5, 3, 5, 3, 2, 1, 2}, {3, 9, 0, 4, 4, 2, 1, 1, 2}, {4, 4, 3, 0, 7, 2, 2, 0, 0}, {8, 5, 6, 1, 0, 2, 1, 1, 1},
    {2, 8, 6, 1, 1, 0, 0, 1, 1}, {6, 7, 2, 1, 2, 0, 0, 2, 0}, {6, 4, 0, 0, 2, 0, 7, 0, 0}, {7, 4, 3, 0, 5, 2, 0, 0, 0},
};
/* log2 of pure intervals */
static const float PURE[12] = {0.0f, 0.0931f, 0.169925f, 0.263034f, 0.321928f, 0.415037f, 0.491853f, 0.584963f, 0.678072f, 0.736966f, 0.847997f, 0.906891f};
static const float MIDDLE[NPART] = {0.9f, 1.75f, 2.4f, 2.95f, 3.4f, 3.95f};

static void clear(uint32_t *w, uint32_t n) { while (n--) *w++ = 0u; }
static void eden_tables(void)
{
    static const uint32_t TOP[4] = {48, 24, 12, 6};
    uint32_t t, i, h;
    float pk = 0.0f;
    for (t = 0; t < 4u; t++) {
        for (i = 0; i <= SN_TAB; i++) {
            float x = 0.0f;
            for (h = 1; h <= TOP[t]; h++) {
                float e = (float)h / (float)(TOP[t] + 1u);   /* (its last overtones let down gently) */
                x += sn_sin[(h * (i % SN_TAB) + h * h * 5u) % SN_TAB] / (float)h * (1.0f - e * e);
            }
            saw[t][i] = x;
            if (!t)
                pk += x * x;
        }
        if (!t)                                             /* (all four alike but for the top: changed over without a step) */
            pk = 0.70f / fm_sqrtf(pk * (2.0f / (float)SN_TAB));
        for (i = 0; i <= SN_TAB; i++)
            saw[t][i] *= pk;
    }
}
static const float *bow_wave(float hz) { return saw[hz < 190.0f ? 0 : hz < 380.0f ? 1 : hz < 760.0f ? 2 : 3]; }

static float tone_lg(uint32_t j)                          /* the chord's j-th note, above the tonic, inside or over the octave */
{
    uint32_t q = CHORD[D.qual].tone[j];
    return D.key + (float)CHORD[D.qual].root * (1.0f / 12.0f) + PURE[q % 12u] + (float)(q / 12u);
}
/* the chord's note nearest to somewhere */
static float near_tone(float lg, uint32_t from)
{
    float best = 9.0f, is = lg;
    uint32_t j;
    for (j = from; j < CHORD[D.qual].n; j++) {
        float t = tone_lg(j), d = lg - t;
        t += fm_floorf(d + 0.5f);
        if (fm_fabsf(t - lg) < best) {
            best = fm_fabsf(t - lg);
            is = t;
        }
    }
    return is;
}
static void sect_new(sect_t *v, uint32_t n, float lg, float wait, float pan, float wide)
{
    uint32_t i;
    v->on = 1;
    v->lg = v->to = lg;
    v->wait = wait;
    v->slow = v->env = v->amp = 0.0f;
    v->lp[0] = v->lp[1] = v->lp[2] = v->lp[3] = 0.0f;
    for (i = 0; i < n; i++) {
        float p = n > 1u ? (float)i / (float)(n - 1u) * 2.0f - 1.0f : 0.0f;
        v->ph[i] = rnd();
        v->det[i] = (2.0f * unit() - 1.0f) * 0.0048f;      /* six cents either way */
        v->vib[i] = unit();
        v->vr[i] = span(4.4f, 6.1f);
        v->pan[i] = fm_clampf(pan + wide * p + 0.1f * (unit() - 0.5f), -0.95f, 0.95f);
    }
}
/* a part takes its next note: a fresh one, begun as the last is let go; or if the last few all still sound, the bow stays on the
 * string and slides there */
static void next_note(sect_t *v, uint32_t *now, uint32_t n, float lg, float wait, float pan, float wide)
{
    uint32_t i, best = *now;
    float lo = 0.004f;
    if (v[*now].on == 1 && fm_fabsf(v[*now].to - lg) < 0.03f) {
        v[*now].to = lg;                                   /* the same note, a hair's breadth away: it leans over */
        return;
    }
    for (i = 0; i < NVO; i++)
        if (i != *now && (!v[i].on || v[i].env < lo)) {
            lo = v[i].on ? v[i].env : -1.0f;
            best = i;
        }
    if (best == *now && v[best].on) {
        v[best].to = lg;
        v[best].on = 1;
        return;
    }
    if (v[*now].on)
        v[*now].on = v[*now].wait > 0.0f && v[*now].env <= 0.0f ? 0 : 2;
    *now = best;
    sect_new(&v[best], n, lg, wait, pan, wide);
}
static void eden_chord(void)
{
    static const float SEAT[NPART] = {0.35f, 0.5f, 0.1f, -0.25f, -0.6f, -0.35f};
    uint32_t i, j, sum = 0, was = D.qual, pick;
    D.chords++;
    if (D.chords > D.lift && D.wake > 0.6f) {               /* the ground itself moves, by a third: the light changes */
        static const int8_t BY[4] = {4, 3, -4, -3};
        D.key += (float)BY[(rnd() >> 9) & 3u] * (1.0f / 12.0f);
        while (D.key > 0.42f) D.key -= 1.0f;
        while (D.key < -0.5f) D.key += 1.0f;
        D.lift = D.chords + 5u + (rnd() >> 8) % 5u;
        D.qual = 0;
    } else {
        for (i = 0; i < 9u; i++)
            sum += GO[was][i];
        pick = (rnd() >> 8) % sum;
        for (i = 0; pick >= GO[was][i]; i++)
            pick -= GO[was][i];
        D.qual = i;
    }
    for (i = 0; i < NPART; i++) {
        float best = 99.0f, is = MIDDLE[i], from = D.part[i];
        for (j = 0; j < CHORD[D.qual].n; j++) {
            float t = tone_lg(j), c, o;
            uint32_t k;
            if (i == 0u && j)
                break;                                     /* the bass stands on the root */
            if (i == 1u && j > 1u)
                break;                                     /* and the cellos keep it open: nothing thick down there */
            t += fm_floorf(MIDDLE[i] - t + 0.5f);
            for (o = -1.0f; o < 2.0f; o += 1.0f) {
                c = fm_fabsf(t + o - from) + 0.8f * fm_fabsf(t + o - MIDDLE[i]) + 0.12f * unit();
                for (k = 0; k < i; k++)
                    c += fm_fabsf(D.part[k] - t - o) < 0.12f ? 0.9f : t + o < D.part[k] ? 0.4f : 0.0f;
                if (c < best) {
                    best = c;
                    is = t + o;
                }
            }
        }
        if (fm_fabsf(D.part[i] - is) > 0.03f || D.chords < 2u) {
            if (D.chords > 1u)
                tell(0u, S()->root * fm_exp2f(D.part[i]), 0.0f, 0.0f);
            tell(0u, S()->root * fm_exp2f(is), 0.35f + 0.3f * D.wake, 120.0f);
        }
        D.part[i] = is;
        next_note(D.st[i], &D.sn[i], NPLY, is, i ? span(0.0f, 2.6f) : 0.0f, SEAT[i], 0.30f);
        if (i >= NPART - NCHO) {
            uint32_t c = i - (NPART - NCHO);
            next_note(D.ch[c], &D.cn[c], NSING, is, span(0.8f, 4.5f), (float)c * 0.4f - 0.6f, 0.45f);
        }
    }
}
static void eden_born(void)
{
    uint32_t i;
    clear((uint32_t *)(void *)&D, sizeof D / 4u);
    D.key = 0.0f;
    D.qual = (rnd() >> 9) & 1u;
    D.lift = 5u + (rnd() >> 8) % 4u;
    for (i = 0; i < NPART; i++)
        D.part[i] = MIDDLE[i];
    wander_init(&D.vow, 13.0f);
    for (i = 0; i < 3u; i++)
        wander_init(&D.woo[i], 5.0f + 2.0f * (float)i);
    for (i = 0; i < 4u; i++)
        wander_init(&D.sec[i], 29.0f);
    D.horn_t = span(26.0f, 40.0f);
    D.bell_t = 30.0f;
    D.run_gap = span(16.0f, 26.0f);
    D.agap = span(9.0f, 14.0f);
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
}
/* a note of a part: its players, a bow's (or a throat's) slow beginning, and through two gentle poles: dull when soft, open when not */
static void sect_run(sect_t *v, uint32_t n, float level, float open, float rise, float fall, float woo, float vdep, uint32_t send, float *L, float *R)
{
    static float a[N2], b[N2];
    float hz, amp0 = v->amp, d, c, l0 = v->lp[0], l1 = v->lp[1], r0 = v->lp[2], r1 = v->lp[3];
    const float *w;
    uint32_t i, p;
    if (!v->on)
        return;
    if (v->wait > 0.0f && v->on == 1) {
        v->wait -= DT * E.rate;
        return;
    }
    rise *= E.easy;
    fall *= E.easy;
    v->slow += ((v->on == 1 ? 1.0f : 0.0f) - v->slow) * fm_minf(DT * 2.0f / (v->on == 1 ? rise : fall), 0.2f);
    v->env += (v->slow - v->env) * fm_minf(DT * 2.0f / (v->on == 1 ? rise : fall), 0.2f);
    if (v->on == 2 && v->env < 0.0006f) {
        v->on = 0;
        return;
    }
    v->lg += (v->to - v->lg) * (DT / 1.2f);
    hz = S()->root * fm_exp2f(v->lg + woo);
    w = bow_wave(S()->root * fm_exp2f(v->to));
    v->amp = v->env * level * fm_minf(1.0f, 520.0f / hz + 0.25f);
    for (i = 0; i < N2; i++)
        a[i] = b[i] = 0.0f;
    for (p = 0; p < n; p++) {
        uint32_t ph = v->ph[p], inc;
        float gl = 0.5f - 0.42f * v->pan[p], gr = 0.5f + 0.42f * v->pan[p];
        v->vib[p] += v->vr[p] * DT;
        v->vib[p] -= fm_floorf(v->vib[p]);
        inc = (uint32_t)(hz * (1.0f + v->det[p] + vdep * v->env * isin((uint32_t)(v->vib[p] * 65536.0f) << 16)) * turn * 0.5f);
        for (i = 0; i < N2; i++) {
            float s = look(w, ph);
            ph += inc;
            a[i] += s * gl;
            b[i] += s * gr;
        }
        v->ph[p] = ph;
    }
    c = (hz * 1.6f + 260.0f + open * (0.35f + 0.65f * v->env) * 3600.0f) * (FM_TWO_PI / SR2);
    c = fm_clampf(c / (1.0f + c), 0.02f, 0.9f);
    d = (v->amp - amp0) * (1.0f / (float)N2);
    for (i = 0; i < N2; i++) {
        amp0 += d;
        l0 += (a[i] * amp0 - l0) * c;
        l1 += (l0 - l1) * c;
        r0 += (b[i] * amp0 - r0) * c;
        r1 += (r0 - r1) * c;
        L[i] += l1;
        R[i] += r1;
    }
    if (send)
        for (i = 0; i < N; i++) {
            send_l[i] += (L[2u * i] + L[2u * i + 1u]) * 0.5f;
            send_r[i] += (R[2u * i] + R[2u * i + 1u]) * 0.5f;
        }
    v->lp[0] = l0; v->lp[1] = l1; v->lp[2] = r0; v->lp[3] = r1;
}
/* a mouth: 0 closed, a hum; 0.5 oo; 1 ah */
static void mouth(float open, float size, svfc_t *c, float *g)
{
    static const float HZ[3][3] = {{260.0f, 340.0f, 780.0f}, {900.0f, 820.0f, 1220.0f}, {2300.0f, 2550.0f, 2850.0f}},
                       GAIN[3][3] = {{1.0f, 1.0f, 0.90f}, {0.05f, 0.32f, 0.85f}, {0.01f, 0.07f, 0.55f}};
    uint32_t i, k = open < 0.5f ? 0u : 1u;
    float t = fm_clampf(open * 2.0f - (float)k, 0.0f, 1.0f);
    for (i = 0; i < 3u; i++) {
        c[i] = svf_set(mix(HZ[i][k], HZ[i][k + 1u], t) * size, 3.6f + 2.4f * (float)i);
        g[i] = mix(GAIN[i][k], GAIN[i][k + 1u], t);
    }
}
static void harp(float lg, float amp, float secs, float bright, uint32_t mul, float side, uint32_t wait)
{
    harp_t *v = 0;
    float lo = 1e9f, hz = S()->root * fm_exp2f(lg), A = 0.0035f * SR2, B, t0;
    uint32_t i;
    for (i = 0; i < NHARP; i++) {
        float e = D.hp[i].b * (D.hp[i].l + D.hp[i].r) + (D.hp[i].a > 1e-5f ? 1.0f : 0.0f);
        if (e < lo) {
            lo = e;
            v = &D.hp[i];
        }
    }
    if (lo > 0.006f || !v)
        return;
    B = secs * SR2;
    t0 = A * B / (B - A) * fm_logf(B / A);
    v->a = (1.0f / A - 1.0f / B) / (fm_expf(-t0 / B) - fm_expf(-t0 / A));
    v->b = 0.0f;
    v->da = fm_expf(-1.0f / A);
    v->db = fm_expf(-1.0f / B);
    v->ph = 0;
    v->inc = (uint32_t)(hz * turn * 0.5f);
    v->wait = wait;
    v->br = bright;
    v->mul = mul;
    v->w = hz < 700.0f ? saw[2] : hz < 1500.0f ? saw[3] : sn_sin;
    tell(1u, hz, amp * 6.0f, secs * 0.8f);
    amp *= fm_minf(1.0f, 500.0f / hz + 0.2f) * ALONE(3);
    {
        ear_t e = head(hz, side);
        v->l = amp * e.l;
        v->r = amp * e.r;
    }
}
static void harps(void)
{
    uint32_t v, i;
    for (v = 0; v < NHARP; v++) {
        harp_t *p = &D.hp[v];
        const float *w = p->w;
        float a = p->a, b = p->b;
        uint32_t ph = p->ph;
        if (a < 1e-8f && b < 3e-5f) {
            p->a = p->b = 0.0f;
            continue;
        }
        i = p->wait;
        p->wait = 0;
        for (; i < N2; i++) {                              /* a string: bright only while it is loud. A bell: one partial more */
            float s, x;
            b = (b + a) * p->db;
            a *= p->da;
            s = isin(ph);
            x = p->mul ? isin(ph * p->mul) : look(w, ph) - s;
            s = b * (s + b * p->br * x);
            ph += p->inc;
            es_l[i] += s * p->l;
            es_r[i] += s * p->r;
        }
        p->a = a;
        p->b = b;
        p->ph = ph;
    }
}
/* An angel: it comes from one side, far off, sings three or four long notes on the way past, and is gone on the other */
static void angel(angel_t *p, uint32_t me, float woo)
{
    float env, side, dist, hz, amp0 = p->amp, d, g[3], lag, dl, l0 = p->l, r0 = p->r, dr, far0, vdep;
    svfc_t c[3];
    const float *w;
    uint32_t i, k, inc[3], n = p->third ? 3u : 2u;
    p->t += p->dt * E.rate;
    if (p->t >= 1.0f && amp0 < 1e-5f) {
        p->on = 0;
        return;
    }
    env = p->t < 1.0f ? 0.5f - 0.5f * fm_cosf(FM_TWO_PI * p->t) : 0.0f;
    side = p->from * fm_cosf(FM_PI * fm_minf(p->t, 1.0f)) * 0.97f;
    dist = 1.0f + 2.4f * side * side;
    p->note -= DT * E.rate;
    if (p->note <= 0.0f) {                                  /* the next note: near the last, in the chord as it now is */
        p->note = span(2.4f, 5.2f);
        p->want = near_tone(fm_clampf(p->want + span(-0.34f, 0.36f), 3.1f, 4.35f), 1u);
        p->bow = 0.35f;
        if (p->t < 0.85f)
            tell(2u, S()->root * fm_exp2f(p->want), 0.5f * env, p->note / E.rate * 0.9f);
    }
    p->bow += (1.0f - p->bow) * (DT / 0.9f);               /* each begins a little quieter, then opens; the vibrato comes last */
    p->lg += (p->want - p->lg) * (DT / 0.16f);
    p->vib += (4.9f + 0.4f * (float)me) * DT;
    p->vib -= fm_floorf(p->vib);
    vdep = 0.0085f * p->bow * p->bow;
    hz = S()->root * fm_exp2f(p->lg + woo) * (1.0f - 0.010f * fm_sinf(FM_PI * fm_minf(p->t, 1.0f)) * side * p->from * -1.0f)
         * (1.0f + vdep * isin((uint32_t)(p->vib * 65536.0f) << 16));
    p->amp = env * env * p->bow * (1.0f / dist) * 0.52f * ALONE(4);
    inc[0] = (uint32_t)(hz * turn * 0.5f);
    inc[1] = (uint32_t)(hz * 1.0021f * turn * 0.5f);
    inc[2] = (uint32_t)(hz * 1.4983f * turn * 0.5f);       /* some have another with them, a fifth over */
    w = bow_wave(S()->root * fm_exp2f(p->want));
    mouth(0.42f + 0.5f * p->bow * D.wake, 1.12f, c, g);
    d = (p->amp - amp0) * (1.0f / (float)N2);
    {
        float s = fm_fabsf(side), shade = 1.0f - 0.62f * s;
        dl = ((side > 0.0f ? shade : 1.0f + 0.15f * s) - l0) * (1.0f / (float)N2);
        dr = ((side > 0.0f ? 1.0f + 0.15f * s : shade) - r0) * (1.0f / (float)N2);
        lag = 1.0f + 14.0f * s;
    }
    far0 = p->far;
    p->far = lag;
    for (i = 0; i < N2; i++) {
        float x = 0.0f, y, q, u, v, f;
        uint32_t m;
        for (k = 0; k < n; k++) {
            x += look(w, p->ph[k]) * (k == 2u ? 0.35f : 0.6f);
            p->ph[k] += inc[k];
        }
        amp0 += d;
        x *= amp0;
        y = svf_bp(&p->f[0], &c[0], x) * g[0] + svf_bp(&p->f[1], &c[1], x) * g[1] + svf_bp(&p->f[2], &c[2], x) * g[2];
        p->ring = (p->ring + 1u) & 31u;
        p->d[p->ring] = y;
        q = far0 + (lag - far0) * ((float)i * (1.0f / (float)N2));    /* the far ear hears it later, and duller */
        m = (uint32_t)(int32_t)q;
        f = q - (float)(int32_t)m;
        u = p->d[(p->ring - m) & 31u];
        u += (p->d[(p->ring - m - 1u) & 31u] - u) * f;
        p->sh += (u - p->sh) * 0.5f;
        l0 += dl;
        r0 += dr;
        v = side > 0.0f ? p->sh : y;
        u = side > 0.0f ? y : p->sh;
        /* (straight ahead the two are one: crossed over there without a step) */
        q = fm_minf(1.0f, fm_fabsf(side) * 6.0f);
        f = (y + p->sh) * 0.5f;
        es_l[i] += (f + (v - f) * q) * l0;
        es_r[i] += (f + (u - f) * q) * r0;
    }
    p->l = l0;
    p->r = r0;
}
static void eden(void)
{
    static float cl[N2], cr[N2];
    const shell_t *s = S();
    uint32_t i, j, k;
    float first, woo, open, swell = 0.62f + 0.38f * E.tide, sec[4], full;
    /* coming round: up through the first fifty seconds, then long tides of it, never quite under again */
    first = smooth(fm_minf(1.0f, E.age * (1.0f / 52.0f)));
    D.arc += DT * E.rate * (1.0f / 190.0f);
    D.arc -= fm_floorf(D.arc);
    D.wake = first * (0.62f + 0.38f * fm_cosf(FM_TWO_PI * (D.arc - 0.30f)));
    woo = ((1.0f - D.wake) * 0.020f + 0.0012f) * wander(&D.woo[0]);         /* a quarter of a semitone under; almost none on top */
    for (i = 0; i < 4u; i++)
        sec[i] = faded(4u + i, 0.80f + 0.32f * wander(&D.sec[i]));
    full = fm_minf(1.0f, E.age * 0.2f);
    D.chord_t -= DT * E.rate;
    if (D.chord_t <= 0.0f && (!D.chords || (tick && !(E.beats & 3u)))) {     /* (on the beat, so that a clock can lead it) */
        eden_chord();
        D.chord_t = span(8.5f, 14.0f) * (1.0f + 0.35f * E.depth) * (D.chords < 2u ? 1.4f : 1.0f);
        if (D.wake > 0.5f && !D.run && D.run_gap <= 0.0f && unit() < 0.75f) {     /* a chord opens, and the harp runs up into it */
            D.run = 9u + (rnd() >> 8) % 12u;
            D.run_d = unit() < 0.72f ? 1 : -1;
            D.run_k = D.run_d > 0 ? 0 : (int32_t)D.run - 1;
            D.run_at = 6.0f;
            D.run_gap = span(17.0f, 38.0f);
        }
    }
    for (i = 0; i < N2; i++)
        ed_l[i] = ed_r[i] = es_l[i] = es_r[i] = cl[i] = cr[i] = 0.0f;
    /* the strings */
    open = (0.05f + 0.80f * D.wake * D.wake) * (0.55f + 0.45f * E.tide) * (0.75f + 0.5f * s->bright);
    for (i = 0; i < NPART; i++) {
        static const float LEVEL[NPART] = {0.46f, 0.36f, 0.27f, 0.23f, 0.20f, 0.12f};
        float lv = LEVEL[i] * full * swell * sec[i < 2u ? 0 : 1] * 0.30f * (i == 5u ? D.wake : 1.0f) * ALONE(0);
        for (j = 0; j < NVO; j++)
            sect_run(&D.st[i][j], NPLY, lv, open, i ? 3.4f : 2.4f, 4.6f, woo + 0.0025f * drift * wander(&D.woo[1 + (i & 1u)]), 0.0032f, 0, ed_l, ed_r);
    }
    /* the horn: one long note now and then, from the middle of the chord, opening as it swells */
    D.horn_t -= DT * E.rate;
    if (D.horn_t <= 0.0f) {
        sect_t *h = &D.hn[D.hnn];
        if (h->on == 1) {
            h->on = 2;
            D.horn_t = unit() < 0.6f ? 0.3f : span(9.0f, 26.0f);
        } else {
            float at = near_tone(2.35f + 0.8f * unit(), 1u);
            next_note(D.hn, &D.hnn, 2u, at, 0.0f, 0.45f, 0.1f);
            D.horn_t = span(4.5f, 8.0f);
        }
    }
    for (j = 0; j < NVO; j++)
        sect_run(&D.hn[j], 2u, 0.21f * ALONE(1) * full * sec[2] * (0.35f + 0.65f * D.wake), 0.24f * D.wake, 2.0f, 2.6f, woo, 0.0012f, 0, es_l, es_r);
    /* the choir, all through one pair of mouths: humming while you are under, open when you are up */
    for (i = 0; i < NCHO; i++)
        for (j = 0; j < NVO; j++)
            sect_run(&D.ch[i][j], NSING, 0.42f * ALONE(2) * full * sec[3] * (0.45f + 0.55f * E.tide) * (0.45f + 0.55f * D.wake), 0.9f, 3.8f, 4.8f, woo * 1.3f, 0.0052f, 0, cl, cr);
    {
        svfc_t c[3];
        float g[3], v = fm_clampf(0.10f + 0.72f * D.wake + 0.22f * wander(&D.vow), 0.0f, 0.95f);
        for (k = 0; k < 2u; k++) {
            float *x = k ? cr : cl, *o = k ? es_r : es_l;
            svf_t f0 = D.cf[k][0], f1 = D.cf[k][1], f2 = D.cf[k][2];
            mouth(v, k ? 1.03f : 0.97f, c, g);
            for (i = 0; i < N2; i++)
                o[i] += svf_bp(&f0, &c[0], x[i]) * g[0] + svf_bp(&f1, &c[1], x[i]) * g[1] + svf_bp(&f2, &c[2], x[i]) * g[2];
            D.cf[k][0] = f0; D.cf[k][1] = f1; D.cf[k][2] = f2;
        }
    }
    /* the harp's run: slowing as it arrives, from one side to the other */
    D.run_gap -= DT * E.rate;
    if (D.run && half) {
        D.run_at -= 1.0f;
        if (D.run_at <= 0.0f) {
            uint32_t n = CHORD[D.qual].n, o = (uint32_t)D.run_k / (n - 1u), t = (uint32_t)D.run_k % (n - 1u);
            float q[4], x;
            for (i = 0; i < n - 1u; i++) {                  /* its notes, sorted into one octave */
                q[i] = tone_lg(i);
                q[i] -= fm_floorf(q[i] - D.key);
            }
            for (i = 1; i < n - 1u; i++)
                for (j = i; j && q[j] < q[j - 1u]; j--) {
                    x = q[j]; q[j] = q[j - 1u]; q[j - 1u] = x;
                }
            harp(1.0f + q[t] + (float)o + (D.key < 0.0f ? 1.0f : 0.0f), 0.17f * span(0.7f, 1.0f) * D.wake, 0.9f - 0.10f * fm_minf((float)o, 5.0f), 0.42f, 0u,
                 fm_clampf(((float)D.run_k * 0.11f - 0.75f) * (E.beats & 64u ? 1.0f : -1.0f), -0.9f, 0.9f), rnd() >> 8 & (N2 - 1u));
            D.run_k += D.run_d;
            D.run--;
            D.run_at = D.run < 3u ? 2.0f : 1.0f;
        }
    }
    /* bells, a long way off, in ones and twos */
    D.bell_t -= DT * E.rate * (0.3f + D.wake) * crowd();
    if (D.bell_t <= 0.0f && half) {
        float at = near_tone(4.0f + 1.2f * unit(), 1u);
        harp(at, 0.055f * span(0.5f, 1.0f) * (0.2f + 0.8f * D.wake), span(0.7f, 1.4f), 0.28f, unit() < 0.5f ? 3u : 4u, 0.95f * (2.0f * unit() - 1.0f), 0u);
        D.bell_t = unit() < 0.45f ? span(0.25f, 0.9f) : span(3.0f, 11.0f);
    }
    harps();
    /* the angels */
    D.agap -= DT * E.rate * crowd();
    for (i = 0; i < NANG; i++) {
        angel_t *p = &D.an[i];
        if (!p->on) {
            if (D.agap > 0.0f)
                continue;
            clear((uint32_t *)(void *)p, sizeof *p / 4u);
            p->on = 1;
            p->dt = DT / span(13.0f, 23.0f);
            p->from = unit() < 0.5f ? -1.0f : 1.0f;
            p->lg = p->want = near_tone(span(3.2f, 4.1f), 1u);
            p->note = span(3.0f, 5.0f);
            p->third = unit() < 0.4f;
            p->far = 1.0f;
            for (k = 0; k < 3u; k++)
                p->ph[k] = rnd();
            D.agap = span(5.0f, 17.0f);
        }
        angel(p, i, woo * 0.7f);
    }
    /* and the lowest root, in each ear by itself, a beat apart: the drone's own trick, very quiet */
    if (fm_fabsf(D.part[0] - D.ped_lg) > 1e-4f) {
        D.ped_on -= DT / 2.0f;
        if (D.ped_on <= 0.0f) {
            D.ped_on = 0.0f;
            D.ped_lg = D.part[0];
        }
    } else
        D.ped_on = fm_minf(1.0f, D.ped_on + DT / 4.0f);
    /* out: the players on the stage go dry and into the hall; the voices, further off, mostly into the hall */
    for (i = 0; i < N; i++) {
        float a = ed_l[2u * i] + ed_l[2u * i + 1u], b = ed_r[2u * i] + ed_r[2u * i + 1u], c = es_l[2u * i] + es_l[2u * i + 1u], d = es_r[2u * i] + es_r[2u * i + 1u];
        send_l[i] = a * 0.24f + c * 0.52f;
        send_r[i] = b * 0.24f + d * 0.52f;
    }
    for (i = 0; i < N2; i++) {
        air_l[i] = ed_l[i] * 1.75f + es_l[i] * 1.35f;
        air_r[i] = ed_r[i] * 1.75f + es_r[i] * 1.35f;
    }
    E.sync += (0.25f + 0.65f * D.wake - E.sync) * (DT / 3.0f);
}
static void eden_twin(float *L, float *R)
{
    float hz = S()->root * fm_exp2f(D.ped_lg + 1.0f), v = 0.045f * ALONE(5) * smooth(D.ped_on) * fm_minf(1.0f, E.age * 0.05f) * (0.7f + 0.3f * E.tide);
    D.ped[0].inc = (uint32_t)(hz * turn);
    D.ped[1].inc = D.ped[0].inc + E.beat_inc;
    osc_to(&D.ped[0], v, 0.0f);
    osc_to(&D.ped[1], 0.0f, v);
    osc_run(&D.ped[0], sn_sin, L, R);
    osc_run(&D.ped[1], sn_sin, L, R);
}
