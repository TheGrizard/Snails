/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the sound. Eight organs round one breath and one beat (snail.h). Everything slow is worked out once a block
 * (172 times a second) and glided through it. Every tone here lives under 3 kHz, so they are made at 11 kHz, the air at
 * 22, and both brought up to the FM-1's 44.1 at the end: a quarter of the work, none of the sound; nothing in here ever starts or stops sharply. */
#include "snail.h"
#include "fastmath.h"
#if defined(PLAT_HOST) || defined(SNAIL_TOOL) || defined(SNAIL_WEB)
#define SN_POOL
#else
#define SN_POOL __attribute__((section(".pool")))
#endif

#define N SN_BLOCK
#define FN ((float)SN_BLOCK)
#define N2 (2u * SN_BLOCK)               /* the air's block, and the way out's: twice the rate */
#define SR2 (2.0f * SN_SR)
#define DT (FN / SN_SR)                  /* a block, in seconds */
#define TURN (4294967296.0f / SN_SR)     /* Hz -> a phase step */
#define FRAC (1.0f / 8388608.0f)

float sn_sin[SN_TAB + 1u];
#ifdef SNAIL_TOOL
float sn_solo[NORG] = {1, 1, 1, 1, 1, 1, 1, 1};
float sn_skip = 1.0f;
float sn_lev;
#endif

/* ------------------------------------------------------------- the state --- */
typedef struct { uint32_t ph, inc; float l, r, dl, dr; } osc_t;           /* a wave, its two gains gliding */
typedef struct { float a, b, t, dt; } walk_t;                             /* a slow wander, -1..1 */
typedef struct { float ic1, ic2; } svf_t;
typedef struct {
    uint32_t ph, inc, ph2, inc2, wait, ll, lr, ll2, lr2;                  /* ll, lr: how late each ear hears it */
    float a, b, d, m2, l, r;                                              /* b: t e^-t, a swell with no edge */
    uint32_t far;
} pluck_t;
#define NPLUCK 12u
#define NBLOOM 3u
#define BPART 6u
typedef struct { osc_t o[BPART]; uint32_t late[BPART]; float lv[BPART], pan[BPART]; float env, slow, t, rise, fall; int on; } bloom_t;
#define NGRAIN 3u
typedef struct { float pos, rate, l, r, w, dw; uint32_t late; } grain_t;                /* late: the far ear's samples; + 32: the left's */

static SN_POOL shell_t shells[2];
static SN_POOL float fdn_buf[8640];
static SN_POOL float ap_buf[768];
#define TRAIL_N 32768u
static SN_POOL int16_t trail[TRAIL_N];

static const uint32_t LINE[8] = {593, 727, 853, 991, 1117, 1267, 1399, 1559};
static const uint32_t APL[6] = {59, 113, 167, 61, 131, 179};

enum { RUN, DISSOLVE, WIPE };
static struct {
    /* shared with the main loop */
    volatile uint32_t playing, want, cur, clean;
    volatile float v_tide, v_depth, v_sync, v_vol, v_beat, v_breath, v_secs;
    uint32_t state, wipe;
    uint32_t rng;
    float fade;                                    /* 0..1, straight; the ear gets its smooth curve */
    float gain;
    float fx;                                      /* the room and the trail: 1 in the mix .. 0 (OUTPUT CLEAN), glided */
    /* time */
    float age, depth, tide_ph, tide, breath, beat;
    uint32_t beat_ph, beat_inc, beats, breaths;
    walk_t weather[NORG], kw, fw[4], gw[SN_GROUPS], bw, tw;
    float org[NORG];
    /* swarm */
    osc_t sw[SN_GROUPS][SN_PER];
    uint32_t sref[SN_GROUPS];
    float sdet[SN_GROUPS][SN_PER], span_[SN_GROUPS][SN_PER];
    float place[SN_GROUPS], placef[SN_GROUPS], place_want[SN_GROUPS];
    float place_t;
    uint32_t turn_;
    float open_lo, open_hi, lo[SN_TAB + 1u], hi[SN_TAB + 1u];
    float sync;
    /* thread */
    osc_t th[2][2];
    osc_t twin[2][2];                              /* true binaural beats: one ear each */
    float orbit;                                   /* turns round the head */
    float th_env[2], th_lg[2];
    uint32_t th_now;
    int32_t th_step;
    /* well */
    osc_t we[2][8];
    uint32_t we_late[2][8];
    float well_p;
    /* air */
    svf_t f1[2], f2[2];
    float brown[2], airg;
    /* plucks, rings */
    pluck_t pl[NPLUCK];
    uint32_t ringn[3], footn[2];
    /* blooms */
    bloom_t bl[NBLOOM];
    uint32_t bloom_turn;
    /* trail */
    grain_t gr[NGRAIN];
    uint32_t tr_w;
    float tr_lp, tr_hp;
    /* space */
    uint32_t dpos[8], apos[6];
    float dlp[8], mod_ph, rhl, rhr;
    /* the way out */
    float hpl, hpr, hpl1, hpr1, ms, lev;
    float upl[12], upr[12], mpl[12], mpr[12];
} E;
static float near_l[N], near_r[N], far_l[N], far_r[N], tr_l[N], tr_r[N], air_l[N2], air_r[N2];

/* ------------------------------------------------------------- small things --- */
static inline uint32_t rnd(void)
{
    uint32_t x = E.rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    E.rng = x;
    return x;
}
static inline float unit(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static inline float span(float a, float b) { return a + (b - a) * unit(); }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float t) { return t * t * (3.0f - 2.0f * t); }

static float wander(walk_t *w)                    /* one step of a slow wander */
{
    w->t += w->dt;
    if (w->t >= 1.0f) {
        w->t -= 1.0f;
        w->a = w->b;
        w->b = 2.0f * unit() - 1.0f;
    }
    return mix(w->a, w->b, smooth(w->t));
}
static void wander_init(walk_t *w, float secs)
{
    w->a = 2.0f * unit() - 1.0f;
    w->b = 2.0f * unit() - 1.0f;
    w->t = unit();
    w->dt = DT / (secs * span(0.8f, 1.25f));
}

static inline float look(const float *t, uint32_t ph)
{
    uint32_t i = ph >> 23;
    float a = t[i];
    return a + (t[i + 1u] - a) * ((float)(int32_t)(ph & 0x7FFFFFu) * FRAC);
}
static inline float isin(uint32_t ph) { return look(sn_sin, ph); }
static inline float icos(uint32_t ph) { return look(sn_sin, ph + 1073741824u); }

static inline void osc_to(osc_t *o, float l, float r)       /* the gains to reach by the block's end */
{
    o->dl = (l - o->l) * (1.0f / FN);
    o->dr = (r - o->r) * (1.0f / FN);
}
static void osc_run(osc_t *o, const float *t, float *L, float *R)
{
    uint32_t i, ph = o->ph, inc = o->inc;
    float l = o->l, r = o->r, dl = o->dl, dr = o->dr;
    if (l < 1e-6f && r < 1e-6f && dl <= 1e-9f && dr <= 1e-9f) {
        o->ph = ph + inc * N;
        return;
    }
    for (i = 0; i < N; i++) {
        float s = look(t, ph);
        ph += inc;
        l += dl;
        r += dr;
        L[i] += s * l;
        R[i] += s * r;
    }
    o->ph = ph;
    o->l = l;
    o->r = r;
}

/* A head between two speakers of its own: a sound off to one side reaches the far ear later (up to two thirds of a
 * millisecond) and duller, since the head stands in the way of short waves and lets long ones round. For a pure wave
 * the lateness is a turn of its phase, so placing one costs one more look at the table. side: -1 left .. 1 right. */
typedef struct { uint32_t late_l, late_r; float l, r; } ear_t;
static ear_t head(float hz, float side)
{
    ear_t e;
    float s = fm_fabsf(side), shade = 1.0f - s * (0.12f + 0.74f * hz / (hz + 900.0f)), near_ = 1.0f + 0.22f * s;
    uint32_t late = (uint32_t)(int32_t)(fm_minf(hz * 0.00066f * s, 0.49f) * 4294967040.0f * 0.5f) * 2u;
    e.late_l = side > 0.0f ? late : 0u;
    e.late_r = side > 0.0f ? 0u : late;
    e.l = (side > 0.0f ? shade : near_) * 0.92f;
    e.r = (side > 0.0f ? near_ : shade) * 0.92f;
    return e;
}
/* as osc_run, each ear its own moment of the wave; the lateness itself glides, for a sound that moves */
static void osc_head(osc_t *o, uint32_t *was, const ear_t *e, const float *t, float *L, float *R)
{
    uint32_t i, ph = o->ph, pl, pr;
    float l = o->l, r = o->r, dl = o->dl, dr = o->dr;
    int32_t want = (int32_t)(e->late_r - e->late_l), d = (int32_t)*was, dd = want / (int32_t)(N * 8u) - d / (int32_t)(N * 8u);
    if (l < 1e-6f && r < 1e-6f && dl <= 1e-9f && dr <= 1e-9f) {
        o->ph = ph + o->inc * N;
        *was = (uint32_t)want;
        return;
    }
    for (i = 0; i < N; i++) {
        pl = d < 0 ? ph + (uint32_t)d : ph;
        pr = d > 0 ? ph - (uint32_t)d : ph;
        ph += o->inc;
        d += dd;
        l += dl;
        r += dr;
        L[i] += look(t, pl) * l;
        R[i] += look(t, pr) * r;
    }
    *was = (uint32_t)d;
    o->ph = ph;
    o->l = l;
    o->r = r;
}

void sn_tables(void)
{
    uint32_t i;
    for (i = 0; i <= SN_TAB; i++)
        sn_sin[i] = fm_sinf(FM_TWO_PI * (float)i / (float)SN_TAB);
    sn_sin[SN_TAB] = sn_sin[0];
}

static const shell_t *S(void) { return &shells[E.cur]; }

/* a step of the tuning, any octave: log2 above the root */
static float step_lg(const shell_t *s, int32_t k)
{
    int32_t n = (int32_t)s->ndeg, o = 0;
    while (k < 0) { k += n; o--; }
    while (k >= n) { k -= n; o++; }
    return s->deg[k] + (float)o;
}

/* --------------------------------------------------------------- a new life --- */
static void born(void)                            /* the shell just swapped in: everything at its beginning */
{
    const shell_t *s = S();
    uint32_t g, i, j;
    static const float PLACE[SN_GROUPS] = {0.0f, 1.0f, 1.58496250f, 2.0f, 2.0f, 2.58496250f, 3.0f};
    E.rng = s->seed ^ 0x9E3779B9u;
    if (!E.rng)
        E.rng = 7u;
    for (i = 0; i < 8u; i++)
        rnd();
    E.age = E.depth = 0.0f;
    E.tide_ph = 0.0f;
    E.tide = 0.0f;
    E.breath = 8.6f;
    E.beat = 8.0f;
    E.beat_ph = E.beats = E.breaths = 0;
    for (i = 0; i < NORG; i++) {
        wander_init(&E.weather[i], 38.0f);
        E.org[i] = 0.0f;
    }
    wander_init(&E.kw, 27.0f);
    wander_init(&E.bw, 21.0f);
    wander_init(&E.tw, 19.0f);
    for (i = 0; i < 4u; i++)
        wander_init(&E.fw[i], 9.0f);
    for (g = 0; g < SN_GROUPS; g++) {
        wander_init(&E.gw[g], 17.0f);
        E.place[g] = E.place_want[g] = PLACE[g];
        E.placef[g] = 1.0f;
        E.sref[g] = 0;
        for (i = 0; i < SN_PER; i++) {
            osc_t *o = &E.sw[g][i];
            float p = (float)i * 0.5f - 1.0f;              /* -1 .. 1 across the head */
            o->ph = rnd();
            o->l = o->r = o->dl = o->dr = 0.0f;
            E.sdet[g][i] = 2.0f * unit() - 1.0f;
            E.span_[g][i] = (g & 1u ? -p : p) * (g == 0u ? 0.25f : 0.8f);
        }
    }
    for (g = 3; g < SN_GROUPS; g++)                          /* the upper places start on the tuning */
        E.place[g] = E.place_want[g] = step_lg(s, (int32_t)(s->ndeg * (g < 5u ? 2u : 3u) + rnd() % s->ndeg) - (g == 5u ? (int32_t)s->ndeg : 0));
    E.place_t = 34.0f;
    for (i = 0; i <= SN_TAB; i++) {
        E.lo[i] = s->tab[0][i];
        E.hi[i] = s->tab[2][i];
    }
    E.open_lo = E.open_hi = 0.0f;
    E.sync = 0.0f;
    for (i = 0; i < 2u; i++) {
        E.th_env[i] = 0.0f;
        for (j = 0; j < 2u; j++) {
            E.th[i][j].ph = rnd();
            E.th[i][j].l = E.th[i][j].r = 0.0f;
        }
        for (j = 0; j < 8u; j++) {
            E.we[i][j].ph = rnd();
            E.we[i][j].l = E.we[i][j].r = 0.0f;
        }
    }
    for (i = 0; i < 2u; i++)
        for (j = 0; j < 2u; j++) {
            E.twin[i][j].ph = 0;
            E.twin[i][j].l = E.twin[i][j].r = 0.0f;
        }
    E.orbit = 0.0f;
    E.th_now = 0;
    E.th_step = (int32_t)(s->ndeg + s->ndeg / 2u);
    E.th_lg[0] = E.th_lg[1] = 2.0f + step_lg(s, E.th_step);
    E.well_p = unit();
    for (i = 0; i < NPLUCK; i++)
        E.pl[i].a = E.pl[i].b = 0.0f;
    for (i = 0; i < 3u; i++)
        E.ringn[i] = rnd() % s->ring[i];
    E.footn[0] = E.footn[1] = 0;
    for (i = 0; i < NBLOOM; i++)
        E.bl[i].on = 0;
    for (i = 0; i < NGRAIN; i++) {
        E.gr[i].w = 1.0f;                                    /* over: dealt anew at once */
        E.gr[i].dw = 0.0f;
    }
    E.airg = 0.0f;
    E.ms = 0.0f;
    E.lev = 1.0f;
}

/* the old shell's echoes gone, a slice a block while it is silent: never a long block */
static int wipe(void)
{
    uint32_t i, k = E.wipe++;
    if (k < 16u) {
        int16_t *t = trail + k * (TRAIL_N / 16u);
        for (i = 0; i < TRAIL_N / 16u; i++)
            t[i] = 0;
        return 0;
    }
    if (k < 32u) {
        float *f = fdn_buf + (k - 16u) * (8640u / 16u);
        for (i = 0; i < 8640u / 16u; i++)
            f[i] = 0.0f;
        return 0;
    }
    for (i = 0; i < 768u; i++)
        ap_buf[i] = 0.0f;
    for (i = 0; i < 8u; i++)
        E.dlp[i] = 0.0f;
    for (i = 0; i < 2u; i++) {
        E.f1[i].ic1 = E.f1[i].ic2 = E.f2[i].ic1 = E.f2[i].ic2 = E.brown[i] = 0.0f;
    }
    E.rhl = E.rhr = E.tr_lp = E.tr_hp = 0.0f;
    E.hpl = E.hpr = E.hpl1 = E.hpr1 = 0.0f;
    return 1;
}

/* ------------------------------------------------- time: the breath, the depth, the beat --- */
static uint32_t tick, tick_at, inhale;            /* this block: the beat fell (and where in it); a breath began */

static void clocks(void)
{
    const shell_t *s = S();
    float d, slow;
    uint32_t old = E.beat_ph, i;
#ifdef SNAIL_TOOL
    float dt = DT * sn_skip;
#else
    float dt = DT;
#endif
    E.age += dt;
    /* the descent: most of the way in five minutes, then long slow waves, never quite back up */
    d = 1.0f - fm_expf(-E.age * (1.0f / 170.0f));
    slow = 0.5f + 0.5f * fm_sinf(FM_TWO_PI * (E.age * (1.0f / 520.0f) - fm_floorf(E.age * (1.0f / 520.0f))) + 1.2f);
    E.depth = d * (0.84f + 0.16f * slow);
    /* the breath: from an easy resting pace to about six a minute; in for four parts, out for six */
    E.breath = mix(8.6f, s->breath_to, E.depth) * (1.0f + 0.03f * wander(&E.bw));
    E.tide_ph += E.breath * (1.0f / 60.0f) * DT;
    inhale = 0;
    if (E.tide_ph >= 1.0f) {
        E.tide_ph -= 1.0f;
        E.breaths++;
        inhale = 1;
    }
    E.tide = E.tide_ph < 0.4f ? 0.5f - 0.5f * fm_cosf(FM_PI * E.tide_ph * 2.5f)
                              : 0.5f + 0.5f * fm_cosf(FM_PI * (E.tide_ph - 0.4f) * (1.0f / 0.6f));
    E.orbit += DT * E.breath * (1.0f / 60.0f) * 0.2f * (float)s->turn;       /* once round in five breaths */
    E.orbit -= fm_floorf(E.orbit);
    /* the beat: from the slow edge of alpha down into theta */
    E.beat = mix(8.0f, s->beat_to, E.depth);
    E.beat_inc = (uint32_t)(E.beat * TURN);
    E.beat_ph += E.beat_inc * N;
    tick = E.beat_ph < old;
    if (tick) {
        E.beats++;
        tick_at = (0u - old) / E.beat_inc;
        if (tick_at >= N)
            tick_at = N - 1u;
    }
    /* each organ wakes in its turn, then comes and goes like weather */
    for (i = 0; i < NORG; i++) {
        float w = s->w[i], to, sky = wander(&E.weather[i]);
        to = E.age < s->on[i] ? 0.0f : w * (i == O_SWARM ? 1.0f + 0.15f * sky : fm_maxf(0.0f, 0.78f + 0.5f * sky));
#ifdef SNAIL_TOOL
        to *= sn_solo[i];
#endif
        E.org[i] += (to - E.org[i]) * (DT / 3.5f);
    }
}

/* ------------------------------------------------------------------ swarm --- */
/* Oscillators that hear each other. Each has its own small error of pitch and leans towards the crowd (Kuramoto's
 * model, the one used for fireflies and for neurons). Loosely coupled they drift: a wide, shifting shimmer. As the
 * depth grows they lock, and the two that sit a beat above the note make the whole drone pulse as one: the beat is
 * never switched on, it is agreed on. */
static void swarm(void)
{
    const shell_t *s = S();
    static const float LEVEL[SN_GROUPS] = {0.108f, 0.112f, 0.062f, 0.058f, 0.052f, 0.043f, 0.030f};
    static const float SWELL[SN_GROUPS] = {0.06f, 0.12f, 0.25f, 0.32f, 0.42f, 0.55f, 0.65f};
    uint32_t g, i, k;
    float couple, pin, sum = 0.0f, amp = E.org[O_SWARM], open, bdepth;
    couple = 0.35f + 5.5f * E.depth * E.depth + 1.6f * E.depth * wander(&E.kw);
    couple = fm_maxf(couple, 0.1f);
    pin = 0.9f * E.depth;
    bdepth = 0.35f + 0.5f * E.depth;
    /* the waves open as the breath comes in and close as it goes; deeper is darker */
    open = s->bright * (0.35f + 0.65f * E.tide) * (1.0f - 0.55f * E.depth) + 0.12f * wander(&E.tw);
    open = fm_clampf(open, 0.02f, 1.0f);
    {   /* (one of the two waves a block, turn about) */
        float *w = (E.turn_ ^= 1u) ? E.lo : E.hi;
        const float *a = s->tab[E.turn_ ? 0 : 2], *b = s->tab[E.turn_ ? 1 : 3];
        for (i = 0; i <= SN_TAB; i++)
            w[i] = a[i] + open * (b[i] - a[i]);
    }
    /* now and then one of the upper places leaves for a neighbour: quiet first, then moved, then back. One at a time */
    E.place_t -= DT;
    if (E.place_t <= 0.0f) {
        uint32_t base;
        g = 3u + rnd() % 4u;
        base = s->ndeg * (g < 5u ? 2u : 3u);
        E.place_want[g] = step_lg(s, (int32_t)(base + rnd() % s->ndeg) - (g == 5u ? (int32_t)s->ndeg : 0));
        E.place_t = span(22.0f, 55.0f) * (1.0f + 0.8f * E.depth);
    }
    for (g = 0; g < SN_GROUPS; g++) {
        float hz, inc, sw, lv, rs, rc;
        uint32_t iinc;
        int moving = fm_fabsf(E.place_want[g] - E.place[g]) > 1e-4f;
        E.placef[g] += ((moving ? 0.0f : 1.0f) - E.placef[g]) * (DT / 3.0f);
        if (moving && E.placef[g] < 0.02f)
            E.place[g] = E.place_want[g];
        sw = wander(&E.gw[g]);
        hz = s->root * fm_exp2f(E.place[g]);
        inc = hz * TURN;
        iinc = (uint32_t)inc;
        lv = LEVEL[g] * fm_exp2f(s->tilt * ((float)g - 2.0f) * 0.4f) * amp * E.placef[g] * (1.0f + (g ? 0.3f : 0.1f) * sw)
             * (1.0f - SWELL[g] * (1.0f - E.tide)) * (g > 3u ? 1.0f - 0.35f * E.depth : 1.0f);
        for (k = 0; k < 2u; k++) {                           /* the two crowds: on the note, a beat above */
            uint32_t a = k ? 3u : 0u, b = k ? SN_PER : 3u, ref = E.sref[g] + (k ? E.beat_ph - E.beat_inc * N : 0u);
            uint32_t rinc = iinc + (k ? E.beat_inc : 0u);
            float sn[SN_PER], cs[SN_PER], n = 1.0f / (float)(b - a);
            rs = rc = 0.0f;
            for (i = a; i < b; i++) {
                uint32_t rel = E.sw[g][i].ph - ref;
                sn[i] = isin(rel);
                cs[i] = icos(rel);
                rs += sn[i];
                rc += cs[i];
            }
            rs *= n;
            rc *= n;
            if (!k) {
                float r2 = rs * rs + rc * rc;
                sum += fm_sqrtf(r2 + 1e-9f);
                lv *= 0.80f / fm_sqrtf(0.36f + 0.64f * r2);   /* in step they add up: held as loud as when they drift */
            }
            for (i = a; i < b; i++) {
                osc_t *o = &E.sw[g][i];
                float dev = E.sdet[g][i] * s->spread * (1.0f + 0.25f * (float)g)
                            + (couple * (rs * cs[i] - rc * sn[i]) - pin * sn[i]) * (1.0f / FM_TWO_PI);
                float p = E.span_[g][i], v = lv * (k ? 1.5f * bdepth * (g ? 1.0f : 0.45f) : 1.0f);
                o->inc = rinc + (uint32_t)(int32_t)(dev * TURN);
                osc_to(o, v * (1.0f - p) * 0.62f, v * (1.0f + p) * 0.62f);
                osc_run(o, g < 4u ? E.lo : E.hi, near_l, near_r);
            }
        }
        E.sref[g] += iinc * N;
    }
    E.sync += (sum * (1.0f / (float)SN_GROUPS) - E.sync) * (DT / 0.8f);
}

/* ----------------------------------------------------------------- thread --- */
/* One line, one note a breath, walking the tuning and always wanting home. The note in one ear, the note and the beat
 * in the other: over headphones the beat is made in the head as well as in the air. */
static void thread(void)
{
    const shell_t *s = S();
    uint32_t i;
    float amp = E.org[O_THREAD] * 0.24f, vib;
    if (inhale && unit() < 0.8f) {
        int32_t home = (int32_t)(s->ndeg + s->ndeg / 2u), n = (int32_t)s->ndeg, st;
        float pull = (float)(home - E.th_step) / (float)n;       /* -1..1: the further, the stronger */
        st = unit() < 0.5f + 0.45f * pull ? 1 : -1;
        if (unit() < 0.16f)
            st *= 2;
        E.th_step += st;
        if (E.th_step < n / 2)
            E.th_step = n / 2;
        if (E.th_step > 2 * n + n / 2)
            E.th_step = 2 * n + n / 2;
        E.th_now ^= 1u;
        E.th_lg[E.th_now] = 2.0f + step_lg(s, E.th_step);
    }
    vib = 0.0022f * isin((uint32_t)(E.tide_ph * 4294967040.0f) * 3u);
    for (i = 0; i < 2u; i++) {
        float to = i == E.th_now ? 0.3f + 0.7f * E.tide : 0.0f, hz, v, bh;
        E.th_env[i] += (to - E.th_env[i]) * (DT / (to > E.th_env[i] ? 1.3f : 2.6f));
        hz = s->root * fm_exp2f(E.th_lg[i] + vib);
        v = amp * E.th_env[i] * fm_minf(1.0f, 330.0f / hz + 0.25f);
        bh = hz + E.beat;
        E.th[i][0].inc = (uint32_t)(hz * TURN);
        E.th[i][1].inc = (uint32_t)(bh * TURN);
        osc_to(&E.th[i][0], v, v * 0.12f);
        osc_to(&E.th[i][1], v * 0.12f, v);
        osc_run(&E.th[i][0], E.hi, far_l, far_r);
        osc_run(&E.th[i][1], sn_sin, far_l, far_r);
    }
}

/* ------------------------------------------------------------------- twin --- */
/* True binaural beats: one pure tone in the left ear, its twin a beat higher in the right, nothing of either in the
 * other. The pulse isn't in the sound at all: over headphones the brainstem makes it. Two pairs, the root's second and
 * third octave (below 1 kHz, where the ear still follows a wave turn by turn), the second pair the other way round.
 * They go round the reverb, which would mix the ears. On the speaker they beat in the air instead. */
static void twin(float *L, float *R)
{
    const shell_t *s = S();
    uint32_t i;
    float amp = E.org[O_SWARM] * s->twin * 0.075f * (0.55f + 0.45f * E.depth) * (0.8f + 0.2f * E.tide);
    for (i = 0; i < 2u; i++) {
        float hz = s->root * (i ? 6.0f : 4.0f), v = amp * (i ? 0.55f : 1.0f);
        E.twin[i][0].inc = (uint32_t)(hz * TURN);
        E.twin[i][1].inc = E.twin[i][0].inc + E.beat_inc;
        osc_to(&E.twin[i][0], i ? 0.0f : v, i ? v : 0.0f);
        osc_to(&E.twin[i][1], i ? v : 0.0f, i ? 0.0f : v);
        osc_run(&E.twin[i][0], sn_sin, L, R);
        osc_run(&E.twin[i][1], sn_sin, L, R);
    }
}

/* ------------------------------------------------------------------- well --- */
/* The endless stair: octaves of one note under a fixed hump of loudness, all sinking; as one fades out at the bottom
 * another has faded in at the top. Sliding, it makes people feel they fall, and many dislike it (docs/SCIENCE.md): so
 * here it rests on each step of the tuning, moves between them in a breath or two, and stays quiet. */
static float rested(const shell_t *s, float p)            /* 0..1 of an octave, held near the tuning's steps */
{
    uint32_t i;
    float a = 0.0f, b = 1.0f, t, u;
    for (i = 0; i < s->ndeg; i++) {
        if (s->deg[i] <= p)
            a = s->deg[i];
        else {
            b = s->deg[i];
            break;
        }
    }
    t = (p - a) / fm_maxf(b - a, 1e-4f);
    u = smooth(smooth(smooth(t)));
    return a + (b - a) * mix(t, u, s->well_rest);
}
static void well(void)
{
    const shell_t *s = S();
    uint32_t i, j;
    float amp = E.org[O_WELL] * 0.145f, p, q;
    E.well_p -= s->well_rate * DT * (1.0f - 0.35f * E.depth);
    if (E.well_p < 0.0f) {                                /* an octave down: each note takes the one's above it */
        E.well_p += 1.0f;
        for (i = 0; i < 2u; i++) {
            osc_t last = E.we[i][0];
            uint32_t ll = E.we_late[i][0];
            for (j = 0; j < 7u; j++) {
                E.we[i][j] = E.we[i][j + 1u];
                E.we_late[i][j] = E.we_late[i][j + 1u];
            }
            E.we[i][7] = last;
            E.we_late[i][7] = ll;
        }
    }
    p = rested(s, E.well_p);
    for (i = 0; i < 2u; i++) {
        q = p + (i ? 0.58496250f : 0.0f);
        for (j = 0; j < 8u; j++) {
            float lg = (float)j - 1.0f + q, x = (lg - 2.7f - 0.35f * E.tide + 0.5f * E.depth) * (1.0f / 1.25f), v, hz;
            osc_t *o = &E.we[i][j];
            v = amp * fm_expf(-x * x) * (i ? 0.55f : 1.0f);
            if (lg > 6.6f || lg < 0.0f)
                v = 0.0f;
            hz = s->root * fm_exp2f(lg);
            o->inc = (uint32_t)(hz * TURN);
            {   /* a coil round the head: each octave a third of a turn further on, all turning together */
                ear_t e = head(hz, 0.9f * isin((uint32_t)((E.orbit + (lg + (float)i * 1.5f) * 0.333f) * 65536.0f) << 16));
                osc_to(o, v * e.l, v * e.r);
                osc_head(o, &E.we_late[i][j], &e, sn_sin, far_l, far_r);
            }
        }
    }
}

/* -------------------------------------------------------------------- air --- */
typedef struct { float a1, a2, a3, k; } svfc_t;
static svfc_t svf_set(float hz, float q)
{
    svfc_t c;
    float g = fm_tanf(FM_PI * hz / SR2);
    c.k = 1.0f / q;
    c.a1 = 1.0f / (1.0f + g * (g + c.k));
    c.a2 = g * c.a1;
    c.a3 = g * c.a2;
    return c;
}
static inline float svf_bp(svf_t *f, const svfc_t *c, float x)
{
    float v3 = x - f->ic2, v1 = c->a1 * f->ic1 + c->a2 * v3, v2 = f->ic2 + c->a2 * f->ic1 + c->a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    return v1 * c->k;
}
/* Noise through two moving resonances, as a mouth has: it leans towards vowels without reaching one, and the ear at
 * the edge of sleep does the rest. Kept at the edge of hearing (the owner, v0.3). It rises as you should breathe in and falls as you should breathe out. */
static void air(void)
{
    uint32_t c, i;
    float amp = 0.50f * E.org[O_AIR] * (0.40f + 0.60f * E.tide * E.tide), a = wander(&E.fw[0]), b = wander(&E.fw[1]), w, dg;
    float hiss = 0.055f * (1.0f - 0.5f * E.depth), sea = 0.30f;
    dg = (amp - E.airg) * (0.5f / FN);
    for (i = 0; i < N2; i++)
        air_l[i] = air_r[i] = 0.0f;
    if (amp < 1e-5f && E.airg < 1e-5f)
        return;
    for (c = 0; c < 2u; c++) {
        float *L = c ? air_r : air_l, *F = c ? far_r : far_l, turn_ = 1.0f + (c ? 0.28f : -0.28f) * isin((uint32_t)(E.orbit * 65536.0f) << 16), g = E.airg, br = E.brown[c], lift = 0.75f + 0.5f * E.tide, side = c ? 1.06f : 0.95f;
        svfc_t c1 = svf_set((430.0f + 200.0f * a) * lift * side, 5.0f);
        svfc_t c2 = svf_set((1450.0f + 700.0f * b) * lift * (2.0f - side), 6.5f);
        svf_t f1 = E.f1[c], f2 = E.f2[c];
        uint32_t r = E.rng;
        for (i = 0; i < N2; i++) {
            float x;
            r = r * 1664525u + 1013904223u;
            x = (float)(int32_t)r * (1.0f / 2147483648.0f);
            g += dg;
            br += (x - br) * 0.045f;
            w = br * sea + svf_bp(&f1, &c1, x) * 0.24f + svf_bp(&f2, &c2, x) * 0.12f + (x - br) * hiss * 0.16f;
            L[i] = w * g * turn_;
        }
        for (i = 0; i < N; i++)                              /* and into the room and the trail, at their rate */
            F[i] += (L[2u * i] + L[2u * i + 1u]) * 0.5f;
        E.rng = r ? r : 1u;
        E.f1[c] = f1;
        E.f2[c] = f2;
        E.brown[c] = br;
    }
    E.airg = amp;
}

/* ---------------------------------------------------------- foot and drops --- */
static void pluck(float hz, float amp, float tau, float m2, float r2, float pan, uint32_t wait, uint32_t far)
{
    uint32_t i, best = 0;
    float lo = 1e9f;
    pluck_t *p;
    for (i = 0; i < NPLUCK; i++) {
        float e = E.pl[i].b * (1.0f - E.pl[i].d) + E.pl[i].a;
        if (e < lo) {
            lo = e;
            best = i;
        }
    }
    p = &E.pl[best];
    if (p->b * (1.0f - p->d) * 2.72f * (p->l + p->r) > 0.004f)
        return;                                              /* all still sounding: this one is let go, not cut in */
    p->ph = p->ph2 = 0;
    p->inc = (uint32_t)(hz * TURN);
    p->inc2 = (uint32_t)(hz * r2 * TURN);
    p->wait = wait;
    p->d = fm_expf(-1.0f / (tau * SN_SR));
    p->a = 2.71828f / (tau * SN_SR);
    p->b = 0.0f;
    p->m2 = m2;
    {
        ear_t e = head(hz, pan), e2 = head(hz * r2, pan);
        p->l = amp * e.l * 0.75f;
        p->r = amp * e.r * 0.75f;
        p->ll = e.late_l;
        p->lr = e.late_r;
        p->ll2 = e2.late_l;
        p->lr2 = e2.late_r;
    }
    p->far = far;
}
static void plucks(void)
{
    uint32_t v, i;
    for (v = 0; v < NPLUCK; v++) {
        pluck_t *p = &E.pl[v];
        float *L = p->far ? far_l : near_l, *R = p->far ? far_r : near_r, a = p->a, b = p->b, d = p->d;
        uint32_t ph = p->ph, ph2 = p->ph2;
        if (a < 1e-9f && b < 1e-5f) {
            p->a = p->b = 0.0f;
            continue;
        }
        i = p->wait;
        p->wait = 0;
        if (!p->far)                                         /* the foot: too low for the ears to part it */
            for (; i < N; i++) {
                float x;
                b = (b + a) * d;
                a *= d;
                x = b * (isin(ph) + p->m2 * isin(ph2));
                ph += p->inc;
                ph2 += p->inc2;
                L[i] += x * p->l;
                R[i] += x * p->r;
            }
        for (; i < N; i++) {
            b = (b + a) * d;
            a *= d;
            ph += p->inc;
            ph2 += p->inc2;
            L[i] += b * p->l * (isin(ph - p->ll) + p->m2 * isin(ph2 - p->ll2));
            R[i] += b * p->r * (isin(ph - p->lr) + p->m2 * isin(ph2 - p->lr2));
        }
        p->a = a;
        p->b = b;
        p->ph = ph;
        p->ph2 = ph2;
    }
}
/* The foot: the drum's work (four to five soft pulses a second, on and on) done by something that isn't a drum: a low
 * wave let in and out without an edge, leaning on two counts at once. It falls where the drone's own beat swells.
 * The mantra: three rings of drops, each one pitch for minutes, their lengths primes. */
static void beats(void)
{
    const shell_t *s = S();
    uint32_t i;
    float f = E.org[O_STEP], dr = E.org[O_DROPS];
    if (!tick)
        return;
    if (f > 0.004f) {
        float lean = 0.42f, up = (E.beats & 1u) ? 0.62f : 1.0f, hz = s->root * 2.0f;
        int a = 0, b = 0;
        if (++E.footn[0] >= s->foot[0]) { E.footn[0] = 0; a = 1; }
        if (++E.footn[1] >= s->foot[1]) { E.footn[1] = 0; b = 1; }
        lean += a ? 0.3f : 0.0f;
        lean += b ? 0.22f : 0.0f;
        up = mix(up, 1.0f, E.depth * 0.7f);                   /* fast at first, so every other one is lighter */
        pluck(b ? hz * 1.5f : hz, f * lean * up * 1.05f * span(0.9f, 1.05f), b ? 0.026f : 0.021f, 0.22f, 2.0f,
              ((E.beats & 1u) ? 0.22f : -0.22f), tick_at, 0);
    }
    for (i = 0; i < 3u; i++) {
        if (++E.ringn[i] < s->ring[i])
            continue;
        E.ringn[i] = 0;
        if (unit() < 0.012f)                                  /* a ring changes its note once in many turns */
            ((shell_t *)s)->ring_deg[i] = rnd() % s->ndeg + (i == 2u ? s->ndeg : 0u);
        if (dr > 0.004f && unit() < 0.93f) {
            float hz = s->root * fm_exp2f(3.0f + step_lg(s, (int32_t)s->ring_deg[i]) - (i == 0u ? 1.0f : 0.0f));
            pluck(hz, dr * 0.62f * span(0.7f, 1.0f) * fm_minf(1.0f, 420.0f / hz + 0.2f), span(0.13f, 0.24f) * (1.0f + 0.7f * E.depth),
                  0.16f, i == 1u ? 2.756f : 2.0f, 0.95f * isin((uint32_t)((E.orbit * 3.0f + (float)i * 0.3333f) * 65536.0f) << 16), tick_at, 1);
        }
    }
}

/* ----------------------------------------------------------------- blooms --- */
static void blooms(void)
{
    const shell_t *s = S();
    uint32_t i, j;
    float amp = E.org[O_BLOOM], pulse = icos(E.beat_ph);
    if (inhale && amp > 0.02f && unit() < 0.42f) {
        bloom_t *b = &E.bl[E.bloom_turn];
        if (!b->on) {
            float base = 2.0f + step_lg(s, (int32_t)(rnd() % (s->ndeg * 2u)));
            E.bloom_turn = (E.bloom_turn + 1u) % NBLOOM;
            b->on = 1;
            b->env = b->slow = b->t = 0.0f;
            b->rise = span(1.6f, 4.2f);
            b->fall = span(5.0f, 11.0f);
            for (j = 0; j < BPART; j++) {
                static const float LADDER[BPART] = {0.0f, 1.0f, 1.58496250f, 2.0f, 2.32192809f, 2.80735492f};
                float hz = s->root * fm_exp2f(base + (s->gold ? 0.69424191f * (float)j : LADDER[j]));   /* x 1.618 each, or 1 2 3 4 5 7 */
                while (hz > 3200.0f)
                    hz *= 0.5f;
                b->o[j].ph = rnd();
                b->o[j].inc = (uint32_t)(hz * TURN);
                b->o[j].l = b->o[j].r = 0.0f;
                b->late[j] = 0;
                b->lv[j] = span(0.5f, 1.0f) / (1.0f + 0.75f * (float)j) * fm_minf(1.0f, 450.0f / hz + 0.12f);
                b->pan[j] = 4.0f + 0.12f * (float)j + 0.04f * unit();   /* a small arc of the circle */
            }
        }
    }
    for (i = 0; i < NBLOOM; i++) {
        bloom_t *b = &E.bl[i];
        float to, v;
        if (!b->on)
            continue;
        b->t += DT;
        to = b->t < b->rise ? 1.0f : 0.0f;
        b->slow += (to - b->slow) * (DT / (b->t < b->rise ? b->rise * 0.4f : b->fall * 0.4f));
        b->env += (b->slow - b->env) * (DT / 0.5f);
        for (j = 0; j < BPART; j++) {
            float die = 1.0f / (1.0f + b->t * 0.05f * (float)j);       /* the high parts go first */
            v = amp * 0.34f * b->env * b->lv[j] * die * (1.0f + 0.22f * ((j & 1u) ? pulse : -pulse));
            {
                float hz = (float)b->o[j].inc * (1.0f / TURN);
                ear_t e = head(hz, isin((uint32_t)((b->pan[j] + E.orbit * ((i & 1u) ? -2.0f : 2.0f)) * 65536.0f + 0.5f) << 16));
                osc_to(&b->o[j], v * e.l, v * e.r);
                osc_head(&b->o[j], &b->late[j], &e, sn_sin, far_l, far_r);
            }
        }
        if (b->t > b->rise && b->env < 0.0004f)
            b->on = 0;
    }
}

/* ------------------------------------------------------------------ trail --- */
/* Three seconds of memory, read by three heads that never agree on which way time runs. */
static float fx_step(void)                        /* what E.fx moves by a sample, this block (space() ends it) */
{
    float d = (E.clean ? 0.0f : 1.0f) - E.fx, m = DT / 0.8f;
    return fm_clampf(d, -m, m) * (1.0f / FN);
}
static void trail_run(void)
{
    static const float RATE[6] = {-1.0f, 0.5f, 1.0f, -0.5f, 2.0f, 0.5f};
    uint32_t g, i, w = E.tr_w;
    float fx = E.fx, dfx = fx_step(), amp = E.org[O_TRAIL] * 0.8f, fb = 0.34f + 0.3f * E.org[O_TRAIL], lp = E.tr_lp, hp = E.tr_hp;
    for (i = 0; i < N; i++)
        tr_l[i] = tr_r[i] = 0.0f;
    for (g = 0; g < NGRAIN; g++) {
        grain_t *q = &E.gr[g];
        float pos = q->pos;
        for (i = 0; i < N; i++) {
            uint32_t k;
            float a, b, x, e;
            if (q->w >= 1.0f) {                              /* its window has closed: another moment, another speed */
                float len = span(0.7f, 1.5f) * SN_SR * (E.age < 6.0f ? 0.5f : 1.0f), lo = 320.0f, hi = (float)TRAIL_N - 350.0f, back;
                q->rate = RATE[rnd() % 6u];
                if (q->rate > 1.0f)
                    lo += (q->rate - 1.0f) * len;
                else
                    hi -= (1.0f - q->rate) * len;
                back = span(lo, fm_maxf(lo + 1.0f, hi));
                pos = (float)(int32_t)((w + i) & (TRAIL_N - 1u)) - back;
                if (pos < 0.0f)
                    pos += (float)TRAIL_N;
                q->w = 0.0f;
                q->dw = 1.0f / len;
                e = span(-0.85f, 0.85f);
                x = q->rate > 1.0f ? 0.35f : 1.0f;
                q->l = (e > 0.0f ? 1.0f - 0.45f * e : 1.0f) * 0.7f * x;
                q->r = (e < 0.0f ? 1.0f + 0.45f * e : 1.0f) * 0.7f * x;
                q->late = (uint32_t)(int32_t)(fm_fabsf(e) * 7.4f) + (e > 0.0f ? 32u : 0u);
            }
            k = (uint32_t)(int32_t)pos;
            a = (float)trail[k & (TRAIL_N - 1u)];
            b = (float)trail[(k + 1u) & (TRAIL_N - 1u)];
            x = (a + (b - a) * (pos - (float)(int32_t)k)) * (1.0f / 14000.0f);
            e = 4.0f * q->w * (1.0f - q->w);
            x *= e * e;                                      /* no edge: flat at both ends */
            {   /* (the far ear's moment, whole samples back along the tape: under 0.7 ms) */
                float y = (float)trail[(k - (q->late & 31u)) & (TRAIL_N - 1u)] * (1.0f / 14000.0f) * e * e;
                tr_l[i] += (q->late & 32u ? y : x) * q->l;
                tr_r[i] += (q->late & 32u ? x : y) * q->r;
            }
            q->w += q->dw;
            pos += q->rate;
            if (pos >= (float)TRAIL_N)
                pos -= (float)TRAIL_N;
            else if (pos < 0.0f)
                pos += (float)TRAIL_N;
        }
        q->pos = pos;
    }
    for (i = 0; i < N; i++) {
        float x = (far_l[i] + far_r[i]) * 0.5f + (tr_l[i] + tr_r[i]) * fb * 0.5f + near_l[i] * 0.05f;
        lp += (x - lp) * 0.80f;
        hp += (lp - hp) * 0.06f;
        x = fm_clampf(lp - hp, -1.2f, 1.2f);
        x = x - x * x * x * 0.15f;
        trail[w] = (int16_t)(int32_t)(x * 14000.0f);
        w = (w + 1u) & (TRAIL_N - 1u);
    }
    E.tr_w = w;
    E.tr_lp = lp;
    E.tr_hp = hp;
    for (i = 0; i < N; i++) {
        fx += dfx;
        far_l[i] += tr_l[i] * amp * fx;
        far_r[i] += tr_r[i] * amp * fx;
    }
}

/* ------------------------------------------------------------------ space --- */
/* A room of eight mirrors, no walls you could find: long, dark, two of the mirrors slowly moving. */
static void allpass(uint32_t k, float *b, float *x)          /* a block at a time through one short mirror */
{
    uint32_t p = E.apos[k], i, len = APL[k];
    for (i = 0; i < N; i++) {
        float y = b[p], v = x[i] + 0.6f * y;
        b[p] = v;
        x[i] = y - 0.6f * v;
        if (++p >= len)
            p = 0u;
    }
    E.apos[k] = p;
}
static void space(float *L, float *R)
{
    const shell_t *s = S();
    static float in[2][N], y[8][N], sum[N];
    float g, c = 0.86f - 0.42f * s->damp - 0.14f * E.depth, rt = s->space * (0.75f + 0.45f * E.depth);
    float wet = 0.36f + 0.16f * E.depth, dry = 0.62f - 0.12f * E.depth, hl = E.rhl, hr = E.rhr;
    float *b = ap_buf, fx = E.fx, dfx = fx_step();
    uint32_t i, k;
    for (i = 0; i < N; i++) {
        float l = near_l[i] * 0.10f + far_l[i] * 0.42f, r = near_r[i] * 0.10f + far_r[i] * 0.42f;
        hl += (l - hl) * 0.07f;                              /* no low end into the room: no mud */
        hr += (r - hr) * 0.07f;
        in[0][i] = (l - hl) * 0.5f;
        in[1][i] = (r - hr) * 0.5f;
        sum[i] = 0.0f;
    }
    E.rhl = hl;
    E.rhr = hr;
    for (k = 0; k < 6u; k++) {
        allpass(k, b, in[k / 3u]);
        b += APL[k];
    }
    E.mod_ph += 0.11f * DT;
    if (E.mod_ph >= 1.0f)
        E.mod_ph -= 1.0f;
    /* every line is longer than a block: all of it read, then mixed, then written, a line at a time */
    b = fdn_buf;
    for (k = 0; k < 8u; k++) {
        uint32_t len = LINE[k], p = E.dpos[k];
        float lp = E.dlp[k], *o = y[k];
        g = fm_exp2f(-9.96578f * (float)len / (SN_SR * rt));       /* 60 dB in rt seconds */
        if (k == 1u || k == 6u) {                            /* the moving mirrors */
            float m = 4.0f + 3.0f * (k == 1u ? fm_sinf(FM_TWO_PI * E.mod_ph) : fm_cosf(FM_TWO_PI * E.mod_ph)), f;
            uint32_t mi = (uint32_t)(int32_t)m, q = p + mi;
            f = m - (float)(int32_t)mi;
            if (q >= len)
                q -= len;
            for (i = 0; i < N; i++) {
                float a = b[q], v;
                if (++q >= len)
                    q = 0u;
                v = a + (b[q] - a) * f;
                lp += (v - lp) * c;
                o[i] = lp * g;
                sum[i] += o[i];
            }
        } else
            for (i = 0; i < N; i++) {
                lp += (b[p] - lp) * c;
                if (++p >= len)
                    p = 0u;
                o[i] = lp * g;
                sum[i] += o[i];
            }
        E.dlp[k] = lp;
        b += len + 16u;
    }
    b = fdn_buf;
    for (k = 0; k < 8u; k++) {
        uint32_t len = LINE[k], p = E.dpos[k];
        const float *x = in[k & 1u], *o = y[k];
        float sg = (k & 2u) ? -1.0f : 1.0f;
        for (i = 0; i < N; i++) {
            b[p] = o[i] - sum[i] * 0.25f + x[i] * sg;
            if (++p >= len)
                p = 0u;
        }
        E.dpos[k] = p;
        b += len + 16u;
    }
    for (i = 0; i < N; i++) {
        float ol = y[0][i] - y[2][i] + y[4][i] - y[6][i] + 0.35f * (y[1][i] - y[5][i]);
        float or_ = y[1][i] - y[3][i] + y[5][i] - y[7][i] + 0.35f * (y[2][i] - y[4][i]);
        float w, d;
        fx += dfx;                                           /* (without the room, the far organs come a little nearer) */
        w = wet * fx;
        d = dry + (0.85f - dry) * (1.0f - fx);
        L[i] = near_l[i] + far_l[i] * d + ol * w;
        R[i] = near_r[i] + far_r[i] * d + or_ * w;
    }
    E.fx = fm_clampf(fx, 0.0f, 1.0f);
}

/* ---------------------------------------------------------------- the way out --- */
static inline float soft(float x)                        /* never past 0.95, and bends long before it gets there */
{
    x = fm_clampf(x, -1.5f, 1.5f);
    return (x - x * x * x * (4.0f / 27.0f)) * 0.95f;
}
#define TARGET 0.135f                                    /* the level the leveller leans to: about -17 dB */
static float slow_l[N], slow_r[N], outl[N2], outr[N2];
static void up(const float *in, uint32_t n, float *hist, float *out);

static void block(void)
{
    uint32_t i;
    float ms = 0.0f, want, l0, dl;
    for (i = 0; i < N; i++)
        near_l[i] = near_r[i] = far_l[i] = far_r[i] = 0.0f;
    clocks();
    swarm();
    thread();
    well();
    air();
    beats();
    plucks();
    blooms();
    trail_run();
    /* (the air went into the room at the slow rate; the dry of it goes round, below, with all its breath) */
    space(slow_l, slow_r);
    twin(slow_l, slow_r);
    up(slow_l, N, E.mpl, outl);
    up(slow_r, N, E.mpr, outr);
    for (i = 0; i < N2; i++) {                           /* below 28 Hz there is only cone movement */
        float x = outl[i] + air_l[i] * 0.45f, y = outr[i] + air_r[i] * 0.45f;
        E.hpl += (x - E.hpl) * 0.008f;
        E.hpr += (y - E.hpr) * 0.008f;
        x -= E.hpl;
        y -= E.hpr;
        ms += x * x + y * y;
        outl[i] = x;
        outr[i] = y;
    }
    ms *= 0.25f / FN;
    E.ms += (ms - E.ms) * (DT / (E.age < 12.0f ? 2.0f : 7.0f));    /* slower than a breath: the breath stays */
    want = TARGET / fm_sqrtf(E.ms + 1e-5f);
    want = fm_clampf(want, 0.45f, 1.9f);
    l0 = E.lev;
#ifdef SNAIL_TOOL
    sn_lev = E.lev;
#endif
    E.lev += (want - E.lev) * (DT / 5.0f);
    dl = (E.lev - l0) * (0.5f / FN);
    for (i = 0; i < N2; i++) {
        l0 += dl;
        outl[i] = soft(outl[i] * l0);
        outr[i] = soft(outr[i] * l0);
    }
}

/* half-band, 2x: every other sample is the engine's own, late; the ones between are made from twelve */
static const float HB[6] = {0.624812f, -0.178455f, 0.077611f, -0.032923f, 0.011577f, -0.002621f};
static void up(const float *in, uint32_t n, float *hist, float *out)
{
    static float h[12u + N2];
    uint32_t i;
    for (i = 0; i < 12u; i++)
        h[i] = hist[i];
    for (i = 0; i < n; i++)
        h[12u + i] = in[i];
    for (i = 0; i < n; i++) {
        const float *c = h + i + 6u;
        out[2u * i] = c[0];
        out[2u * i + 1u] = HB[0] * (c[0] + c[1]) + HB[1] * (c[-1] + c[2]) + HB[2] * (c[-2] + c[3])
                         + HB[3] * (c[-3] + c[4]) + HB[4] * (c[-4] + c[5]) + HB[5] * (c[-5] + c[6]);
    }
    for (i = 0; i < 12u; i++)
        hist[i] = h[n + i];
}

/* ------------------------------------------------------------------- outside --- */
void snail_init(uint32_t seed)
{
    sn_tables();
    E.cur = 0;
    shell_grow(&shells[0], seed);
    E.state = WIPE;
    E.wipe = 0;
    E.fade = 0.0f;
    E.gain = 0.0f;
    E.fx = 1.0f;
    E.playing = 0;
    E.want = 0;
    born();
}
void snail_play(int on) { E.playing = on != 0; }
void snail_clean(int on) { E.clean = on != 0; }
void snail_carry(float k) { E.gain *= k; }
int snail_playing(void) { return (int)E.playing; }
int snail_asleep(void) { return !E.playing && E.v_vol <= 0.0f; }
int snail_new(uint32_t seed)
{
    if (E.want)
        return 0;
    shell_grow(&shells[E.cur ^ 1u], seed);
    __asm__ volatile("" ::: "memory");
    E.want = 1;
    return 1;
}
uint32_t snail_seed(void) { return shells[E.want ? E.cur ^ 1u : E.cur].seed; }
const char *snail_name(void) { return shells[E.want ? E.cur ^ 1u : E.cur].name; }
void snail_panic(void)
{
    E.playing = 0;
    E.fade = 0.0f;
}
void snail_view(view_t *v)
{
    v->tide = E.v_tide;
    v->depth = E.v_depth;
    v->sync = E.v_sync;
    v->vol = E.v_vol;
    v->beat = E.v_beat;
    v->breath = E.v_breath;
    v->secs = E.v_secs;
    v->shell = &shells[E.cur];
}

static uint32_t put(float *hz, float *amp, uint32_t n, uint32_t max, const osc_t *o)
{
    float a = o->l + o->r;
    if (n < max && a > 0.0004f) {
        hz[n] = (float)o->inc * (1.0f / TURN);
        amp[n++] = a;
    }
    return n;
}
uint32_t snail_partials(float *hz, float *amp, uint32_t max)
{
    uint32_t i, j, n = 0;
    for (i = 0; i < SN_GROUPS; i++)
        for (j = 0; j < SN_PER; j += 2u)
            n = put(hz, amp, n, max, &E.sw[i][j]);
    for (i = 0; i < 2u; i++) {
        n = put(hz, amp, n, max, &E.th[i][0]);
        for (j = 0; j < 8u; j++)
            n = put(hz, amp, n, max, &E.we[i][j]);
    }
    for (i = 0; i < NBLOOM; i++)
        for (j = 0; j < BPART; j++)
            n = put(hz, amp, n, max, &E.bl[i].o[j]);
    for (i = 0; i < NPLUCK && n < max; i++)
        if (E.pl[i].far && E.pl[i].b > 0.0f) {
            hz[n] = (float)E.pl[i].inc * (1.0f / TURN);
            amp[n++] = E.pl[i].b * (E.pl[i].l + E.pl[i].r);
        }
    return n;
}

void snail_render(int32_t *lr, uint32_t n, float gain)
{
    static float ul[2u * N2], ur[2u * N2];
    uint32_t i;
    float f0, f1, df, g, step;
    (void)n;
    if (E.state == RUN && E.want)
        E.state = DISSOLVE;
    /* where the fade is going: in over four seconds, out over three (stopped) or two and a half (a new shell) */
    step = E.state == RUN && E.playing ? DT / 4.0f : E.state == DISSOLVE ? -DT / 2.4f : -DT / 3.0f;
    f0 = smooth(E.fade);
    E.fade = fm_clampf(E.fade + step, 0.0f, 1.0f);
    f1 = smooth(E.fade);
    if (E.fade <= 0.0f && f0 <= 0.0f) {                   /* silent: asleep, or between two shells */
        if (E.state == DISSOLVE) {
            E.cur ^= 1u;
            __asm__ volatile("" ::: "memory");
            E.want = 0;
            E.wipe = 0;
            E.state = WIPE;
        } else if (E.state == WIPE && wipe()) {
            born();
            E.state = RUN;
        }
        for (i = 0; i < 4u * N2; i++)
            lr[i] = 0;
        for (i = 0; i < 12u; i++)
            E.upl[i] = E.upr[i] = E.mpl[i] = E.mpr[i] = 0.0f;
        E.v_vol = 0.0f;
        E.v_tide = E.tide;
        E.v_depth = E.depth;
        E.v_secs = E.age;
        E.gain = gain;
        return;
    }
    block();
    up(outl, N2, E.upl, ul);
    up(outr, N2, E.upr, ur);
    df = (f1 - f0) * (1.0f / (4.0f * FN));
    g = E.gain;
    for (i = 0; i < 2u * N2; i++) {
        float k;
        f0 += df;
        g += (gain - g) * 0.004f;                         /* MASTER turned: no step */
        k = f0 * g;
        lr[2u * i] = (int32_t)(ul[i] * k);
        lr[2u * i + 1u] = (int32_t)(ur[i] * k);
    }
    E.gain = g;
    E.v_vol = f1;
    E.v_tide = E.tide;
    E.v_depth = E.depth;
    E.v_sync = E.sync;
    E.v_beat = E.beat;
    E.v_breath = E.breath;
    E.v_secs = E.age;
}
