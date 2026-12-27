/* SPDX-License-Identifier: MPL-2.0 */
/* A word that goes round, for BABEL and RUNES (part of snail.c): turned, each side half a turn behind; melted, its turn shrunk until
 * it is a note; and the crowd's echoes of all that went before. Included twice: what it keeps (TYPES), then what it does */
#ifdef TYPES
#define WBUF 8192u                       /* the word: up to 0.74 s */
#define NMELT 4u
#define NMURM 7u
enum { LOOP = 2, MELT, CROWD, NACT };
typedef struct { uint32_t ring; float d[32], far, sh, l, r; } spot_t;
typedef struct { float hop, to, from, p, lv, at, want; uint32_t a, b; } melt_t;
typedef struct {
    spot_t sp[2 + NMELT];
    melt_t m[NMELT];
    struct { float pos, rate, w, dw, l, r; } mu[NMURM];
    uint32_t wlen, wrote, wait_word, tuned;
    float thick[33];                     /* how loud the word is along its length, 1 at its loudest */
    float from, till, way;               /* the part of it worth stopping in, and which way the slow reading of it goes */
    float scan, lpos, lastlp, murm, loop_, melt, v_loop, v_melt, v_crowd;
} turning_t;
#else
static SN_POOL int16_t word_buf[WBUF];
static turning_t T;
static uint32_t die(uint32_t n) { return (rnd() >> 8) % n; }
static void turning_born(uint32_t tuned)
{
    uint32_t i;
    clear(&T, sizeof T);
    T.tuned = tuned;
    for (i = 0; i < 2u + NMELT; i++)
        T.sp[i].far = 1.0f;
    for (i = 0; i < NMURM; i++) {
        T.mu[i].w = unit();
        T.mu[i].dw = 1.0f / (0.5f * SN_SR);
        T.mu[i].rate = 1.0f;
    }
    T.wlen = WBUF / 2u;
}
static void weigh(void)                                       /* the word taken down: how thick it is, along its length */
{
    float top = 1.0f;
    uint32_t i, k;
    for (k = 0; k < 32u; k++) {
        uint32_t from = k * T.wlen / 32u;
        float e = 1.0f;
        for (i = 0; i < T.wlen / 32u; i++)
            e += (float)word_buf[from + i] * (float)word_buf[from + i];
        T.thick[k] = fm_sqrtf(e);
        top = fm_maxf(top, T.thick[k]);
    }
    for (k = 0; k < 32u; k++)
        T.thick[k] /= top;
    T.thick[32] = T.thick[31];
}
static void place(spot_t *p, const float *y, float side, float *L, float *R)       /* somewhere round the head */
{
    float s = fm_fabsf(side), shade = 1.0f - 0.62f * s, lag = 1.0f + 14.0f * s, l0 = p->l, r0 = p->r, far0 = p->far, off = fm_minf(1.0f, s * 6.0f);
    float dl = ((side > 0.0f ? shade : 1.0f + 0.15f * s) - l0) * (1.0f / (float)N2), dr = ((side > 0.0f ? 1.0f + 0.15f * s : shade) - r0) * (1.0f / (float)N2);
    uint32_t i;
    for (i = 0; i < N2; i++) {
        float q = far0 + (lag - far0) * ((float)i * (1.0f / (float)N2)), f, u, v, mid;
        uint32_t m = (uint32_t)(int32_t)q;
        f = q - (float)(int32_t)m;
        p->ring = (p->ring + 1u) & 31u;
        p->d[p->ring] = y[i];
        u = p->d[(p->ring - m) & 31u];
        u += (p->d[(p->ring - m - 1u) & 31u] - u) * f;
        p->sh += (u - p->sh) * 0.5f;
        l0 += dl;
        r0 += dr;
        mid = (y[i] + p->sh) * 0.5f;
        v = side > 0.0f ? p->sh : y[i];
        u = side > 0.0f ? y[i] : p->sh;
        L[i] += (mid + (v - mid) * off) * l0;
        R[i] += (mid + (u - mid) * off) * r0;
    }
    p->far = lag;
    p->l = l0;
    p->r = r0;
}
static float round_word(float pos)                            /* the word, going round for ever */
{
    uint32_t i, j;
    float f;
    while (pos >= (float)T.wlen)
        pos -= (float)T.wlen;
    i = (uint32_t)(int32_t)pos;
    f = pos - (float)(int32_t)i;
    j = i + 1u >= T.wlen ? 0u : i + 1u;
    return ((float)word_buf[i] + ((float)word_buf[j] - (float)word_buf[i]) * f) * (1.0f / 14000.0f);
}
/* A loop whose length is a rhythm becomes, when it is short enough, a loop whose length is a pitch. In between there is no
 * place where the one stops and the other starts. Two overlapping windows, begun every hop */
static void melting(void)
{
    static float y[N2];
    uint32_t k, i;
    for (k = 0; k < NMELT; k++) {
        melt_t *m = &T.m[k];
        float lv0 = m->lv, d, dp;
        {   /* (as loud through the word's quiet places, once it is a note) */
            float note = fm_clampf(2.0f - m->hop * (1.0f / 500.0f), 0.0f, 1.0f), e = T.thick[(uint32_t)(int32_t)(fm_clampf(T.scan, 0.0f, 0.99f) * 32.0f)];
            m->lv += (m->want * (1.0f + note * (0.72f / fm_maxf(e, 0.42f) - 1.0f)) - m->lv) * (DT / 0.7f);
        }
        if (m->lv < 1e-4f && m->want <= 0.0f)
            continue;
        m->hop = fm_expf(fm_logf(m->from) + (fm_logf(m->to) - fm_logf(m->from)) * smooth(fm_clampf(m->at, 0.0f, 1.0f)));
        d = (m->lv - lv0) * (1.0f / FN);
        dp = 1.0f / m->hop;
        for (i = 0; i < N; i++) {
            float x, u;
            m->p += dp;
            if (m->p >= 1.0f) {
                float start = T.scan * (float)T.wlen;
                m->p -= 1.0f;
                m->b = m->a;
                m->a = (uint32_t)(int32_t)start;
            } else {
                m->a++;
                m->b++;
            }
            if (m->a >= T.wlen) m->a -= T.wlen;
            if (m->b >= T.wlen) m->b -= T.wlen;
            u = 0.5f - 0.5f * icos((uint32_t)(int32_t)(m->p * 1073741824.0f) * 2u);
            lv0 += d;
            x = ((float)word_buf[m->a] * u + (float)word_buf[m->b] * (1.0f - u)) * (lv0 * (1.0f / 14000.0f));
            y[2u * i] = 0.5f * (x + T.sp[2u + k].d[0]);               /* (up to the mouths' rate; its last sample kept in a corner) */
            y[2u * i + 1u] = x;
            T.sp[2u + k].d[0] = x;
        }
        for (i = 0; i < N2; i++) {
            static const float SEAT[NMELT] = {0.05f, 0.62f, -0.62f, -0.10f};
            float p = SEAT[k];
            es_l[i] += y[i] * (0.62f - 0.40f * p);
            es_r[i] += y[i] * (0.62f + 0.40f * p);
        }
    }
}
static void looping(void)                                     /* each side half a turn behind the other, and a little of each at the other: as from two loudspeakers */
{
    static float a[N2], b[N2];
    float dv = (T.v_loop - T.loop_) * (1.0f / (float)N2), len = (float)T.wlen;
    uint32_t i;
    if (T.v_loop < 1e-4f && T.loop_ < 1e-4f)
        return;
    for (i = 0; i < N2; i++) {
        T.loop_ += dv;
        a[i] = round_word(T.lpos) * T.loop_;
        b[i] = round_word(T.lpos + len * 0.5f) * T.loop_;
        T.lpos += 0.5f;
        if (T.lpos >= len)
            T.lpos -= len;
    }
    place(&T.sp[0], a, -0.62f, es_l, es_r);
    place(&T.sp[1], b, 0.62f, es_l, es_r);
}
static const float APART[7] = {0.5f, 1.0f, 0.75f, 1.5f, 1.0f, 0.6666667f, 1.3333333f};
static void murmur(void)                                      /* the crowd: what has been played, still being played, further off, (RUNES') at speeds that stay in tune with it */
{
    uint32_t k, i;
    if (T.murm < 0.002f)
        return;
    for (k = 0; k < NMURM; k++) {
        float pos = T.mu[k].pos;
        for (i = 0; i < N; i++) {
            uint32_t j;
            float x, e;
            if (T.mu[k].w >= 1.0f) {
                float len = span(0.35f, 0.8f) * SN_SR, p = span(-0.95f, 0.95f);
                T.mu[k].rate = T.tuned ? APART[die(7)] : fm_exp2f(span(-0.42f, 0.40f));
                pos = (float)(int32_t)((E.tr_w + i) & (TRAIL_N - 1u)) - span(len * 1.5f + 400.0f, (float)TRAIL_N - 600.0f);
                if (pos < 0.0f)
                    pos += (float)TRAIL_N;
                T.mu[k].w = 0.0f;
                T.mu[k].dw = 1.0f / len;
                T.mu[k].l = 0.7f - 0.45f * p;
                T.mu[k].r = 0.7f + 0.45f * p;
            }
            j = (uint32_t)(int32_t)pos;
            x = (float)trail[j & (TRAIL_N - 1u)];
            x += ((float)trail[(j + 1u) & (TRAIL_N - 1u)] - x) * (pos - (float)(int32_t)j);
            e = 4.0f * T.mu[k].w * (1.0f - T.mu[k].w);
            x *= e * e * T.murm * (1.0f / 14000.0f);
            far_l[i] += x * T.mu[k].l;
            far_r[i] += x * T.mu[k].r;
            T.mu[k].w += T.mu[k].dw;
            pos += T.mu[k].rate;
            if (pos >= (float)TRAIL_N)
                pos -= (float)TRAIL_N;
        }
        T.mu[k].pos = pos;
    }
}

#endif
