/* SPDX-License-Identifier: MPL-2.0 */
/* RUNES (part of snail.c): music made the way a language is.
 *
 * Every shell grows an alphabet (shell_letters: the one SCRIPT writes in), and out of it two dozen words. A word is a few notes
 * whose rise and fall, lengths and letters never change: it can be learnt, as a word can. A few are said all the time, most hardly
 * ever. Words make lines, with a beginning, a middle and an end: one line leaves off in the air, the next brings it home, and
 * lines that belong together end on the same word, which is a rhyme. It starts with three words and learns more.
 *
 * Three instruments, made for this:
 *   LETTER     a ring of 32 weights on springs, pushed into the shape of a letter and let go; what is heard is the ring's own outline,
 *              gone round at the note's pitch. So every letter has its sound, and the sound goes on moving as the ring does
 *   CONDENSER  a note's overtones begin scattered, in pitch and round the head, and fall together into it; let go, they evaporate
 *   ECOLOGY    a low note whose eight overtones live on one another: each crowds out the next, round in a ring, so none ever wins
 *
 * It goes round slowly, the same few words going through all of it:
 *   SAY    line and answer, from one side and the other
 *   ROUND  one line, over and over, at once at four speeds: the slowest eight times slower than the quickest
 *   LOOP   one word round and round, each side half a turn behind the other
 *   MELT   the word goes round faster until its turning is a note; four of them, a chord, that still has the word inside it, read slowly
 *   CROWD  everyone at once; bit by bit in step; one word, all together. Then nothing, for a breath or two */
#ifdef TYPES
enum { SAY, ROUND };
#define NWORD 24u
#define LINE_N 18u                       /* notes in a line */
#define NRING 8u
#define RM 32u                           /* weights in a ring */
#define RT 128u                          /* its outline, drawn finer for playing */
#define NCOND 6u
#define CP 7u                            /* overtones of the condenser's */
#define EP 8u                            /* and the ecology's */
#define NREAD 6u
typedef struct { uint8_t n, st0; int8_t st[LINE_N]; uint8_t len[LINE_N], c[LINE_N], v[LINE_N], end[LINE_N]; } line_t;
typedef struct {
    float p[RM], u[RM], q[RM], t[RT + 1u];                    /* where each weight is, how fast, where it rests; its outline as it was last drawn */
    float a, b, da, db, amp, lg, from, stiff, side;
    uint32_t ph, fresh, soft;
    spot_t at;
} ring_t;
typedef struct { osc_t o[CP]; float sc[CP], pan[CP], lv[CP], t, secs, lg, amp, side; int on; } cond_t;
typedef struct { osc_t o[EP]; float x[EP], env, lg; int on; } eco_t;
typedef struct { line_t line; float left, mult, amp, side, wait; int32_t shift; uint32_t pos, on, inst, oct, ch, write, again; } reader_t;
typedef struct {
    struct { uint8_t n, len[4], c[4], v[4]; int8_t st[4]; } word[NWORD];
    float kap[NLETTER][NJ], ang[NLETTER];
    uint8_t con[9], vow[5], nc, nv;
    ring_t rg[NRING], sc[3];
    cond_t cd[NCOND];
    eco_t ec[2];
    reader_t rd[NREAD];
    line_t old[4], line, two;
    uint32_t act, reps, count, lines, known, rhyme, pass, ecn;
    int32_t last;
    float bed, at, gap, sync, third;
} runes_t;
#else
#define R one.runes

/* ---- the language ---- */
static void grammar(void)
{
    static const uint8_t LEN[8] = {1, 2, 2, 2, 2, 3, 3, 4};
    uint32_t i, j, k;
    shell_letters(S()->seed, R.kap, R.ang);
    R.nc = (uint8_t)(6u + die(4));
    R.nv = (uint8_t)(3u + die(3));
    for (i = 0; i < R.nc; i++)
        do {
            R.con[i] = (uint8_t)(8u + die(12));
            for (k = 0, j = 0; j < i; j++)
                k |= R.con[j] == R.con[i];
        } while (k);
    for (i = 0; i < R.nv; i++)
        do {
            R.vow[i] = (uint8_t)die(8);
            for (k = 0, j = 0; j < i; j++)
                k |= R.vow[j] == R.vow[i];
        } while (k);
    for (i = 0; i < NWORD; i++) {
        int32_t at = 0, way = (i ^ S()->seed) & 1u ? 1 : -1;
        R.word[i].n = (uint8_t)(i % 6u == 5u ? 1u + die(2) : 2u + die(3));              /* every sixth is a small one, to join with */
        for (j = 0; j < R.word[i].n; j++) {
            R.word[i].st[j] = (int8_t)at;
            R.word[i].len[j] = (uint8_t)(LEN[die(8)] + (j + 1u == R.word[i].n && R.word[i].n > 1u ? 1u : 0u));
            R.word[i].c[j] = R.con[(uint32_t)(int32_t)(unit() * unit() * (float)R.nc)];
            R.word[i].v[j] = R.vow[(uint32_t)(int32_t)(unit() * unit() * (float)R.nv)];
            if (die(4) == 0u)
                way = -way;
            at += way * (int32_t)(die(5) == 0u ? 0u : die(4) == 0u ? 3u : 1u + (die(3) == 0u));
        }
    }
}
static void add_word(line_t *l, uint32_t w, int32_t from, int turned)      /* turned: 1 upside down; 2 exactly there */
{
    uint32_t j;
    int32_t lo = 99, hi = -99, n = (int32_t)S()->ndeg;
    if (l->n + R.word[w].n > LINE_N)
        return;
    for (j = 0; j < R.word[w].n; j++) {
        int32_t t = from + (turned ? -R.word[w].st[j] : R.word[w].st[j]);
        lo = t < lo ? t : lo;
        hi = t > hi ? t : hi;
    }
    if (turned != 2) {                                        /* kept where it can be sung: moved whole, never changed */
        if (hi > n + n / 2)
            from -= hi - n - n / 2;
        else if (lo < -1)
            from += -1 - lo;
    }
    turned &= 1;
    for (j = 0; j < R.word[w].n; j++) {
        uint32_t i = l->n++;
        l->st[i] = (int8_t)(from + (turned ? -R.word[w].st[j] : R.word[w].st[j]));
        l->len[i] = R.word[w].len[j];
        l->c[i] = R.word[w].c[j];
        l->v[i] = R.word[w].v[j];
        l->end[i] = j + 1u == R.word[w].n;
    }
}
static uint32_t known_word(void)                              /* the first ones learnt are the ones said most, for ever */
{
    return (uint32_t)(int32_t)(unit() * unit() * (float)R.known);
}
/* a line: who, what, whom. It ends in the air (a question) or at home; ends: the word it must end on, for the rhyme */
static uint32_t compose(line_t *l, int home, uint32_t ends)
{
    int32_t n = (int32_t)S()->ndeg, at = R.last, to, reach;
    uint32_t k, w = ends < NWORD ? ends : known_word();
    l->n = 0;
    for (k = 0; k < 2u; k++) {
        uint32_t x = known_word();
        at += (int32_t)die(3) - 1;
        at = at < 0 ? at + 2 : at > n + 3 ? at - 3 : at;
        add_word(l, x, at, 0);
        at = l->st[l->n - 1u];
        if (k == 0u && R.known > 5u && die(3) == 0u) {
            add_word(l, 5u, at + 1, 0);
            at = l->st[l->n - 1u];
        }
    }
    /* the last word is moved whole, so that its last note falls where the line should end */
    to = home ? 0 : n > 5 ? 4 : 3;
    reach = R.word[w].st[R.word[w].n - 1u];
    if (to - reach + n - at < at - (to - reach))              /* (this octave or the next: the shorter way) */
        to += n;
    add_word(l, w, to - reach, 2);
    l->len[l->n - 1u] = (uint8_t)(l->len[l->n - 1u] + (home ? 5u : 3u));
    R.last = to;
    return w;
}

/* ---- LETTER ---- */
static void ring_new(ring_t *g, float lg, float amp, float secs, uint32_t c, uint32_t v, float side)
{
    float x = 0.0f, y = 0.0f, a = R.ang[c], X[17], Y[17], mean = 0.0f, pw = 0.0f, A = 0.010f * SR2, Z = fm_maxf(secs, 0.25f) * SR2, t0;
    uint32_t i, k;
    /* along the stroke and back again another way: the letter's outline, sixteen steps out, sixteen home */
    X[0] = Y[0] = 0.0f;
    for (i = 0; i < 16u; i++) {
        k = i * NJ / 16u;
        a += R.kap[c][k] * ((float)NJ / 16.0f);
        x += fm_cosf(FM_TWO_PI * (a - fm_floorf(a)));
        y += fm_sinf(FM_TWO_PI * (a - fm_floorf(a)));
        X[i + 1u] = x;
        Y[i + 1u] = y;
    }
    for (i = 0; i < 16u; i++) {
        float f = (float)i * (1.0f / 16.0f);                 /* (the ends brought together: it is a ring) */
        g->q[i] = Y[i] - y * f + 0.4f * (X[i] - x * f);
        g->q[RM - 1u - i] = -0.6f * (Y[i] - y * f) + 0.7f * (X[i] - x * f);
    }
    for (i = 0; i < RM; i++)
        mean += g->q[i] * (1.0f / (float)RM);
    for (i = 0; i < RM; i++) {
        g->q[i] = g->q[i] - mean + 0.35f * sn_sin[i * (SN_TAB / RM)];         /* (and a little of a plain round note in all of them) */
        pw += g->q[i] * g->q[i];
    }
    pw = 1.0f / fm_sqrtf(pw * (1.0f / (float)RM) + 1e-6f);
    for (i = 0; i < RM; i++) {
        g->q[i] *= pw;
        g->p[i] = g->q[i] * 1.0f;
        g->u[i] = 0.0f;
        g->q[i] *= 0.45f;                                     /* it is let go: it swings about a gentler copy of itself */
    }
    t0 = A * Z / (Z - A) * fm_logf(Z / A);
    g->a = (1.0f / A - 1.0f / Z) / (fm_expf(-t0 / Z) - fm_expf(-t0 / A));
    g->b = 0.0f;
    g->da = fm_expf(-1.0f / A);
    g->db = fm_expf(-1.0f / Z);
    g->lg = lg;
    g->from = v == 2u ? -0.13f : v == 3u ? 0.13f : 0.0f;      /* some vowels lean into the note from under it, or over */
    g->stiff = 420.0f * fm_exp2f(0.33f * (float)v);
    g->soft = lg > 4.2f ? 4u : lg > 3.4f ? 2u : lg > 2.6f ? 1u : 0u;
    g->amp = amp;
    g->side = side;
    g->fresh = 1u;
}
static void ring_run(ring_t *g, float *y)                     /* a block of it, one ear's worth: placed after */
{
    static float t1[RT + 1u];
    uint32_t i, k, ph = g->ph, inc;
    float a = g->a, b = g->b, f[RM], d = 1.0f / (float)N2, x = 0.0f, hz;
    float *t0 = g->t;
    /* the ring moves: each weight pulled by its two neighbours and by where it would rest; stiffer the further it is out */
    for (i = 0; i < RM; i++) {
        uint32_t l = (i + RM - 1u) & (RM - 1u), r = (i + 1u) & (RM - 1u);
        float e = g->p[i] - g->q[i];
        f[i] = g->stiff * ((g->p[l] - g->q[l]) + (g->p[r] - g->q[r]) - 2.0f * e) - 9.0f * e * (1.0f + e * e) + 5.5f * (g->u[l] + g->u[r] - 2.0f * g->u[i]) - 0.9f * g->u[i];
    }
    for (i = 0; i < RM; i++) {
        g->u[i] += f[i] * DT;
        g->p[i] += g->u[i] * DT;
        f[i] = g->p[i];
    }
    for (k = 0; k < g->soft; k++) {                           /* the higher the note, the smoother its outline: nothing past what can be heard */
        float first = f[0], prev = f[RM - 1u], here;
        for (i = 0; i < RM; i++) {
            here = f[i];
            f[i] = 0.5f * here + 0.25f * (prev + (i + 1u < RM ? f[i + 1u] : first));
            prev = here;
        }
    }
    for (i = 0; i < RM; i++) {                                /* drawn finer, through its points, as a pen would */
        float p0 = f[(i + RM - 1u) & (RM - 1u)], p1 = f[i], p2 = f[(i + 1u) & (RM - 1u)], p3 = f[(i + 2u) & (RM - 1u)];
        for (k = 0; k < RT / RM; k++) {
            float s = (float)k * ((float)RM / (float)RT);
            t1[i * (RT / RM) + k] = p1 + 0.5f * s * (p2 - p0 + s * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 + s * (3.0f * (p1 - p2) + p3 - p0)));
        }
    }
    t1[RT] = t1[0];
    if (g->fresh)
        for (i = 0; i <= RT; i++)
            t0[i] = t1[i];
    g->fresh = 0u;
    g->from += (0.0f - g->from) * (DT / 0.07f);
    hz = S()->root * fm_exp2f(g->lg + g->from);
    inc = (uint32_t)(hz * turn * 0.5f);
    for (i = 0; i < N2; i++) {
        uint32_t j = ph >> 25;
        float s = (float)(int32_t)(ph & 0x1FFFFFFu) * (1.0f / 33554432.0f), o, n;
        ph += inc;
        b = (b + a) * g->db;
        a *= g->da;
        x += d;
        o = t0[j] + (t0[j + 1u] - t0[j]) * s;
        n = t1[j] + (t1[j + 1u] - t1[j]) * s;
        y[i] = (o + (n - o) * x) * b * g->amp;
    }
    for (i = 0; i <= RT; i++)
        t0[i] = t1[i];
    g->ph = ph;
    g->a = a;
    g->b = b;
}
static int ring_on(const ring_t *g) { return g->a > 1e-7f || g->b * g->amp > 3e-5f; }

/* ---- CONDENSER ---- */
static void cond_new(float lg, float amp, float secs, float side)
{
    cond_t *c = 0;
    uint32_t i;
    for (i = 0; i < NCOND; i++)
        if (!R.cd[i].on)
            c = &R.cd[i];
    if (!c)
        return;
    c->on = 1;
    c->t = 0.0f;
    c->secs = secs;
    c->lg = lg;
    c->amp = amp;
    c->side = side;
    for (i = 0; i < CP; i++) {
        c->o[i].ph = rnd();
        c->o[i].l = c->o[i].r = 0.0f;
        c->sc[i] = (0.25f + 0.55f * unit()) * (die(2) ? 1.0f : -1.0f);          /* up to most of an octave away */
        c->pan[i] = 1.9f * unit() - 0.95f;
        c->lv[i] = span(0.6f, 1.0f) / (1.0f + 0.62f * (float)i);
    }
}
static void condense(void)
{
    uint32_t v, i;
    for (v = 0; v < NCOND; v++) {
        cond_t *c = &R.cd[v];
        float in, out, env, hz;
        if (!c->on)
            continue;
        c->t += DT;
        in = fm_expf(-c->t * (1.0f / 0.17f));                 /* how scattered still */
        out = fm_maxf(0.0f, (c->t - c->secs) * (1.0f / 1.5f));       /* how far gone again */
        if (out >= 1.0f) {
            c->on = 0;
            continue;
        }
        env = (1.0f - fm_expf(-c->t * (1.0f / 0.06f))) * (1.0f - smooth(out)) * c->amp;
        hz = S()->root * fm_exp2f(c->lg);
        for (i = 0; i < CP; i++) {
            float away = in + 0.55f * out * out, f = hz * (float)(i + 1u) * fm_exp2f(c->sc[i] * away), g, p, near_ = 1.0f / (1.0f + 5.0f * away);
            g = env * c->lv[i] * near_ * fm_minf(1.0f, 900.0f / f) * (f < 5000.0f ? 1.0f : 0.0f);
            p = c->side + (c->pan[i] - c->side) * fm_minf(1.0f, away * 1.5f);
            c->o[i].inc = (uint32_t)(f * turn);
            osc_to(&c->o[i], g * (0.62f - 0.5f * p), g * (0.62f + 0.5f * p));
            osc_run(&c->o[i], sn_sin, far_l, far_r);
        }
    }
}

/* ---- ECOLOGY ---- */
static void eco_new(float lg)
{
    eco_t *e;
    uint32_t i;
    R.ec[R.ecn].on = 2;
    R.ecn ^= 1u;
    e = &R.ec[R.ecn];
    if (e->env > 0.02f) {                                     /* (the one before last not gone yet: it stays as it is) */
        e->on = 1;
        return;
    }
    e->on = 1;
    e->lg = lg;
    for (i = 0; i < EP; i++) {
        e->x[i] = 0.05f + 0.5f * unit();
        e->o[i].ph = rnd();
        e->o[i].l = e->o[i].r = 0.0f;
    }
}
static void ecology(float level)
{
    uint32_t v, i, j;
    for (v = 0; v < 2u; v++) {
        eco_t *e = &R.ec[v];
        float all = 0.0f, hz;
        e->env += ((e->on == 1 ? 1.0f : 0.0f) - e->env) * (DT / (e->on == 1 ? 1.6f : 1.3f));
        if (e->env < 0.002f)
            continue;
        for (i = 0; i < EP; i++)
            all += e->x[i];
        hz = S()->root * fm_exp2f(e->lg);
        for (i = 0; i < EP; i++) {
            float x = e->x[i], next = e->x[(i + 1u) % EP], prev = e->x[(i + EP - 1u) % EP], g, p;
            /* each is hemmed in a little by all, a lot by the one after it, and hardly by the one before */
            x += x * (1.0f - x - 0.95f * (all - x - next - prev) - 1.9f * next - 0.35f * prev) * DT * 1.9f * E.rate + 0.0004f * DT;
            e->x[i] = fm_clampf(x, 0.0002f, 1.2f);
            g = e->env * level * fm_sqrtf(e->x[i]) * 0.30f / (1.0f + 0.28f * (float)i) * (0.75f + 0.25f * E.tide);
            if (i == 0u)
                g = fm_maxf(g, e->env * level * 0.14f);        /* (the note itself never quite dies out) */
            p = i ? 0.75f * isin((uint32_t)((float)i * 0.31f * 65536.0f) << 16) : 0.0f;
            e->o[i].inc = (uint32_t)(hz * (float)(i + 1u) * turn);
            j = i;
            osc_to(&e->o[j], g * (0.6f - 0.4f * p), g * (0.6f + 0.4f * p));
            osc_run(&e->o[j], sn_sin, near_l, near_r);
        }
    }
}

/* ---- reading aloud ---- */
static void play(reader_t *r, uint32_t i)
{
    const shell_t *s = S();
    const line_t *l = &r->line;
    float lg, secs = (float)l->len[i] * r->mult / fm_maxf(E.beat, 1.0f), amp = r->amp * (0.80f + 0.20f * E.tide) * span(0.9f, 1.0f);
    ring_t *g = 0;
    float lo = 1e9f;
    uint32_t k, v = l->v[i];
    if (stray(late_))
        return;
    amp = faded(r->ch + r->inst * 3u, amp);
    lg = astray((float)r->oct + step_lg(s, l->st[i] + r->shift));
    while (lg > 5.2f)
        lg -= 1.0f;
    tell(r->ch, s->root * fm_exp2f(lg), amp * 1.4f, fm_minf(secs, 8.0f) * 0.95f);
    if (r->write)
        write_down(l->c[i], v, 255u, l->end[i], r->ch, r->again);
    amp *= fm_minf(1.0f, 420.0f / (s->root * fm_exp2f(lg)) + 0.30f);
    if (r->inst == 1u) {
        cond_new(lg, amp * 0.50f, fm_maxf(secs * 0.8f, 0.3f), r->side);
        if (v == 1u || v == 4u)                                /* a vowel some letters carry: its octave with it, faintly, or its fifth */
            cond_new(lg + (v == 1u ? 1.0f : 0.584963f), amp * 0.16f, fm_maxf(secs * 0.5f, 0.3f), -r->side);
        return;
    }
    for (k = 0; k < NRING; k++) {
        float e = ring_on(&R.rg[k]) ? R.rg[k].b * R.rg[k].amp + (R.rg[k].a > 1e-4f ? 1.0f : 0.0f) + 0.001f : 0.0f;
        if (e < lo) {
            lo = e;
            g = &R.rg[k];
        }
    }
    if (g && lo < 0.012f) {
        clear(&g->at, sizeof g->at);
        g->at.far = 1.0f;
        ring_new(g, lg, amp * 0.25f, fm_clampf(secs * 1.15f, 0.35f, 5.0f), l->c[i], v, r->side);
    }
}
static void read_out(uint32_t k, const line_t *l, uint32_t inst, uint32_t oct, int32_t shift, float mult, float amp, float side, float wait, uint32_t write)
{
    reader_t *r = &R.rd[k];
    r->line = *l;
    r->pos = 0;
    r->left = 0.0f;
    r->on = l->n > 0u;
    r->inst = inst;
    r->oct = oct;
    r->shift = shift;
    r->mult = mult;
    r->amp = amp;
    r->side = side;
    r->wait = wait;                                            /* in beats */
    r->ch = oct < 2u ? 2u : inst;
    r->write = write;
    r->again = write == 2u;
}
static void readers(void)                                      /* on every half beat */
{
    uint32_t k;
    for (k = 0; k < NREAD; k++) {
        reader_t *r = &R.rd[k];
        if (!r->on)
            continue;
        if (r->wait > 0.0f) {
            r->wait -= 0.5f;
            continue;
        }
        if (r->left <= 0.0f) {
            if (r->pos >= r->line.n) {
                r->on = 0;
                continue;
            }
            play(r, r->pos);
            r->left += (float)r->line.len[r->pos] * r->mult;
            r->pos++;
        }
        r->left -= 0.5f;
    }
}
static float beats_in(const line_t *l)
{
    uint32_t i, n = 0;
    for (i = 0; i < l->n; i++)
        n += l->len[i];
    return (float)n;
}

/* ---- how it goes round ---- */
static void rune_act(uint32_t a)
{
    R.act = a;
    R.at = 0.0f;
    R.reps = R.count = 0;
    R.gap = a == SAY ? 4.0f : 2.0f;
}
static void runes_born(void)
{
    clear(&R, sizeof R);
    grammar();
    turning_born(1u);
    R.known = 3u;
    rune_act(SAY);
    eco_new(1.0f);
}
static uint32_t reading(uint32_t from, uint32_t to)
{
    uint32_t k, n = 0;
    for (k = from; k < to; k++)
        n += R.rd[k].on;
    return n;
}
static void take_down(void)                                   /* the word that will go round, played out of hearing: once, and once more over the first's end, so it has no seam */
{
    static float y[N2];
    uint32_t i, k;
    if (!T.wrote && !R.pass) {
        T.wlen = (uint32_t)(int32_t)(SN_SR * 0.66f);
        R.third = 0.0f;
        R.count = 0;
        for (k = 0; k < 3u; k++)
            R.sc[k].a = R.sc[k].b = 0.0f;
    }
    if (!R.pass && R.count < R.two.n && (float)T.wrote >= R.third) {
        k = R.count++;
        clear(&R.sc[k], sizeof R.sc[k]);
        ring_new(&R.sc[k], 2.0f + step_lg(S(), R.two.st[k]), 0.62f, 0.30f, R.two.c[k], R.two.v[k], 0.0f);
        R.third += (float)T.wlen / (float)R.two.n;
    }
    {
        float sum[N];
        for (i = 0; i < N; i++)
            sum[i] = 0.0f;
        for (k = 0; k < 3u; k++) {
            if (!ring_on(&R.sc[k]))
                continue;
            ring_run(&R.sc[k], y);
            for (i = 0; i < N; i++)
                sum[i] += (y[2u * i] + y[2u * i + 1u]) * 0.5f;
        }
        for (i = 0; i < N && T.wrote < T.wlen; i++, T.wrote++)
            word_buf[T.wrote] = (int16_t)(int32_t)fm_clampf((R.pass ? (float)word_buf[T.wrote] : 0.0f) + sum[i] * 14000.0f * (R.pass ? 1.0f - (float)T.wrote / (float)T.wlen : 1.0f), -32000.0f, 32000.0f);
    }
    if (T.wrote < T.wlen)
        return;
    T.wrote = 0;
    if (!R.pass++)
        return;
    R.pass = 0;
    weigh();
    T.from = 0.03f;
    T.till = 0.96f;
    T.lpos = T.lastlp = 0.0f;
    T.wait_word = 0;
}
static void runes(void)
{
    static float y[N2];
    const shell_t *s = S();
    uint32_t i, k;
    int32_t n = (int32_t)s->ndeg;
    float wake = fm_minf(1.0f, E.age * 0.2f), dt = DT * E.rate;
    float loop_to = 0.0f, melt_to = 0.0f, crowd_to = 0.0f, murm_to = 0.0f, bed = 0.85f;
    for (i = 0; i < N2; i++)
        es_l[i] = es_r[i] = 0.0f;
    R.at += dt;
    if (R.act == SAY) {
        bed *= fm_minf(1.0f, R.at * 0.15f);                   /* (out of nothing, slowly) */
        if (half && !reading(0, 2)) {
            R.gap -= 0.5f;
            if (R.gap <= 0.0f && R.lines >= 8u && (R.lines & 1u) == 0u) {
                rune_act(ROUND);
                R.lines = 0;
            } else if (R.gap <= 0.0f) {                       /* four lines to a verse: out, home, out, home; the second and the fourth rhyme */
                uint32_t q = R.lines++ & 3u, inst = q & 1u;
                if (q == 0u && R.lines > 4u && die(2))
                    R.line = R.old[0];                        /* a verse may begin as the last one did */
                else {
                    k = compose(&R.line, (int)(q & 1u), q == 3u ? R.rhyme : 99u);
                    if (q == 1u)
                        R.rhyme = k;
                }
                R.old[q] = R.line;
                if (R.lines % 3u == 0u && R.known < NWORD)
                    R.known++;                                /* and another word is learnt */
                read_out(inst, &R.line, inst, 2u, 0, 1.0f, (inst ? 0.95f : 1.0f) * fm_minf(1.0f, 0.30f + R.at * 0.045f) * wake, inst ? 0.55f : -0.55f, 0.0f, 1u);
                if (R.lines > 4u)                             /* later, the other one murmurs along, a little behind */
                    read_out(2u, &R.line, inst ^ 1u, inst ? 2u : 3u, inst ? -2 : 0, 1.0f, 0.30f, inst ? -0.7f : 0.7f, 2.0f, 0u);
                eco_new(q == 1u ? step_lg(s, n / 2) : q == 2u ? step_lg(s, (int32_t)die((uint32_t)n)) : 1.0f);
                R.gap = 3.0f + (float)die(4);
            }
        }
    } else if (R.act == ROUND) {
        if (tick && !R.reps && (R.gap -= 1.0f) <= 0.0f) {
            for (i = 0; i < 6u; i++) {                        /* (a few tries for one neither too short nor too long; then whatever came) */
                R.rhyme = compose(&R.line, 1, 99u);
                if (R.line.n >= 5u && beats_in(&R.line) <= 28.0f)
                    break;
            }
            R.line.len[R.line.n - 1u] = (uint8_t)(R.line.len[R.line.n - 1u] + ((4u - ((uint32_t)(int32_t)beats_in(&R.line) & 3u)) & 3u));      /* made to come out even */
            R.reps = 1;
            R.count = 0;
            eco_new(1.0f);
        }
        if (R.reps && tick) {
            uint32_t len = (uint32_t)(int32_t)beats_in(&R.line), at = R.count++;
            /* the same line at four speeds. They set out together, and are all together again every fourth time */
            if (at % len == 0u) {
                uint32_t r = at / len;
                if (r >= 12u) {
                    R.two = R.line;                           /* its last word is the one that goes round */
                    R.two.n = 0;
                    for (i = 0; i < 3u; i++) {
                        uint32_t from = R.line.n - 3u + i;
                        R.two.st[i] = R.line.st[from];
                        R.two.c[i] = R.line.c[from];
                        R.two.v[i] = R.line.v[from];
                        R.two.len[i] = 1u;
                        R.two.end[i] = i == 2u;
                        R.two.n++;
                    }
                    T.wrote = R.pass = 0;
                    T.wait_word = 1;
                    rune_act(LOOP);
                } else {
                    R.reps++;
                    if (r < 11u)
                        read_out(0u, &R.line, 0u, 2u, 0, 1.0f, 0.90f * wake, -0.35f, 0.0f, r > 1u ? 2u : 1u);
                    if (r >= 2u && r % 2u == 0u && r < 10u)
                        read_out(1u, &R.line, 1u, 2u, r > 5u ? 2 : 0, 2.0f, 0.85f, 0.6f, 0.0f, 0u);
                    if (r >= 4u && r % 4u == 0u && r < 10u)
                        read_out(2u, &R.line, 0u, 1u, 0, 4.0f, 0.80f, 0.0f, 0.0f, 0u);
                    if (r >= 5u)
                        read_out(3u, &R.line, 0u, 3u, 0, 0.5f, 0.26f, 0.85f, 0.0f, 0u);
                }
            }
            if (R.reps && R.act == ROUND && R.count % len == len / 2u && R.count / len >= 5u)
                read_out(3u, &R.line, 0u, 3u, R.count / len > 7u ? 2 : 0, 0.5f, 0.24f, -0.85f, 0.0f, 0u);
        }
    } else if (R.act == LOOP) {
        if (T.wait_word)
            take_down();
        else {
            loop_to = 0.38f;
            bed = 0.95f;
            if (half && !reading(1, 2) && R.at > 5.0f && R.at < 25.0f && (R.gap -= 0.5f) <= 0.0f) {       /* over it, now and then, a long slow line */
                (void)compose(&R.line, die(2) != 0u, R.rhyme);
                read_out(1u, &R.line, 1u, 2u, 0, 2.0f, 0.75f, 0.0f, 0.0f, 0u);
                eco_new(die(2) ? 1.0f : step_lg(s, n / 2));
                R.gap = 6.0f;
            }
            if (R.at > 32.0f) {
                static const float OCT[NMELT] = {1.0f, 1.0f, 2.0f, 2.0f};
                rune_act(MELT);
                for (k = 0; k < NMELT; k++) {
                    melt_t *m = &T.m[k];
                    int32_t st = k == 0u ? 0 : k == 1u ? n / 2 : k == 2u ? (int32_t)die((uint32_t)n) : R.two.st[2] % n;
                    m->to = SN_SR / (s->root * fm_exp2f(OCT[k] + step_lg(s, st < 0 ? st + n : st)));
                    m->from = (float)T.wlen;
                    m->at = 0.0f;
                    m->p = T.lpos / (float)T.wlen;
                    m->a = m->b = (uint32_t)(int32_t)T.lpos;
                }
                T.scan = T.from;
                T.way = 1.0f;
            }
        }
    } else if (R.act == MELT) {
        loop_to = R.at < 3.0f ? 0.30f : 0.0f;
        melt_to = R.at > 4.0f && R.at < 52.0f ? 1.0f : 0.0f;
        bed = 0.45f;
        for (k = 0; k < NMELT; k++) {
            float begin = 2.0f + 3.5f * (float)k, turn_back = 48.0f + 1.5f * (float)k;
            melt_t *m = &T.m[k];
            m->want = R.at > (float)k * 2.5f && R.at < 58.0f + (float)k ? (k == 0u ? 0.50f : 0.36f) * faded(k, 1.0f) : 0.0f;
            m->at = R.at < turn_back ? (R.at - begin) * (1.0f / 13.0f) : 1.0f - (R.at - turn_back) * (1.0f / 11.0f);
        }
        i = (uint32_t)(int32_t)(T.scan * 32.0f);
        if (R.at > 12.0f && R.at < 48.0f) {                   /* the chord has the word in it, read very slowly, and back again */
            T.scan += T.way * dt * (T.thick[i] < 0.25f ? 0.15f : 0.040f);
            if (T.scan >= T.till || T.scan <= T.from)
                T.way = T.scan >= T.till ? -1.0f : 1.0f;
            T.scan = fm_clampf(T.scan, T.from, T.till);
        } else if (R.at >= 48.0f)
            T.scan = fm_maxf(T.scan - dt * 0.11f, T.from);
        if (half && R.at > 22.0f && R.at < 44.0f && !reading(1, 2) && (R.gap -= 0.5f) <= 0.0f) {      /* and that word over it, as it was */
            read_out(1u, &R.two, 1u, 2u, (int32_t)die(3) * 2, 3.0f, 0.60f, die(2) ? 0.6f : -0.6f, 0.0f, 0u);
            R.gap = 8.0f;
        }
        murm_to = R.at > 46.0f ? 0.55f : 0.0f;
        if (R.at > 62.0f) {
            rune_act(CROWD);
            R.sync = 0.0f;
            eco_new(1.0f);
        }
    } else {                                                  /* CROWD */
        float in = fm_clampf(R.at * (1.0f / 28.0f), 0.0f, 1.0f);
        crowd_to = R.at < 36.0f ? 1.0f : 0.0f;
        murm_to = R.at < 27.0f ? 0.55f + 0.35f * in : 0.0f;
        bed = R.at < 38.0f ? 0.8f : 0.0f;
        R.sync = in;
        if (R.at < 23.0f) {
            if (half)
                for (k = 0; k < 5u; k++)
                    if (!R.rd[k].on && die(8) == 0u) {
                        static const uint32_t OCT[5] = {2, 2, 3, 3, 1};
                        R.line.n = 0;
                        add_word(&R.line, unit() < in ? R.rhyme : known_word(), (int32_t)die((uint32_t)n), 0);
                        read_out(k, &R.line, k & 1u, OCT[k], 0, k == 4u ? 2.0f : 1.0f, k > 1u ? 0.34f : 0.50f, (float)k * 0.42f - 0.84f, 0.0f, k < 2u);
                    }
        } else if (R.at < 35.0f) {                            /* in step: each time they are less apart */
            if (tick && (E.beats & 7u) == 0u && R.count < 6u && !reading(0, 5)) {
                float apart = fm_maxf(0.0f, 2.6f - (float)R.count);
                for (k = 0; k < 5u; k++) {
                    static const uint32_t OCT[5] = {2, 2, 3, 3, 1};
                    read_out(k, &R.two, k & 1u, OCT[k], 0, 2.0f, k > 1u ? 0.42f : 0.75f, (float)k * 0.42f - 0.84f, k ? (float)(int32_t)(apart * unit() * 2.0f) * 0.5f : 0.0f, k == 0u);
                }
                R.count++;
            }
        } else if (R.at > 45.0f) {                            /* and nothing, for a breath or two */
            rune_act(SAY);
            eco_new(1.0f);
        }
    }
    if (half)
        readers();
    if (R.act == LOOP && !T.wait_word) {                      /* each time round is written down again (and the picture misreads it) */
        if (T.lpos < T.lastlp)
            for (i = 0; i < 3u; i++) {
                write_down(R.two.c[i], R.two.v[i], 255u, i == 2u, 0u, 1u);
                tell(0u, s->root * fm_exp2f(2.0f + step_lg(s, R.two.st[i])), 0.4f, 0.2f);
            }
        T.lastlp = T.lpos;
    }
    T.v_loop += (loop_to - T.v_loop) * (DT / 1.5f);
    T.melt += (melt_to - T.melt) * (DT / 3.0f);
    T.v_melt = T.melt;
    T.v_crowd += (crowd_to - T.v_crowd) * (DT / 3.0f);
    T.murm += (murm_to - T.murm) * (DT / 3.0f);
    for (k = 0; k < NRING; k++) {
        ring_t *g = &R.rg[k];
        if (!ring_on(g))
            continue;
        ring_run(g, y);
        place(&g->at, y, g->side, es_l, es_r);
    }
    looping();
    melting();
    murmur();
    condense();
    R.bed += (bed * wake * faded(6u, 1.0f) - R.bed) * (DT / 1.2f);
    ecology(R.bed);
    for (i = 0; i < N; i++) {
        send_l[i] = (es_l[2u * i] + es_l[2u * i + 1u]) * 0.20f;
        send_r[i] = (es_r[2u * i] + es_r[2u * i + 1u]) * 0.20f;
    }
    for (i = 0; i < N2; i++) {
        air_l[i] = es_l[i] * wake;
        air_r[i] = es_r[i] * wake;
    }
    E.sync += (0.2f + 0.7f * (R.act == ROUND ? fm_minf(1.0f, (float)R.reps * 0.09f) : R.act == CROWD ? R.sync : 0.4f) - E.sync) * (DT / 3.0f);
}
#undef R
#endif
