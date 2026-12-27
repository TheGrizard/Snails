/* SPDX-License-Identifier: MPL-2.0 */
/* RUNES (part of snail.c): drawings, heard. (Its first version had notes that slid: "awful"; its second was patterns that interlock:
 * "predictable tropes". The owner likes the plinks. So there is nothing here but plinks and what they set ringing; no beat, no loop,
 * no pad, and nothing slides.)
 *
 * A rune is a line drawn in the air round the listener's head: across is where it is heard, from the left to the right; up is pitch;
 * and a shower of plucks runs along it as a hand would draw it, slower where it bends (Lacquaniti and Viviani's law of the hand). A
 * shell has a dozen runes, built from its own letters, and some come far more often than others. What changes is how one is drawn: in
 * a third of a second or in twenty; the height of the whole keyboard or three notes; tipped on its side, upside down, in a mirror.
 *
 *   PLUCK    a ring of 32 weights on springs pushed into the shape of a letter and let go: what is heard is its outline, still shaking
 *   STONE    a low one, struck softly
 *   STRINGS  fourteen that nobody touches. All that lasts here is them, ringing because of the rest
 *   SLIDE    a pluck may set off its neighbours, and they theirs. Mostly it dies at once. The odds are kept near the point where, now
 *            and then, it doesn't
 *
 * How it goes, in no fixed order:
 *   DUST     things dropped: each bounces, quicker and quicker, and lies still
 *   WRITE    runes, one by one or crossing
 *   KNOT     four or five set out at different moments, at different speeds, so as to arrive all together. Then almost nothing
 *   BURST    the same turned round: all from one point, slowing as they go
 *   ORBIT    one rune drawn round and round, faster, three hands at three speeds
 *   STORM    the odds tipped, for a few seconds */
#ifdef TYPES
enum { DUST, WRITE, KNOT, BURST, ORBIT, STORM, HUSH, NSCENE };
#define NRUNE 12u
#define NDRAW 6u                         /* being drawn at once */
#define PTS 40u
#define NRING 26u
#define RM 32u                           /* weights in a ring */
#define RT 64u                          /* its outline, drawn finer for playing */
#define NSTONE 5u
#define NSTR 14u
#define NODE 40u                         /* the slide's: a step of the tuning each */
#define NDROP 5u
typedef struct {
    float p[RM], u[RM], q[RM], f0[RM], f1[RM];                /* where each weight is, how fast, where it rests; and its outline, then and now */
    float a, b, da, db, amp, stiff, l, r, d[16];               /* d: its last few moments, for the ear that hears them later */
    uint32_t ph, inc, late, fresh, soft, wait, turn_;
} ring_t;
typedef struct { uint32_t ph[3], inc[3], wait; float a, da, b[3], d[3], g[3], l, r; } stone_t;
typedef struct { uint8_t n, c[3]; } rune_t;
typedef struct {
    int8_t x[PTS + 1u], y[PTS + 1u];
    uint8_t c[PTS + 1u], tj[PTS + 1u];                        /* the line, a letter to each stretch of it; and when a hand would be there, 0..255 */
    float t, secs, mid, high, pan, wide, amp0, amp1, wait;
    uint32_t on, k, m, law, last, id, again;
} draw_t;
typedef struct { float t, gap, keep, amp, pan; int32_t st; uint32_t on, c; } drop_t;
typedef struct {
    float kap[NLETTER][NJ], ang[NLETTER];
    rune_t rune[NRUNE];
    ring_t rg[NRING];
    stone_t sn[NSTONE];
    draw_t dr[NDRAW];
    drop_t dp[NDROP];
    float sa[2][NSTR], sb[2][NSTR], sk[2][NSTR], sr, sg[NSTR], si[NSTR];
    float charge[NODE], rest[NODE], due[NODE], hit[NODE];
    uint32_t scene, count, id, home, since[NSCENE];
    float at, len, gap, tip, knot_t, busy, pull;
} runes_t;
#else
#define R one.runes

static uint32_t some_rune(void) { return (uint32_t)(int32_t)(unit() * unit() * (float)NRUNE); }

/* ---- PLUCK ---- */
static void ring_new(ring_t *g, float hz, float amp, float secs, uint32_t c, float side, uint32_t wait)
{
    float x = 0.0f, y = 0.0f, a = R.ang[c], X[17], Y[17], mean = 0.0f, pw = 0.0f, A = 0.0030f * SR2, Z = secs * SR2, t0;
    uint32_t i, k;
    ear_t e = head(hz, side);
    /* along the stroke and back again another way: the letter's outline, sixteen steps out, sixteen home */
    X[0] = Y[0] = 0.0f;
    for (i = 0; i < 16u; i++) {
        k = i * NJ / 16u;
        a += R.kap[c][k] * ((float)NJ / 16.0f);
        x += sn_sin[((uint32_t)(int32_t)((a + 8.25f) * (float)SN_TAB)) & (SN_TAB - 1u)];
        y += sn_sin[((uint32_t)(int32_t)((a + 8.0f) * (float)SN_TAB)) & (SN_TAB - 1u)];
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
        g->p[i] = g->q[i] * pw;
        g->u[i] = 0.0f;
        g->q[i] *= pw * 0.45f;                                /* let go, it swings about a gentler copy of itself */
    }
    t0 = A * Z / (Z - A) * fm_logf(Z / A);
    g->a = (1.0f / A - 1.0f / Z) / (fm_expf(-t0 / Z) - fm_expf(-t0 / A));
    g->b = 0.0f;
    g->da = fm_expf(-1.0f / A);
    g->db = fm_expf(-1.0f / Z);
    g->stiff = 700.0f + 90.0f * (float)c;
    g->soft = hz > 1000.0f ? 4u : hz > 560.0f ? 2u : hz > 320.0f ? 1u : 0u;
    g->amp = amp;
    g->inc = (uint32_t)(hz * turn * 0.5f);                    /* (one pitch, from beginning to end) */
    g->ph = 0u;
    g->late = (uint32_t)(int32_t)(fm_fabsf(side) * 14.4f) | (side > 0.0f ? 16u : 0u);
    g->turn_ = 0u;
    for (i = 0; i < 16u; i++)
        g->d[i] = 0.0f;
    g->l = e.l;
    g->r = e.r;
    g->fresh = 1u;
    g->wait = wait;
}
static void outline(const float *f, float *t)                 /* thirty-two points drawn finer, through them, as a pen would */
{
    uint32_t i, k;
    for (i = 0; i < RM; i++) {
        float p0 = f[(i + RM - 1u) & (RM - 1u)], p1 = f[i], p2 = f[(i + 1u) & (RM - 1u)], p3 = f[(i + 2u) & (RM - 1u)];
        for (k = 0; k < RT / RM; k++) {
            float s = (float)k * ((float)RM / (float)RT);
            t[i * (RT / RM) + k] = p1 + 0.5f * s * (p2 - p0 + s * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 + s * (3.0f * (p1 - p2) + p3 - p0)));
        }
    }
    t[RT] = t[0];
}
static void ring_run(ring_t *g, float *L, float *O)
{
    static float t0[RT + 1u], t1[RT + 1u], y[N2 + 16u];
    uint32_t i, k, ph = g->ph, inc = g->inc, lag = g->late & 15u;
    float a = g->a, b = g->b, f[RM], d = 0.5f / (float)N2, x = g->turn_ ? 0.5f : 0.0f, gl = g->amp * g->l, gr = g->amp * g->r;
    if (!g->turn_) {
        /* the ring moves (every other block; in between, half way): each weight pulled by its two neighbours and by where it would rest */
        for (k = 0; k < 2u; k++) {
            for (i = 0; i < RM; i++) {
                uint32_t l = (i + RM - 1u) & (RM - 1u), r = (i + 1u) & (RM - 1u);
                float e = g->p[i] - g->q[i];
                f[i] = g->stiff * ((g->p[l] - g->q[l]) + (g->p[r] - g->q[r]) - 2.0f * e) - 9.0f * e + 5.5f * (g->u[l] + g->u[r] - 2.0f * g->u[i]) - 2.6f * g->u[i];
            }
            for (i = 0; i < RM; i++) {
                g->u[i] += f[i] * DT;
                g->p[i] += g->u[i] * DT;
            }
        }
        for (i = 0; i < RM; i++) {
            f[i] = g->fresh ? g->p[i] : g->f1[i];
            g->f1[i] = g->p[i];
        }
        for (i = 0; i < RM; i++)
            g->f0[i] = f[i];
        for (k = 0; k < g->soft; k++) {                       /* the higher the note, the smoother its outline: nothing past what can be heard */
            float first = g->f1[0], prev = g->f1[RM - 1u], here;
            for (i = 0; i < RM; i++) {
                here = g->f1[i];
                g->f1[i] = 0.5f * here + 0.25f * (prev + (i + 1u < RM ? g->f1[i + 1u] : first));
                prev = here;
            }
        }
        if (g->fresh)
            for (i = 0; i < RM; i++)
                g->f0[i] = g->f1[i];
        g->fresh = 0u;
    }
    g->turn_ ^= 1u;
    outline(g->f0, t0);
    outline(g->f1, t1);
    for (i = 0; i <= RT; i++)
        t1[i] -= t0[i];
    for (i = 0; i < 16u; i++)
        y[i] = g->d[i];
    for (i = 0; i < g->wait; i++)
        y[16u + i] = 0.0f;
    x += d * (float)g->wait;
    g->wait = 0u;
    for (; i < N2; i++) {
        uint32_t j = ph >> 26;
        float v = (float)(int32_t)(ph & 0x3FFFFFFu) * (1.0f / 67108864.0f), o, n;
        ph += inc;
        b = (b + a) * g->db;
        a *= g->da;
        x += d;
        o = t0[j] + t1[j] * x;
        n = t0[j + 1u] + t1[j + 1u] * x;
        y[16u + i] = (o + (n - o) * v) * b;
    }
    if (g->late & 16u)
        for (i = 0; i < N2; i++) {
            L[i] += y[16u + i - lag] * gl;
            O[i] += y[16u + i] * gr;
        }
    else
        for (i = 0; i < N2; i++) {
            L[i] += y[16u + i] * gl;
            O[i] += y[16u + i - lag] * gr;
        }
    for (i = 0; i < 16u; i++)
        g->d[i] = y[N2 + i];
    g->ph = ph;
    g->a = a < 1e-9f ? 0.0f : a;
    g->b = b;
}
static int ring_on(const ring_t *g) { return g->a > 1e-7f || g->b * g->amp > 4e-5f; }

/* ---- STONE ---- */
static void stone(float lg, float amp, uint32_t c, uint32_t wait)
{
    static const float SECOND[4] = {2.0f, 3.0f, 2.0f, 4.0f}, THIRD[5] = {2.756f, 4.0f, 5.404f, 3.0f, 6.0f};
    float hz = S()->root * fm_exp2f(lg), lo = 1e9f, secs = 1.5f + 0.9f * E.depth;
    stone_t *s = 0;
    uint32_t i;
    for (i = 0; i < NSTONE; i++)
        if (R.sn[i].b[0] + R.sn[i].a < lo) {
            lo = R.sn[i].b[0] + R.sn[i].a;
            s = &R.sn[i];
        }
    if (!s || lo * (s->l + s->r) > 0.02f)
        return;
    s->inc[0] = (uint32_t)(hz * turn);
    s->inc[1] = (uint32_t)(hz * SECOND[c & 3u] * turn);
    s->inc[2] = (uint32_t)(hz * THIRD[c % 5u] * turn);
    s->da = fm_expf(-1.0f / (0.008f * SN_SR));
    s->a = 1.0f / (0.008f * SN_SR);
    for (i = 0; i < 3u; i++) {
        s->ph[i] = 0u;
        s->b[i] = 0.0f;
        s->d[i] = fm_expf(-1.0f / (secs * (i == 0u ? 0.42f : i == 1u ? 0.16f : 0.055f) * SN_SR));
    }
    s->g[0] = 1.0f;
    s->g[1] = 0.30f;
    s->g[2] = 0.16f;
    s->l = amp * 0.92f;
    s->r = amp;
    s->wait = wait;
}
static void stones(void)
{
    uint32_t v, i, k;
    for (v = 0; v < NSTONE; v++) {
        stone_t *s = &R.sn[v];
        if (s->a < 1e-7f && s->b[0] < 2e-5f) {
            s->a = s->b[0] = 0.0f;
            continue;
        }
        i = s->wait;
        s->wait = 0u;
        s->a = s->a < 1e-9f ? 0.0f : s->a;
        s->b[2] = fm_flush(s->b[2]);
        for (; i < N; i++) {
            float x = 0.0f;
            for (k = 0; k < 3u; k++) {
                s->b[k] = (s->b[k] + s->a) * s->d[k];
                x += s->b[k] * s->g[k] * isin(s->ph[k]);
                s->ph[k] += s->inc[k];
            }
            s->a *= s->da;
            near_l[i] += x * s->l;
            near_r[i] += x * s->r;
        }
    }
}

/* ---- the strings nobody plays ---- */
static float sweet(int32_t st)                                /* how gladly this step sits with the ground: 1 the octave and the fifth .. 0.25 */
{
    static const float GOOD[6] = {0.0f, 0.584963f, 0.415037f, 0.321928f, 0.263034f, 0.736966f};
    float f = step_lg(S(), st), is = 0.25f;
    uint32_t i;
    f -= fm_floorf(f);
    for (i = 0; i < 6u; i++)
        if (fm_fabsf(f - GOOD[i]) < 0.022f || fm_fabsf(f - GOOD[i] - 1.0f) < 0.022f)
            is = i < 2u ? 1.0f : 0.72f;
    return is;
}
static void strings_born(void)
{
    uint32_t i, e;
    R.sr = fm_expf(-6.91f / (5.5f * SN_SR));                  /* five and a half seconds to nothing */
    for (i = 0; i < NSTR; i++) {
        float hz = S()->root * fm_exp2f(1.0f + step_lg(S(), (int32_t)i));
        for (e = 0; e < 2u; e++)
            R.sk[e][i] = 2.0f * fm_cosf(FM_TWO_PI * (hz + (e ? 0.11f : -0.11f) * (1.0f + 0.2f * (float)(i % 3u))) / SN_SR) * R.sr;
        R.sg[i] = sweet((int32_t)i) * fm_minf(1.0f, 300.0f / hz + 0.2f);
        R.si[i] = 0.62f * (1.0f - R.sr) * 2.0f * fm_sinf(FM_TWO_PI * hz / SN_SR);     /* (as loud whatever their pitch) */
    }
}
static void strings_ring(const float *l, const float *r)
{
    uint32_t i, e, k;
    float r2 = R.sr * R.sr;
    for (e = 0; e < 2u; e++) {
        const float *x = e ? r : l;
        float *o = e ? far_r : far_l;
        for (k = 0; k < NSTR; k++) {
            float a = R.sa[e][k], b = R.sb[e][k], c = R.sk[e][k], g = R.si[k], h = R.sg[k];
            for (i = 0; i < N; i++) {
                float y = x[i] * g + c * a - r2 * b;
                b = a;
                a = y;
                o[i] += y * h;
            }
            R.sa[e][k] = fm_flush(a);
            R.sb[e][k] = fm_flush(b);
        }
    }
}

/* ---- one plink ---- */
static int32_t top_step(void) { return 4 * (int32_t)S()->ndeg; }          /* four octaves of it: from the root's second to its sixth */
static void plink(int32_t st, float pan, float amp, float secs, uint32_t c, uint32_t wait, uint32_t who, uint32_t thread)
{
    const shell_t *s = S();
    float lg, hz, lo = 1e9f;
    ring_t *g = 0;
    uint32_t k;
    int32_t top = top_step(), node;
    if (stray(late_ * 0.7f))
        return;
    st = st < 0 ? 0 : st > top ? top : st;
    lg = 1.0f + step_lg(s, st);
    lg = astray(lg);
    lg = lg > 5.4f ? lg - 1.0f : lg;
    hz = s->root * fm_exp2f(lg);
    amp *= faded(who, 1.0f) * span(0.85f, 1.0f);
    tell(hz < 170.0f ? 2u : pan > 0.0f ? 1u : 0u, hz, amp, 0.2f);
    mark_down(pan, (float)st / (float)top * 2.0f - 1.0f, amp, c, thread);
    R.busy += 0.055f;
    /* what it does to its neighbours: a step either side, a fifth, an octave */
    node = st * (int32_t)(NODE - 1u) / top;
    R.hit[node] = fm_minf(R.hit[node] + 0.6f * amp + 0.25f, 1.0f);
    if (hz < 170.0f) {
        stone(lg, amp * 0.30f, c, wait >> 1);
        if (hz < 120.0f)
            return;
        amp *= 0.5f;
    }
    for (k = 0; k < NRING; k++) {
        float e = ring_on(&R.rg[k]) ? R.rg[k].b * R.rg[k].amp + (R.rg[k].a > 1e-4f ? 1.0f : 0.0f) + 0.0005f : 0.0f;
        if (e < lo) {
            lo = e;
            g = &R.rg[k];
        }
    }
    if (!g || lo > 0.012f)
        return;
    amp *= 0.30f * fm_minf(1.0f, 420.0f / hz + 0.42f) / fm_sqrtf(1.0f + 1.9f * R.busy);
    ring_new(g, hz, amp, fm_clampf(secs * fm_minf(1.0f, 480.0f / hz + 0.40f), 0.12f, 1.1f), c, fm_clampf(pan, -0.97f, 0.97f), wait);
}
/* ---- the slide: charge handed on ---- */
static void slide(void)
{
    static const int32_t TO[6] = {1, -1, 4, -4, 10, -10};
    uint32_t i, k;
    int wild = R.scene == STORM;
    float odds = R.tip * fm_maxf(0.0f, 1.0f - R.busy * (wild ? 0.16f : 0.7f)), dt = DT * E.rate;      /* (a crowd tires it) */
    for (i = 0; i < NODE; i++) {
        if (R.hit[i] > 0.0f) {                                /* struck: each neighbour may go, a little after */
            for (k = 0; k < 6u; k++) {
                int32_t j = (int32_t)i + TO[k] * (k > 1u ? 1 : 1 + (int32_t)die(2));
                if (j >= 0 && j < (int32_t)NODE && R.rest[j] <= 0.0f && R.due[j] <= 0.0f && unit() < odds * (k < 2u ? 0.34f : 0.16f)) {
                    R.due[j] = (wild ? 0.022f : 0.045f) + (wild ? 0.07f : 0.14f) * unit() * unit() + 0.012f * (float)k;
                    R.charge[j] = R.hit[i] * (0.80f + 0.12f * unit());
                }
            }
            R.hit[i] = 0.0f;
        }
        R.rest[i] -= dt;
        if (R.due[i] > 0.0f) {
            R.due[i] -= dt;
            if (R.due[i] <= 0.0f) {
                R.rest[i] = wild ? 0.26f : 0.16f;
                if (R.charge[i] > 0.10f)
                    plink((int32_t)i * top_step() / (int32_t)(NODE - 1u) + (int32_t)die(2), 0.95f * isin((uint32_t)(((float)i * 0.137f + E.orbit) * 65536.0f) << 16), R.charge[i] * 0.55f, 0.35f,
                          8u + (i * 5u + R.count) % 12u, die(N2), 5u, 0u);
            }
        }
    }
}
/* ---- drawing ---- */
static draw_t *draw(uint32_t w, float secs, uint32_t m, uint32_t law, float mid, float high, float pan, float wide, float a0, float a1, float wait)
{
    draw_t *g = 0;
    const rune_t *r = &R.rune[w];
    float x = 0.0f, y = 0.0f, a = R.ang[r->c[0]], fx[PTS + 1u], fy[PTS + 1u], x0 = 9e9f, x1 = -9e9f, y0 = 9e9f, y1 = -9e9f, tj[PTS + 1u], ca, sa;
    uint32_t i, n = r->n * NJ, how = die(8);
    for (i = 0; i < NDRAW; i++)
        if (!R.dr[i].on)
            g = &R.dr[i];
    if (!g)
        return 0;
    fx[0] = fy[0] = tj[0] = 0.0f;
    for (i = 0; i < n; i++) {
        float bend = R.kap[r->c[i / NJ]][i % NJ];
        a += bend;
        x += sn_sin[((uint32_t)(int32_t)((a + 32.25f) * (float)SN_TAB)) & (SN_TAB - 1u)];
        y += sn_sin[((uint32_t)(int32_t)((a + 32.0f) * (float)SN_TAB)) & (SN_TAB - 1u)];
        fx[i + 1u] = x;
        fy[i + 1u] = y;
        tj[i + 1u] = tj[i] + 0.35f + 1.9f * fm_sqrtf(fm_fabsf(bend));        /* a hand is slower round a bend */
        g->c[i] = r->c[i / NJ];
    }
    g->c[n] = r->c[r->n - 1u];
    /* turned by quarters, or in a mirror: the same rune, another thing to hear */
    ca = how & 1u ? 0.0f : how & 2u ? -1.0f : 1.0f;
    sa = how & 1u ? (how & 2u ? -1.0f : 1.0f) : 0.0f;
    for (i = 0; i <= n; i++) {
        x = fx[i] * ca - fy[i] * sa;
        y = fx[i] * sa + fy[i] * ca;
        x = how & 4u ? -x : x;
        fx[i] = x;
        fy[i] = y;
        x0 = fm_minf(x0, x); x1 = fm_maxf(x1, x);
        y0 = fm_minf(y0, y); y1 = fm_maxf(y1, y);
    }
    for (i = 0; i <= n; i++) {
        g->x[i] = (int8_t)(int32_t)(((fx[i] - x0) / fm_maxf(x1 - x0, 2.0f) * 2.0f - 1.0f) * 120.0f);
        g->y[i] = (int8_t)(int32_t)(((fy[i] - y0) / fm_maxf(y1 - y0, 2.0f) * 2.0f - 1.0f) * 120.0f);
        g->tj[i] = (uint8_t)(int32_t)(tj[i] / tj[n] * 255.0f);
    }
    g->k = 0u;
    g->m = m;
    g->t = 0.0f;
    g->secs = secs;
    g->law = law;
    g->mid = mid;
    g->high = high;
    g->pan = pan;
    g->wide = wide;
    g->amp0 = a0;
    g->amp1 = a1;
    g->wait = wait;
    g->last = 999u;
    g->id = ++R.id;
    g->again = 0u;
    g->on = n;
    return g;
}
static float when(const draw_t *g, float s)                    /* how far through its time the pen is at s of its way */
{
    float u = 1.0f - s, f;
    uint32_t j;
    if (g->law == 1u)                                          /* rushing in: the gaps shrink to nothing */
        return 1.0f - u * u;
    if (g->law == 2u)                                          /* and out */
        return s * s;
    f = s * (float)g->on;
    j = (uint32_t)(int32_t)f;
    if (j >= g->on)
        return 1.0f;
    f -= (float)(int32_t)j;
    return ((float)g->tj[j] + ((float)g->tj[j + 1u] - (float)g->tj[j]) * f) * (1.0f / 255.0f);
}
static void drawing(void)
{
    uint32_t i;
    for (i = 0; i < NDRAW; i++) {
        draw_t *g = &R.dr[i];
        float dt = DT * E.rate;
        uint32_t guard = 0;
        if (!g->on)
            continue;
        if (g->wait > 0.0f) {
            g->wait -= dt;
            continue;
        }
        while (g->k < g->m && guard++ < 4u) {
            float s = ((float)g->k + 0.5f) / (float)g->m, t = when(g, s) * g->secs, f, x, y, amp, gap;
            uint32_t j, wait;
            int32_t st;
            if (t > g->t + dt)
                break;
            f = s * (float)g->on;
            j = (uint32_t)(int32_t)f;
            f -= (float)(int32_t)j;
            x = ((float)g->x[j] + ((float)g->x[j + 1u] - (float)g->x[j]) * f) * (1.0f / 120.0f);
            y = ((float)g->y[j] + ((float)g->y[j + 1u] - (float)g->y[j]) * f) * (1.0f / 120.0f);
            wait = (uint32_t)(int32_t)(fm_clampf((t - g->t) / dt, 0.0f, 0.99f) * (float)N2);
            st = (int32_t)(g->mid + y * g->high + 100.5f) - 100;
            gap = (when(g, fm_minf(1.0f, s + 1.0f / (float)g->m)) - when(g, s)) * g->secs;
            amp = g->amp0 + (g->amp1 - g->amp0) * s;
            if ((uint32_t)st != g->last || gap > 0.09f)        /* (hurrying, it doesn't stammer) */
                plink(st, g->pan + x * g->wide, amp, 0.22f + fm_minf(gap * 1.6f, 0.75f), g->c[j], wait, i, g->id);
            g->last = (uint32_t)st;
            g->k++;
        }
        g->t += dt;
        if (g->k >= g->m) {
            if (g->again) {                                    /* round again, a shade quicker, and tipped a quarter over: never the same twice */
                for (uint32_t q = 0; q <= g->on; q++) {
                    int8_t was = g->x[q];
                    g->x[q] = (int8_t)-g->y[q];
                    g->y[q] = was;
                }
                g->again--;
                g->k = 0u;
                g->t = 0.0f;
                g->secs = fm_maxf(g->secs * 0.93f, 0.42f);
                g->id = ++R.id;
            } else
                g->on = 0u;
        }
    }
}
/* ---- dropped ---- */
static void drop(void)
{
    uint32_t i;
    for (i = 0; i < NDROP; i++)
        if (!R.dp[i].on) {
            drop_t *d = &R.dp[i];
            d->on = 1u + (die(4) == 0u);                       /* one in four falls upwards: from still to nothing, backwards */
            d->st = (int32_t)die((uint32_t)top_step());
            d->pan = span(-0.95f, 0.95f);
            d->c = 8u + die(12);
            d->keep = span(0.62f, 0.84f);
            d->gap = d->on == 1u ? span(0.45f, 1.1f) : 0.03f;
            d->amp = d->on == 1u ? span(0.6f, 1.0f) : 0.10f;
            d->t = 0.0f;
            return;
        }
}
static void dropping(void)
{
    uint32_t i;
    for (i = 0; i < NDROP; i++) {
        drop_t *d = &R.dp[i];
        if (!d->on)
            continue;
        d->t -= DT * E.rate;
        if (d->t > 0.0f)
            continue;
        plink(d->st, d->pan, d->amp, fm_minf(0.25f + d->gap, 0.9f), d->c, die(N2 / 4u), 4u, 0u);
        d->t += d->gap;
        if (d->on == 1u) {
            d->gap *= d->keep;
            d->amp *= 0.5f + 0.5f * d->keep;
            if (d->gap < 0.034f || d->amp < 0.05f)
                d->on = 0u;
        } else {
            d->gap /= d->keep;
            d->amp = fm_minf(1.0f, d->amp / (0.4f + 0.6f * d->keep));
            if (d->gap > 0.9f)
                d->on = 0u;
        }
    }
}
/* ---- how it goes ---- */
static uint32_t drawn(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NDRAW; i++)
        n += R.dr[i].on != 0u;
    return n;
}
static void scene(uint32_t s)
{
    uint32_t i, k;
    float n = (float)top_step(), all;
    R.scene = s;
    R.at = 0.0f;
    R.gap = 0.0f;
    for (i = 0; i < NSCENE; i++)
        R.since[i] = i == s ? 0u : R.since[i] < 30u ? R.since[i] + 1u : 30u;
    if (s == DUST)
        R.len = span(9.0f, 18.0f);
    else if (s == WRITE)
        R.len = span(18.0f, 34.0f);
    else if (s == STORM)
        R.len = span(6.0f, 11.0f);
    else if (s == HUSH)
        R.len = span(4.0f, 7.5f);
    else if (s == KNOT) {                                      /* the end is fixed first; each then sets out when it must */
        k = 4u + die(2);
        all = span(9.0f, 15.0f);
        R.len = R.knot_t = all;
        for (i = 0; i < k; i++) {
            float secs = all * (i ? span(0.30f, 0.85f) : 1.0f);
            (void)draw(some_rune(), secs, (uint32_t)(int32_t)(secs * span(4.0f, 7.5f)) + 8u, 1u, n * (0.30f + 0.12f * (float)i), n * span(0.14f, 0.36f),
                       ((float)i / (float)(k - 1u) * 2.0f - 1.0f) * 0.45f, span(0.35f, 0.6f), 0.22f, 0.80f, all - secs);
        }
    } else if (s == BURST) {
        k = 3u + die(3);
        R.len = 1.0f;
        for (i = 0; i < k; i++) {
            float secs = span(6.0f, 13.0f);
            R.len = fm_maxf(R.len, secs);
            (void)draw(some_rune(), secs, (uint32_t)(int32_t)(secs * span(2.6f, 5.0f)) + 8u, 2u, n * (0.32f + 0.13f * (float)i), n * span(0.16f, 0.40f),
                       0.0f, 0.95f, 0.36f, 0.42f, 0.0f);
        }
    } else {                                                   /* ORBIT: three hands on one rune, three to four to five, closing up */
        uint32_t w = some_rune(), m = 9u + die(6);
        static const float AT[3] = {1.0f, 0.75f, 0.60f};
        all = span(2.4f, 3.6f);
        R.len = 15.0f;
        for (i = 0; i < 3u; i++) {
            draw_t *g = draw(w, all * AT[i], m, 0u, n * (0.30f + 0.17f * (float)i), n * 0.13f, i == 0u ? 0.0f : i == 1u ? -0.6f : 0.6f, i ? 0.35f : 0.8f, 0.55f - 0.1f * (float)i, 0.55f - 0.1f * (float)i, (float)i * all);
            if (g)
                g->again = i == 0u ? 6u : i == 1u ? 8u : 10u;
        }
    }
}
static void ground(float amp)                                  /* a low stone or two, where the ground is */
{
    int32_t n = (int32_t)S()->ndeg;
    plink(R.home ? n / 2 : 0, 0.0f, amp, 1.0f, 8u + die(12), 0u, 6u, 0u);
}
static void runes_born(void)
{
    uint32_t i, j;
    clear(&R, sizeof R);
    turning_born(1u);
    shell_letters(S()->seed, R.kap, R.ang);
    strings_born();
    for (i = 0; i < NRUNE; i++) {                              /* the runes: a letter, or two or three in one line */
        R.rune[i].n = (uint8_t)(1u + (die(3) != 0u) + (die(4) == 0u));
        for (j = 0; j < 3u; j++)
            R.rune[i].c[j] = (uint8_t)(8u + die(12));
    }
    R.tip = 0.6f;
    scene(DUST);
}
static void runes(void)
{
    uint32_t i, k;
    int32_t top = top_step();
    float n = (float)top, dt = DT * E.rate, to = 0.40f, pull = 0.0f, l[N], r[N];
    for (i = 0; i < N2; i++)
        es_l[i] = es_r[i] = 0.0f;
    R.at += dt;
    R.gap -= dt;
    R.busy *= 1.0f - DT / 0.45f;
    if (R.scene == DUST) {
        if (R.gap <= 0.0f && R.at < R.len) {
            drop();
            R.gap = span(1.0f, 4.6f) / crowd();
        }
    } else if (R.scene == WRITE) {
        to = 0.42f;
        if (R.gap <= 0.0f && R.at < R.len && drawn() < 3u) {
            uint32_t big = die(3) == 0u;                       /* a third of them enormous, the rest quick */
            float secs = big ? span(5.0f, 11.0f) : span(0.35f, 2.2f);
            (void)draw(some_rune(), secs, big ? (uint32_t)(int32_t)(secs * span(3.2f, 6.0f)) : 7u + die(16), 0u, n * span(0.28f, 0.68f), n * (big ? span(0.25f, 0.42f) : span(0.06f, 0.24f)),
                       big ? 0.0f : span(-0.6f, 0.6f), big ? 0.95f : 0.4f, 0.60f, big ? 0.60f : 0.35f, 0.0f);
            if (die(3) == 0u)
                ground(0.75f);
            R.gap = (big ? span(1.5f, 4.0f) : span(0.6f, 2.8f)) / crowd();
        }
    } else if (R.scene == KNOT) {
        to = 0.10f;
        pull = fm_clampf(R.at / R.len, 0.0f, 1.0f);
        pull *= pull;
        if (R.at >= R.len) {                                   /* there: all of them, and the ground */
            static const int32_t CH[7] = {0, 1, 2, 3, 4, 5, 6};
            int32_t deg = (int32_t)S()->ndeg;
            ground(1.0f);
            for (i = 0; i < 7u; i++)
                if (sweet(CH[i] % deg) > 0.5f)
                    for (k = 1; k < 4u; k++)
                        plink(CH[i] % deg + (int32_t)k * deg, (float)((i * 3u + k * 2u) % 7u) * 0.3f - 0.9f, 0.62f, 1.1f, 8u + die(12), die(N2), 6u, 0u);
            for (i = 0; i < NDRAW; i++)
                R.dr[i].on = 0u;
            scene(HUSH);
        }
    } else if (R.scene == STORM) {
        to = 2.3f;
        if (R.gap <= 0.0f && R.at < R.len) {
            plink((int32_t)die((uint32_t)top), span(-0.9f, 0.9f), 0.8f, 0.5f, 8u + die(12), 0u, 5u, 0u);
            R.gap = span(0.8f, 2.6f);
        }
    } else if (R.scene == HUSH) {
        to = 0.0f;
        pull = -fm_maxf(0.0f, 1.0f - R.at * 0.4f);
    } else if (R.scene == ORBIT)
        to = 0.12f;
    R.tip += (to * (0.85f + 0.25f * E.tide) - R.tip) * (DT / 1.2f);
    R.pull += (pull - R.pull) * (DT / 0.25f);
    if (R.at > R.len + 1.0f && R.scene != KNOT && (R.scene == HUSH || !drawn() || R.at > R.len + 14.0f)) {
        /* what next: never the same again, a knot not too often and not too seldom, a burst likeliest out of the quiet after one */
        static const uint8_t ODDS[NSCENE][NSCENE] = {{0, 6, 3, 1, 2, 2, 0}, {2, 0, 5, 2, 3, 3, 0}, {0, 0, 0, 0, 0, 0, 1}, {4, 3, 1, 0, 2, 2, 0}, {3, 3, 4, 1, 0, 2, 0}, {4, 4, 2, 0, 1, 0, 0}, {4, 1, 0, 6, 1, 0, 0}};
        uint32_t sum = 0, at, o[NSCENE];
        for (i = 0; i < NSCENE; i++)                           /* (and the longer one hasn't been heard, the likelier) */
            sum += o[i] = ODDS[R.scene][i] * (1u + R.since[i] * R.since[i] / 3u);
        at = die(sum);
        for (i = 0; at >= o[i]; i++)
            at -= o[i];
        if (die(3) == 0u)
            R.home ^= 1u;
        if (i == BURST)
            ground(0.42f);
        scene(i);
    }
    R.count++;
    dropping();
    drawing();
    slide();
    for (k = 0; k < NRING; k++)
        if (ring_on(&R.rg[k]))
            ring_run(&R.rg[k], es_l, es_r);
    stones();
    for (i = 0; i < N; i++) {
        float a = (es_l[2u * i] + es_l[2u * i + 1u]) * 0.5f, b = (es_r[2u * i] + es_r[2u * i + 1u]) * 0.5f;
        send_l[i] = a * 0.34f;
        send_r[i] = b * 0.34f;
        l[i] = a + near_l[i] * 0.35f;
        r[i] = b + near_r[i] * 0.35f;
    }
    strings_ring(l, r);
    for (i = 0; i < N2; i++) {
        air_l[i] = es_l[i];
        air_r[i] = es_r[i];
    }
    E.sync += (0.2f + 0.7f * fm_fabsf(R.pull) - E.sync) * (DT / 1.0f);
}
#undef R
#endif
