/* SPDX-License-Identifier: MPL-2.0 */
/* BABEL (part of snail.c): every shell grows a language nobody has ever spoken: which sounds it has, how they may stand together,
 * two dozen words, a few of them said all the time, and beings who speak it, from a giant to something the size of a
 * fly. Nothing is recorded: each being is a throat and a mouth of its own size, moving from sound to sound.
 *
 * It goes round slowly, and the same few words go through all of it:
 *   TALK   two beings, one each side of you; under them the giant says the same thing, six times slower, and the fly, four times faster
 *   SONG   one phrase said again, and again, exactly: said often enough a phrase turns to song by itself; here the mouths go with it
 *   LOOP   two syllables, round and round, each side half a turn behind the other: the brain begins to hear words that aren't there
 *   MELT   the loop goes round faster until its turning is a note; four of them, a chord, that is still that word, said very slowly
 *   CROWD  everyone at once, murmuring; bit by bit in step; one word, all together. Then nothing, for a breath or two */
enum { TALK, SONG, LOOP, MELT, CROWD, NACT };
#define NBEING 6u
#define NWORD 24u
#define NSAY 14u                         /* syllables in a phrase */
#define WBUF 9216u                       /* the word that goes round: 0.84 s */
#define NMELT 4u
#define NMURM 7u
/* the sounds: vowels, then consonants, none of them a hiss. Three resonances, how strong each, how loud, how long (ms) */
#define NVOW 8u
#define NCON 12u
static const struct { uint16_t f[3]; uint8_t g[4], amp, ms; } PHONE[NVOW + NCON] = {
    {{780, 1180, 2600}, {100, 72, 26, 10}, 100, 150}, {{520, 1780, 2520}, {100, 42, 30, 12}, 96, 140}, {{300, 2220, 2960}, {100, 26, 28, 14}, 88, 130},
    {{480, 860, 2480}, {100, 52, 10, 5}, 98, 150}, {{330, 740, 2320}, {100, 28, 5, 3}, 90, 140}, {{520, 1420, 2460}, {100, 48, 24, 9}, 90, 110},
    {{310, 1690, 2180}, {100, 34, 26, 9}, 88, 140}, {{640, 1640, 2420}, {100, 55, 30, 12}, 98, 150},
    {{250, 1060, 2160}, {90, 12, 5, 2}, 46, 78}, {{260, 1520, 2520}, {90, 10, 7, 2}, 44, 70}, {{270, 2060, 2700}, {90, 9, 5, 2}, 42, 80},      /* m n ng */
    {{360, 1160, 2700}, {100, 26, 18, 6}, 58, 66}, {{400, 1240, 1600}, {100, 34, 30, 4}, 58, 66}, {{300, 640, 2250}, {100, 22, 4, 2}, 54, 72},   /* l r w */
    {{280, 2220, 3000}, {100, 20, 18, 8}, 54, 66}, {{240, 820, 2250}, {60, 6, 2, 1}, 9, 62}, {{250, 1740, 2640}, {60, 7, 4, 2}, 9, 56},           /* y b d */
    {{250, 2000, 2350}, {60, 8, 4, 2}, 9, 64}, {{560, 1500, 2500}, {40, 34, 24, 10}, 24, 70}, {{330, 1320, 2380}, {80, 16, 12, 6}, 34, 72},       /* g h v */
};
typedef struct { uint8_t c, v, k; } syl_t;                    /* onset, vowel, coda: PHONE's; 255 none */
typedef struct { uint8_t n, end[NSAY], beats[NSAY]; int8_t up[NSAY]; syl_t s[NSAY]; } say_t;     /* end: a word ends here; up: its pitch, 1/24 octaves */
typedef struct { uint32_t ring; float d[32], far, sh, l, r; } spot_t;
typedef struct {
    say_t say;
    spot_t at;
    svf_t f[4];
    float F[4], G[4], amp, lg, base, size, pace, side, near_, level, t, len, wait, sing, vib, tune, loud;
    uint32_t ph, pos, on, deg, told, ch;
} being_t;
typedef struct { float hop, to, from, p, lv, at, want; uint32_t a, b; } melt_t;
static SN_POOL int16_t word_buf[WBUF];
static struct {
    uint8_t vow[5], con[9], nv, nc, coda;
    struct { uint8_t n; syl_t s[3]; } word[NWORD];
    being_t b[NBEING], scribe;
    spot_t sp[2 + NMELT];
    melt_t m[NMELT];
    struct { float pos, rate, w, dw, l, r; } mu[NMURM];
    say_t phrase, last, two;
    uint32_t act, turn_, reps, bar, count, wlen, wrote, wait_word;
    float thick[33];                     /* how loud the word is along its length, 1 at its loudest */
    float from, till, way;               /* the part of it worth stopping in, and which way the slow saying of it goes */
    float at, gap, murm, loop_, lpos, sync, melt, hush_, scan, lastlp;
    float v_loop, v_melt, v_crowd;
} B;
/* ---- the language ---- */
static uint32_t die(uint32_t n) { return (rnd() >> 8) % n; }
static syl_t syllable(int first)
{
    syl_t s;
    s.c = first && unit() < 0.18f ? 255u : (uint8_t)(NVOW + B.con[(uint32_t)(int32_t)(unit() * unit() * (float)B.nc)]);
    s.v = B.vow[(uint32_t)(int32_t)(unit() * (0.4f + 0.6f * unit()) * (float)B.nv)];
    s.k = unit() * 100.0f < (float)B.coda ? (uint8_t)(NVOW + (die(3) == 0u ? 3u : die(3))) : 255u;       /* it ends on m n ng, or l */
    if (s.k == s.c)
        s.k = 255u;
    return s;
}
static void language(void)
{
    uint32_t i, j, k;
    B.nv = (uint8_t)(3u + die(3));
    B.nc = (uint8_t)(6u + die(4));
    B.coda = (uint8_t)(8u + die(45));
    for (i = 0; i < B.nv; i++)
        do {
            B.vow[i] = (uint8_t)(i ? die(NVOW) : die(2) * 7u);         /* always an open one */
            for (k = 0, j = 0; j < i; j++)
                k |= B.vow[j] == B.vow[i];
        } while (k);
    for (i = 0; i < B.nc; i++)
        do {
            B.con[i] = (uint8_t)die(NCON);
            for (k = 0, j = 0; j < i; j++)
                k |= B.con[j] == B.con[i];
        } while (k);
    for (i = 0; i < NWORD; i++) {
        B.word[i].n = (uint8_t)(i < 5u ? 1u + (die(4) == 0u) : 2u + (die(5) < 2u));      /* the commonest are the shortest, as everywhere */
        for (j = 0; j < B.word[i].n; j++)
            B.word[i].s[j] = syllable(j == 0u);
    }
}
static void add_word_to(say_t *p, uint32_t w)
{
    uint32_t j, stress = B.word[w].n > 1u ? B.word[w].n - 2u : 0u;
    if (p->n + B.word[w].n > NSAY)
        return;
    for (j = 0; j < B.word[w].n; j++) {
        uint32_t i = p->n++;
        p->s[i] = B.word[w].s[j];
        p->end[i] = j + 1u == B.word[w].n;
        p->beats[i] = (uint8_t)(j == stress && w > 4u && die(3) ? 2u : 1u);
        p->up[i] = (int8_t)((j == stress && w > 4u ? 4 + (int32_t)die(5) : (int32_t)die(4) - 2) - (int32_t)i);     /* a voice sinks as it goes on */
    }
}
static void phrase(say_t *p, uint32_t words)
{
    uint32_t i;
    p->n = 0;
    for (i = 0; i < words; i++)
        add_word_to(p, (i & 1u) && unit() < 0.7f ? die(5) : 5u + (uint32_t)(int32_t)(unit() * unit() * (float)(NWORD - 5u)));
    if (die(3) == 0u && p->n)                                 /* a question, perhaps */
        p->up[p->n - 1u] = (int8_t)(p->up[p->n - 1u] + 9);
}

/* ---- a being ---- */
static void place(spot_t *p, const float *y, float side, float *L, float *R)       /* somewhere round the head */
{
    float s = fm_fabsf(side), shade = 1.0f - 0.62f * s, lag = 1.0f + 14.0f * s, l0 = p->l, r0 = p->r, far0 = p->far, one = fm_minf(1.0f, s * 6.0f);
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
        L[i] += (mid + (v - mid) * one) * l0;
        R[i] += (mid + (u - mid) * one) * r0;
    }
    p->far = lag;
    p->l = l0;
    p->r = r0;
}
static void speak(being_t *b, const say_t *p, float wait, float sing, uint32_t deg)
{
    b->say = *p;
    b->pos = 0;
    b->t = 0.0f;
    b->on = p->n ? 1u : 0u;
    b->wait = wait;
    b->sing = sing;
    b->deg = deg;
    b->told = 0;
}
/* one block of one being, into y. 1: it is speaking */
static int voice(being_t *b, float *y, float woo)
{
    const shell_t *s = S();
    svfc_t c[4];
    const float *w;
    float amp0 = b->amp, want = 0.0f, d, hz, to, k, g[4], pace = b->pace * E.tempo, kF, kA, noise = 0.0f;
    uint32_t i, ph = b->ph, inc, r = E.rng2;
    const syl_t *z = &b->say.s[b->pos];
    uint32_t phone = 255u;
    if (b->on && b->wait > 0.0f)
        b->wait -= DT;
    else if (b->on) {
        float tc = z->c < 255u ? (float)PHONE[z->c].ms * 0.001f : 0.0f, tk = z->k < 255u ? 0.085f : 0.0f, v = (float)PHONE[z->v].ms * 0.001f;
        float spoken = tc + tk + v * (b->say.beats[b->pos] > 1u ? 1.35f : 0.85f) + (b->pos + 1u == b->say.n ? 0.12f : 0.0f), beats = (float)b->say.beats[b->pos];
        /* spoken in its own time, sung on the beat; between the two, between the two */
        b->len = mix(spoken, beats * 1.0f / fm_maxf(E.beat, 1.0f) * E.tempo * (E.beat > 5.6f ? 2.0f : 1.0f), b->sing);
        if (!b->told) {
            b->told = 1;
            if (b->ch < 3u) {
                tell(b->ch, s->root * fm_exp2f(b->base + (float)b->say.up[b->pos] * (1.0f / 24.0f)), 0.5f * b->loud, b->len / pace * 0.9f);
                if (b == &B.b[B.turn_ & 1u] || B.act == SONG)
                    if (b->ch < 2u && (B.act != SONG || b->ch == 0u))
                        write_down(z->c, z->v, z->k, b->say.end[b->pos], b->ch, B.act == SONG && B.reps > 2u);
            }
        }
        phone = b->t < tc ? z->c : b->t < b->len - tk || z->k == 255u ? z->v : z->k;
        want = (float)PHONE[phone].amp * 0.01f * (b->say.beats[b->pos] > 1u ? 1.0f : 0.80f);
        if (b->pos + 1u == b->say.n && b->t > b->len - 0.10f)
            want *= 0.25f;
        b->t += DT * pace;
        if (b->t >= b->len) {
            b->t = 0.0f;
            b->told = 0;
            if (++b->pos >= b->say.n)
                b->on = 0;
        }
    }
    /* the mouth goes where the next sound is, and is never quite there: that is most of what makes it speech */
    kF = fm_minf(DT * fm_maxf(pace, 0.35f) / 0.026f, 0.6f);
    kA = fm_minf(DT * fm_maxf(pace, 0.5f) / (want > b->amp ? 0.016f : 0.026f), 0.7f);
    if (phone < 255u) {
        for (i = 0; i < 3u; i++)
            b->F[i] += ((float)PHONE[phone].f[i] - b->F[i]) * kF;
        for (i = 0; i < 4u; i++)
            b->G[i] += ((float)PHONE[phone].g[i] * 0.01f - b->G[i]) * kF;
        noise = phone == NVOW + 10u ? 0.10f : 0.006f;
    }
    b->loud += (faded(b->ch + 1u, b->level) - b->loud) * (DT / 0.4f);
    b->amp += (want * b->loud - b->amp) * kA;
    if (b->amp < 2e-5f && amp0 < 2e-5f) {
        for (i = 0; i < N2; i++)
            y[i] = 0.0f;
        return (int)b->on;
    }
    /* the voice: its own rise and fall when it speaks; the tuning's nearest step when it sings */
    to = b->base + (float)b->say.up[b->pos < b->say.n ? b->pos : b->say.n - 1u] * (1.0f / 24.0f);
    if (b->sing > 0.0f) {
        int32_t n = (int32_t)s->ndeg, j, at = 0;
        float best = 9.0f;
        for (j = 0; j < 5 * n; j++)
            if (fm_fabsf(step_lg(s, j) - to) < best) {
                best = fm_fabsf(step_lg(s, j) - to);
                at = j;
            }
        to = mix(to, step_lg(s, at + (int32_t)b->deg), b->sing);
    }
    b->lg += (to - b->lg) * fm_minf(DT * fm_maxf(pace, 0.4f) / 0.045f, 0.5f);
    b->vib += (4.6f + b->size) * DT;
    b->vib -= fm_floorf(b->vib);
    b->tune += ((2.0f * unit() - 1.0f) * 0.010f - b->tune) * 0.12f;          /* no throat is steady */
    hz = s->root * fm_exp2f(b->lg + woo + b->tune + 0.011f * b->sing * fm_minf(b->t * 3.0f, 1.0f) * isin((uint32_t)(b->vib * 65536.0f) << 16));
    inc = (uint32_t)(hz * turn * 0.5f);
    w = bow_wave(hz);
    for (i = 0; i < 4u; i++) {
        float f = (i < 3u ? b->F[i] : 3500.0f) * b->size;
        f = fm_clampf(f, hz * 0.9f, 7000.0f);
        c[i] = svf_set(f, i == 0u ? 3.8f : 5.0f + 2.0f * (float)i);
        g[i] = b->G[i] * ((i & 1u) ? -1.0f : 1.0f);
    }
    d = (b->amp - amp0) * (1.0f / (float)N2);
    k = 0.85f * fm_minf(1.0f, 0.45f + 130.0f / hz);
    for (i = 0; i < N2; i++) {
        float x = look(w, ph);
        ph += inc;
        r = r * 1664525u + 1013904223u;
        x += (float)(int32_t)r * (1.0f / 2147483648.0f) * noise;
        amp0 += d;
        x *= amp0;
        y[i] = (svf_bp(&b->f[0], &c[0], x) * g[0] + svf_bp(&b->f[1], &c[1], x) * g[1] + svf_bp(&b->f[2], &c[2], x) * g[2] + svf_bp(&b->f[3], &c[3], x) * g[3]) * k;
    }
    E.rng2 = r ? r : 1u;
    b->ph = ph;
    return (int)b->on;
}

/* ---- the turning word ---- */
static float round_word(float pos)                            /* the word, going round for ever */
{
    uint32_t i, j;
    float f;
    while (pos >= (float)B.wlen)
        pos -= (float)B.wlen;
    i = (uint32_t)(int32_t)pos;
    f = pos - (float)(int32_t)i;
    j = i + 1u >= B.wlen ? 0u : i + 1u;
    return ((float)word_buf[i] + ((float)word_buf[j] - (float)word_buf[i]) * f) * (1.0f / 14000.0f);
}
/* A loop whose length is a rhythm becomes, when it is short enough, a loop whose length is a pitch. In between there is no
 * place where the one stops and the other starts. Two overlapping windows, begun every hop */
static void melting(void)
{
    static float y[N2];
    uint32_t k, i;
    for (k = 0; k < NMELT; k++) {
        melt_t *m = &B.m[k];
        float lv0 = m->lv, d, dp;
        {   /* (as loud through the word's quiet places, once it is a note) */
            float note = fm_clampf(2.0f - m->hop * (1.0f / 500.0f), 0.0f, 1.0f), e = B.thick[(uint32_t)(int32_t)(fm_clampf(B.scan, 0.0f, 0.99f) * 32.0f)];
            m->lv += (m->want * (1.0f + note * (0.85f / fm_maxf(e, 0.32f) - 1.0f)) - m->lv) * (DT / 0.7f);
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
                float start = B.scan * (float)B.wlen;
                m->p -= 1.0f;
                m->b = m->a;
                m->a = (uint32_t)(int32_t)start;
            } else {
                m->a++;
                m->b++;
            }
            if (m->a >= B.wlen) m->a -= B.wlen;
            if (m->b >= B.wlen) m->b -= B.wlen;
            u = 0.5f - 0.5f * icos((uint32_t)(int32_t)(m->p * 1073741824.0f) * 2u);
            lv0 += d;
            x = ((float)word_buf[m->a] * u + (float)word_buf[m->b] * (1.0f - u)) * (lv0 * (1.0f / 14000.0f));
            y[2u * i] = 0.5f * (x + B.sp[2u + k].d[0]);               /* (up to the mouths' rate; its last sample kept in a corner) */
            y[2u * i + 1u] = x;
            B.sp[2u + k].d[0] = x;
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
    float dv = (B.v_loop - B.loop_) * (1.0f / (float)N2), len = (float)B.wlen;
    uint32_t i;
    if (B.v_loop < 1e-4f && B.loop_ < 1e-4f)
        return;
    for (i = 0; i < N2; i++) {
        B.loop_ += dv;
        a[i] = round_word(B.lpos) * B.loop_;
        b[i] = round_word(B.lpos + len * 0.5f) * B.loop_;
        B.lpos += 0.5f;
        if (B.lpos >= len)
            B.lpos -= len;
    }
    place(&B.sp[0], a, -0.62f, es_l, es_r);
    place(&B.sp[1], b, 0.62f, es_l, es_r);
}
static void murmur(void)                                      /* the crowd: what has been said, still being said, by others, further off */
{
    uint32_t k, i;
    if (B.murm < 0.002f)
        return;
    for (k = 0; k < NMURM; k++) {
        float pos = B.mu[k].pos;
        for (i = 0; i < N; i++) {
            uint32_t j;
            float x, e;
            if (B.mu[k].w >= 1.0f) {
                float len = span(0.35f, 0.8f) * SN_SR, p = span(-0.95f, 0.95f);
                B.mu[k].rate = fm_exp2f(span(-0.42f, 0.40f));
                pos = (float)(int32_t)((E.tr_w + i) & (TRAIL_N - 1u)) - span(len * 1.5f + 400.0f, (float)TRAIL_N - 600.0f);
                if (pos < 0.0f)
                    pos += (float)TRAIL_N;
                B.mu[k].w = 0.0f;
                B.mu[k].dw = 1.0f / len;
                B.mu[k].l = 0.7f - 0.45f * p;
                B.mu[k].r = 0.7f + 0.45f * p;
            }
            j = (uint32_t)(int32_t)pos;
            x = (float)trail[j & (TRAIL_N - 1u)];
            x += ((float)trail[(j + 1u) & (TRAIL_N - 1u)] - x) * (pos - (float)(int32_t)j);
            e = 4.0f * B.mu[k].w * (1.0f - B.mu[k].w);
            x *= e * e * B.murm * (1.0f / 14000.0f);
            far_l[i] += x * B.mu[k].l;
            far_r[i] += x * B.mu[k].r;
            B.mu[k].w += B.mu[k].dw;
            pos += B.mu[k].rate;
            if (pos >= (float)TRAIL_N)
                pos -= (float)TRAIL_N;
        }
        B.mu[k].pos = pos;
    }
}

/* ---- how it goes round ---- */
static void act_to(uint32_t a)
{
    B.act = a;
    B.at = 0.0f;
    B.reps = 0;
    B.gap = a == TALK ? 1.2f : 0.5f;
}
static void babel_born(void)
{
    static const float BASE[NBEING] = {2.02f, 1.42f, 0.12f, 2.78f, 2.36f, 3.55f}, SIZE[NBEING] = {1.10f, 0.96f, 0.74f, 1.32f, 1.17f, 1.62f},
                       PACE[NBEING] = {1.0f, 0.92f, 0.16f, 1.15f, 1.04f, 3.6f}, SIDE[NBEING] = {-0.92f, 0.92f, 0.0f, 0.45f, -0.4f, 0.8f};
    uint32_t i, j;
    clear((uint32_t *)(void *)&B, sizeof B / 4u);
    language();
    for (i = 0; i <= NBEING; i++) {
        being_t *b = i < NBEING ? &B.b[i] : &B.scribe;
        uint32_t k = i < NBEING ? i : 0u;
        b->base = b->lg = BASE[k] + span(-0.14f, 0.14f);
        b->size = SIZE[k] * span(0.95f, 1.05f);
        b->pace = PACE[k] * span(0.93f, 1.07f);
        b->side = SIDE[k];
        b->ch = i < 3u ? i : 3u;
        b->at.far = 1.0f;
        for (j = 0; j < 3u; j++)
            b->F[j] = (float)PHONE[5].f[j];
        b->ph = rnd();
    }
    B.scribe.pace = 1.0f;
    B.scribe.level = B.scribe.loud = 1.0f;
    for (i = 0; i < 2u + NMELT; i++)
        B.sp[i].far = 1.0f;
    for (i = 0; i < NMURM; i++) {
        B.mu[i].w = unit();
        B.mu[i].dw = 1.0f / (0.5f * SN_SR);
        B.mu[i].rate = 1.0f;
    }
    B.wlen = WBUF / 2u;
    phrase(&B.phrase, 3u);
    act_to(TALK);
}
static void babel(void)
{
    static float y[N2];
    const shell_t *s = S();
    uint32_t i, k, busy = 0;
    float wake = fm_minf(1.0f, E.age * 0.25f), dt = DT * E.rate, woo = drift > 0.0f ? 0.03f * drift * drift * E.side[0] : 0.0f;
    float loop_to = 0.0f, melt_to = 0.0f, crowd_to = 0.0f, murm_to = 0.06f;
    for (i = 0; i < N2; i++)
        ed_l[i] = ed_r[i] = es_l[i] = es_r[i] = 0.0f;
    B.at += dt;
    for (i = 0; i < NBEING; i++)
        busy |= (B.b[i].on ? 1u : 0u) << i;
    /* the giant is always in the middle of saying it */
    if (!B.b[2].on && B.act != CROWD && E.age > 5.0f)
        speak(&B.b[2], B.act == LOOP || B.act == MELT ? &B.two : &B.phrase, 0.6f, 0.85f, 0u);
    B.b[2].level = B.act == TALK ? 0.46f * fm_minf(1.0f, B.at * 0.08f) : B.act == MELT ? 0.30f : B.act == CROWD && B.at > 8.0f ? 0.0f : 0.46f;
    B.b[5].level = 0.16f;
    if (B.act == TALK) {
        if (!(busy & 3u)) {
            B.gap -= dt;
            if (B.gap <= 0.0f && B.at > 34.0f && B.count) {
                act_to(SONG);
            } else if (B.gap <= 0.0f) {
                k = B.turn_ ^= 1u;
                if (B.count++ && unit() < 0.45f) {            /* an answer picks up how the last one ended */
                    say_t was = B.phrase;
                    phrase(&B.phrase, 1u + die(3));
                    if (was.n > 1u && B.phrase.n + 2u <= NSAY)
                        for (i = was.n - 2u; i < was.n; i++) {
                            uint32_t j = B.phrase.n++;
                            B.phrase.s[j] = was.s[i];
                            B.phrase.end[j] = was.end[i];
                            B.phrase.beats[j] = was.beats[i];
                            B.phrase.up[j] = (int8_t)(was.up[i] / 2 - 3);
                        }
                } else
                    phrase(&B.phrase, 2u + die(3));
                B.b[k].level = wake * (B.at < 7.0f ? 0.45f : B.at < 14.0f ? 0.7f : 1.0f);     /* (after nothing, quietly) */
                speak(&B.b[k], &B.phrase, 0.0f, 0.0f, 0u);
                if (unit() < 0.45f * crowd())
                    speak(&B.b[5], &B.phrase, 1.0f + unit(), 0.0f, 0u);          /* and the fly has it too, at once */
                if (unit() < 0.25f) {
                    B.b[3 + die(2)].level = 0.30f;
                    speak(&B.b[3 + die(2)], &B.phrase, 0.35f, 0.0f, 0u);
                }
                B.gap = span(0.45f, 1.7f);
            }
        }
    } else if (B.act == SONG) {                               /* the same again, exactly; and again. Each time more of them, and more nearly sung */
        if (!B.reps && B.gap > 0.0f) {
            B.gap -= dt;
            if (B.gap <= 0.0f) {
                uint32_t beats = 0;
                do
                    phrase(&B.phrase, 2u + die(2));
                while (B.phrase.n < 4u || B.phrase.n > 8u);
                for (i = 0; i < B.phrase.n; i++)
                    beats += B.phrase.beats[i];
                B.bar = (beats + 5u) & ~3u;
                B.count = 0;
                B.reps = 1;
                B.wait_word = 0;
            }
        } else if (tick && !(E.beat > 5.6f && (E.beats & 1u))) {        /* (while the pulse is quick, on every other one) */
            if (B.count == 0u && B.reps > 12u) {
                /* the word that goes on: the last two syllables of it, or a word */
                uint32_t from = B.phrase.n - 2u;
                B.two.n = 2;
                for (i = 0; i < 2u; i++) {
                    B.two.s[i] = B.phrase.s[from + i];
                    B.two.end[i] = (uint8_t)i;
                    B.two.beats[i] = 1;
                    B.two.up[i] = (int8_t)(i ? -2 : 3);
                }
                B.scribe.base = B.b[0].base - 0.2f;
                speak(&B.scribe, &B.two, 0.0f, 0.55f, 0u);
                B.wrote = 0;
                B.wait_word = 1;
                act_to(LOOP);
            } else {
                if (B.count == 0u) {
                    float sing = fm_clampf(((float)B.reps - 2.0f) * 0.2f, 0.0f, 1.0f);
                    static const uint32_t STEP[5] = {0, 0, 0, 2, 4};
                    for (i = 0; i < 5u; i++) {
                        k = i == 2u ? 5u : i;
                        if (k == 5u || B.reps < (i ? i * 2u + 1u : 1u))
                            continue;
                        B.b[k].level = (i == 0u ? 0.95f : i == 1u ? 0.8f : 0.5f) * (B.reps > 11u ? 0.7f : 1.0f);
                        /* from the ninth on they come in one after another: a round */
                        speak(&B.b[k], &B.phrase, B.reps > 8u && i ? (float)(i == 1u ? 2u : i) * 2.0f / E.beat * (E.beat > 5.6f ? 2.0f : 1.0f) : 0.0f, sing, STEP[i]);
                    }
                    B.reps++;
                }
                if (++B.count >= B.bar)
                    B.count = 0;
            }
        }
    } else if (B.act == LOOP) {
        if (!B.wait_word) {
            loop_to = 0.95f;
            if (B.at > 32.0f) {
                float lg[NMELT] = {1.0f, 1.0f, 2.0f, 2.0f};
                act_to(MELT);
                for (k = 0; k < NMELT; k++) {
                    melt_t *m = &B.m[k];
                    m->to = SN_SR / (s->root * fm_exp2f(lg[k] + step_lg(s, (int32_t)(k == 0u ? 0u : k * s->ndeg / 4u + die(2)) % (int32_t)s->ndeg)));
                    m->from = (float)B.wlen;
                    m->at = 0.0f;
                    m->p = B.lpos / (float)B.wlen;
                    m->a = (uint32_t)(int32_t)B.lpos;
                    m->b = m->a;
                }
                B.scan = B.from;
                B.way = 1.0f;
            }
        }
    } else if (B.act == MELT) {
        loop_to = B.at < 3.0f ? 0.6f : 0.0f;
        melt_to = B.at > 4.0f && B.at < 52.0f ? 1.0f : 0.0f;
        for (k = 0; k < NMELT; k++) {
            float begin = 2.0f + 3.5f * (float)k, turn_back = 48.0f + 1.5f * (float)k;
            melt_t *m = &B.m[k];
            m->want = B.at > (float)k * 2.5f && B.at < 58.0f + (float)k ? (k == 0u ? 0.62f : 0.42f) * faded(k, 1.0f) : 0.0f;
            m->at = B.at < turn_back ? (B.at - begin) * (1.0f / 13.0f) : 1.0f - (B.at - turn_back) * (1.0f / 11.0f);
        }
        i = (uint32_t)(int32_t)(B.scan * 32.0f);
        if (B.at > 12.0f && B.at < 48.0f)                     /* the chord says the word: once, very slowly, and quicker where there is little of it */
        {
            B.scan += B.way * dt * (B.thick[i] < 0.30f ? 0.22f : 0.030f);
            if (B.scan >= B.till || B.scan <= B.from)
                B.way = B.scan >= B.till ? -1.0f : 1.0f;
            B.scan = fm_clampf(B.scan, B.from, B.till);
        }
        else if (B.at >= 48.0f)
            B.scan = fm_maxf(B.scan - dt * 0.11f, B.from);
        murm_to = B.at > 46.0f ? 0.7f : 0.05f;
        if (B.at > 62.0f) {
            act_to(CROWD);
            B.sync = 0.0f;
            B.count = 0;
        }
    } else {                                                  /* CROWD */
        float in = fm_clampf(B.at * (1.0f / 30.0f), 0.0f, 1.0f);
        crowd_to = B.at < 36.0f ? 1.0f : 0.0f;
        murm_to = B.at < 27.0f ? 0.7f + 0.4f * in : 0.0f;
        B.sync = in;
        if (B.at < 24.0f) {
            for (i = 0; i < NBEING; i++)
                if (i != 2u && !B.b[i].on && unit() < 0.02f) {
                    if (unit() < in)
                        speak(&B.b[i], &B.two, 0.0f, 0.4f * in, 0u);
                    else {
                        phrase(&B.phrase, 1u + die(3));
                        speak(&B.b[i], &B.phrase, 0.0f, 0.0f, 0u);
                    }
                    B.b[i].level = i == 5u ? 0.16f : 0.42f;
                }
        } else if (B.at < 35.5f) {                            /* in step: each time they are less apart */
            if (tick && (E.beats & 7u) == 0u && B.count < 8u) {
                float apart = fm_maxf(0.0f, 1.0f - (B.at - 24.0f) * 0.13f) * 0.5f;
                for (i = 0; i < NBEING; i++) {
                    B.b[i].level = i == 2u ? 0.7f : i == 5u ? 0.14f : 0.62f;
                    speak(&B.b[i], &B.two, unit() * apart, 1.0f, i > 2u && i < 5u ? (i - 2u) * 2u : 0u);
                }
                B.count++;
            }
        } else if (B.at > 44.0f) {                            /* and nothing, for a breath or two */
            B.count = 0;
            phrase(&B.phrase, 3u);
            act_to(TALK);
        }
    }
    /* the word being taken down, out of hearing */
    if (B.wait_word) {
        (void)voice(&B.scribe, y, 0.0f);
        for (i = 0; i < N && B.wrote < WBUF; i++) {
            float x = fm_clampf((y[2u * i] + y[2u * i + 1u]) * 0.5f * 1.5f, -2.2f, 2.2f);
            word_buf[B.wrote++] = (int16_t)(int32_t)(x * 14000.0f);
        }
        if ((!B.scribe.on && B.scribe.amp < 0.003f) || B.wrote >= WBUF) {
            B.wlen = B.wrote > 2400u ? B.wrote : 2400u;
            while (B.wrote < B.wlen)
                word_buf[B.wrote++] = 0;
            for (i = 0; i < 160u; i++) {                      /* its ends let down, so that it goes round without a seam */
                float e = smooth((float)i * (1.0f / 160.0f));
                word_buf[i] = (int16_t)(int32_t)((float)word_buf[i] * e);
                word_buf[B.wlen - 1u - i] = (int16_t)(int32_t)((float)word_buf[B.wlen - 1u - i] * e);
            }
            {
                float top = 1.0f;
                for (k = 0; k < 32u; k++) {
                    uint32_t from = k * B.wlen / 32u;
                    float e = 1.0f;
                    for (i = 0; i < B.wlen / 32u; i++)
                        e += (float)word_buf[from + i] * (float)word_buf[from + i];
                    B.thick[k] = fm_sqrtf(e);
                    top = fm_maxf(top, B.thick[k]);
                }
                for (k = 0; k < 32u; k++)
                    B.thick[k] /= top;
                B.thick[32] = B.thick[31];
                for (k = 0; k < 28u && B.thick[k] < 0.35f; k++)
                    ;
                B.from = ((float)k + 0.5f) * (1.0f / 32.0f);
                for (k = 31u; k > 4u && B.thick[k] < 0.35f; k--)
                    ;
                B.till = fm_maxf((float)k * (1.0f / 32.0f), B.from + 0.05f);
            }
            B.lpos = 0.0f;
            B.wait_word = 0;
        }
    }
    if (B.act == LOOP && !B.wait_word) {                      /* each time round is written down again (and the picture mishears) */
        if (B.lpos < B.lastlp) {
            for (i = 0; i < 2u; i++)
                write_down(B.two.s[i].c, B.two.s[i].v, B.two.s[i].k, i, 0u, 1u);
            tell(0u, s->root * fm_exp2f(B.scribe.base), 0.5f, 0.2f);
        }
        B.lastlp = B.lpos;
    }
    B.v_loop += (loop_to - B.v_loop) * (DT / 1.5f);
    B.melt += (melt_to - B.melt) * (DT / 3.0f);
    B.v_melt = B.melt;
    B.v_crowd += (crowd_to - B.v_crowd) * (DT / 3.0f);
    B.murm += (murm_to - B.murm) * (DT / 3.0f);
    for (i = 0; i < NBEING; i++) {
        being_t *b = &B.b[i];
        float wet = i == 2u ? 0.30f : i > 2u ? 0.55f : B.act == CROWD ? 0.5f : 0.16f, side = b->side;
        if (i == 5u)                                          /* the fly goes round and round */
            side = 0.95f * isin((uint32_t)(E.orbit * 4.0f * 65536.0f) << 16);
        else if (i > 2u)
            side = 0.8f * isin((uint32_t)((E.orbit + (float)i * 0.4f) * 65536.0f) << 16);
        if (b->amp < 2e-5f && !b->on)
            continue;
        (void)voice(b, y, woo);
        place(&b->at, y, side, es_l, es_r);
        for (k = 0; k < N; k++) {
            float x = (y[2u * k] + y[2u * k + 1u]) * 0.5f * wet;
            ed_l[k] += x * (0.7f - 0.3f * side);
            ed_r[k] += x * (0.7f + 0.3f * side);
        }
    }
    looping();
    melting();
    murmur();
    for (i = 0; i < N; i++) {
        send_l[i] = ed_l[i] + (es_l[2u * i] + es_l[2u * i + 1u]) * 0.11f;
        send_r[i] = ed_r[i] + (es_r[2u * i] + es_r[2u * i + 1u]) * 0.11f;
    }
    for (i = 0; i < N2; i++) {
        air_l[i] = es_l[i] * 1.5f * wake;
        air_r[i] = es_r[i] * 1.5f * wake;
    }
    E.sync += (0.2f + 0.7f * (B.act == SONG ? fm_minf(1.0f, (float)B.reps * 0.09f) : B.act == CROWD ? B.sync : 0.4f) - E.sync) * (DT / 3.0f);
}
