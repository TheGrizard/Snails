/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the sound. Eight organs round one breath and one beat (snail.h). Everything slow is worked out once a block
 * (172 times a second) and glided through it. Every tone here lives under 3 kHz, so they are made at 11 kHz, the air at
 * 22, and both brought up to the FM-1's 44.1 at the end: a quarter of the work, none of the sound; nothing in here ever starts or stops sharply. */
/* a function by itself. (Everything that is only called from one place ends up in one place; past 128 KB the FM-1's compiler can't jump across it, and gives up) */
#define OWN_FN __attribute__((noinline))
#ifdef __clang__                                  /* and one that is only wanted once in a while: small rather than quick (at -O2 the program was 2 KB short of all the room there is) */
#define COLD_FN __attribute__((noinline, minsize))
#else
#define COLD_FN __attribute__((noinline))
#endif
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
/* DRIFT, 0..1, and what it does this block (drift_step): the pitch step bent, each section's fade, the crowd, the sides */
static float drift, turn = TURN, fades[8], crowd_ = 1.0f, late_;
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
typedef struct {                                                          /* a bead: one small sound of the inverse */
    uint32_t ph[2], inc[2], late[2], phm, incm, wait, far;                /* each ear its own wave, a little apart in pitch */
    int32_t rise;
    float a, b, da, db, g[2], idx, lv;
} bead_t;
#define NBEAD 14u
typedef struct { osc_t o[3]; uint32_t late[3]; float t, dt, hz, from, gap; int on; } pass_t;
typedef struct { float pos, rate, w, dw; } headt_t;                       /* a playing head on the tape */
#define NTAP 4u
typedef struct { float pos, rate, l, r, w, dw; uint32_t late; } grain_t;                /* late: the far ear's samples; + 32: the left's */

static SN_POOL shell_t shells[2];
static SN_POOL float fdn_buf[8640];
static SN_POOL float ap_buf[768];
#define TRAIL_N 32768u
static SN_POOL int16_t trail[TRAIL_N];
#define VAST_N 12960u
static SN_POOL float vast_buf[VAST_N];               /* (whole numbers lost a little each time round: the tail died in a third of its time) */

static const uint32_t LINE[8] = {593, 727, 853, 991, 1117, 1267, 1399, 1559};
static const uint32_t VAST[4] = {2311, 2909, 3527, 4201};
static const uint32_t APL[6] = {59, 113, 167, 61, 131, 179};

enum { RUN, DISSOLVE, WIPE, SWAP };
static struct {
    /* shared with the main loop */
    volatile uint32_t playing, want, cur, clean, sound, fxw[NFX], driftw;
    volatile int32_t speedw;
    volatile uint32_t bpmw;                        /* SPEED as beats a minute; 0: as the shell was grown */
    uint32_t br_from, br_n, br_in;                 /* then a breath is so many beats, of which so many are in: from this pulse on. br_n 0: it isn't */
    volatile float f_hz;                           /* the clock followed: beats a second (0: none), and where in its beat it was */
    volatile uint32_t f_ph, f_new;
    volatile uint32_t v_clk, v_cinc;               /* the beat as a clock, 6 to the beat, 16.16: where the last block ended; a ms of it */
    float rate, tempo, easy, slip;                       /* SPEED: how fast things change, how fast the pulse goes; DRIFT's leaning on it */
    uint32_t rng2, f_at, hushed;
    walk_t dw[14];
    float side[2];
    uint32_t mode;                                 /* the shell's own, taken up with it */
    float fxk[NFX];                                /* the effects, gliding to where the knobs are */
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
    /* the inverse */
    struct {
        bead_t bd[NBEAD];
        pass_t ps[2];
        int8_t pat[2][13];
        uint32_t len[2], pos[2], style, n, deg, rasp, rasp_ear, heart, clack;
        float ratio[2], idx[2], tail[2], chap, mut, bub, rasp_t, rasp_dt;
        walk_t mw, bw, sw;
    } I;
    /* the tape's heads: four taps, two heads each, one always fading in as the other fades out */
    headt_t hd[NTAP][2];
    float tlp[NTAP], wow1, wow2;
    /* the vast */
    uint32_t vpos[4];
    float vlp[4], vh[2], vmod;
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
    w->t += w->dt * E.rate;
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

/* DRIFT: things come and go more, wander further to the sides, thin out and crowd together, lean out of tune and out of
 * time. At 0 none of this is there at all (and it has dice of its own, so that a shell at 0 is the same shell) */
enum { DW_BEND = 8, DW_BEND2, DW_CROWD, DW_TIME, DW_SIDE };
static void drift_born(void)
{
    static const float SECS[14] = {17, 23, 13, 19, 29, 15, 21, 25, 7, 5, 11, 9, 12, 16};
    uint32_t i, keep = E.rng;
    E.rng = E.rng2 = keep ^ 0x3C6EF372u ? keep ^ 0x3C6EF372u : 5u;
    for (i = 0; i < 14u; i++)
        wander_init(&E.dw[i], SECS[i]);
    E.rng2 = E.rng;
    E.rng = keep;
    E.side[0] = E.side[1] = 0.0f;
}
static float drift_step(void)                     /* returns the second bend, for the voices over the bed */
{
    uint32_t i, keep = E.rng;
    float w[14], to = (float)E.driftw * 0.01f, sp = E.bpmw ? fm_clampf(0.5f * fm_log2f((float)E.bpmw * (1.0f / 68.0f)), -0.5f, 0.5f) : (float)E.speedw * 0.01f;
    drift += (to - drift) * (DT / 0.8f);
    if (drift < 0.002f && to <= 0.0f)
        drift = 0.0f;
    E.rate += (fm_exp2f(4.0f * sp) - E.rate) * (DT / 0.6f);       /* a quarter .. four times */
    E.tempo += (fm_exp2f(2.0f * sp) - E.tempo) * (DT / 1.5f);     /* half .. twice */
    if (!E.speedw && !E.bpmw && fm_fabsf(E.rate - 1.0f) < 0.002f && fm_fabsf(E.tempo - 1.0f) < 0.002f)
        E.rate = E.tempo = 1.0f;
    E.easy = 1.0f / fm_sqrtf(fm_maxf(E.rate, 0.5f));
    E.rng = E.rng2;
    for (i = 0; i < 14u; i++)
        w[i] = wander(&E.dw[i]);
    E.rng2 = E.rng;
    E.rng = keep;
    for (i = 0; i < 8u; i++)                      /* a slow fade for each, down to almost nothing and up past where it was */
        fades[i] = 1.0f + drift * (fm_clampf(0.62f + 1.25f * w[i], 0.03f, 1.45f) - 1.0f);
    crowd_ = fm_exp2f(2.4f * drift * w[DW_CROWD]);
    late_ = drift * fm_clampf(0.18f - 0.55f * w[DW_CROWD], 0.0f, 0.75f);
    E.slip = fm_exp2f(0.55f * drift * drift * w[DW_TIME]);
    E.side[0] = 0.62f * drift * w[DW_SIDE];
    E.side[1] = 0.95f * drift * w[DW_SIDE + 1];
    turn = TURN * (1.0f + 0.022f * drift * drift * w[DW_BEND]);
    return TURN * (1.0f + 0.034f * drift * drift * w[DW_BEND2]);
}
static inline float faded(uint32_t i, float x) { return x * fades[i & 7u]; }
static inline float crowd(void) { return crowd_; }
static inline int stray(float p) { return drift > 0.0f && unit() < p; }      /* DRIFT's dice: at 0 never even thrown */
static float astray(float lg) { return stray(0.30f * drift) ? lg + (unit() < 0.5f ? 1.0f : -1.0f) : lg; }

/* Where each note fell, for the picture (the maze goes that way) */
#define NMARKED 32u
static mark_t marked[NMARKED];
static uint32_t marked_w, marked_r, bursts, clangs;
static void mark_down(float x, float y)
{
    mark_t *m = &marked[marked_w % NMARKED];
    if (marked_w - marked_r >= NMARKED)
        return;
    m->x = (int8_t)(int32_t)(fm_clampf(x, -1.0f, 1.0f) * 126.0f);
    m->y = (int8_t)(int32_t)(fm_clampf(y, -1.0f, 1.0f) * 126.0f);
    __asm__ volatile("" ::: "memory");
    marked_w++;
}
int snail_mark(mark_t *m)
{
    if (marked_r == marked_w)
        return 0;
    *m = marked[marked_r % NMARKED];
    __asm__ volatile("" ::: "memory");
    marked_r++;
    return 1;
}
/* What is heard, for the picture that draws its wave */
static SN_POOL int8_t scope[2][512];
static uint32_t scope_w;
COLD_FN void snail_wave(int8_t *l, int8_t *r)
{
    uint32_t i, at = scope_w;
    for (i = 0; i < 512u; i++) {
        l[i] = scope[0][(at + i) & 511u];
        r[i] = scope[1][(at + i) & 511u];
    }
}
/* What is played, told to whoever wants it as notes (MIDI, the app's): the audio puts them in, the audio takes them out */
#define NNOTE 32u
static void grid_note(float x, float y);
static note_t notes[NNOTE];
static uint32_t note_w, note_r;
static COLD_FN void tell(uint32_t ch, float hz, float vel, float secs)               /* secs 0: let go of it */
{
    note_t *n = &notes[note_w % NNOTE];
    int32_t k = (int32_t)(12.0f * fm_log2f(hz * (1.0f / 440.0f)) + 69.5f);
    if (k < 0 || k > 127)
        return;
    if (secs > 0.0f && E.mode != SOUND_RUNES)
        {
        const float x = 0.9f * sn_sin[((uint32_t)k * 197u + note_w * 16u) & (SN_TAB - 1u)], y = ((float)k - 60.0f) * (1.0f / 32.0f);
        mark_down(x, y);
        if (E.mode != SOUND_ADDER)
            grid_note(x, y);
    }
    if (note_w - note_r >= NNOTE)
        return;
    n->ch = (uint8_t)ch;
    n->note = (uint8_t)k;
    n->vel = secs > 0.0f ? (uint8_t)(int32_t)fm_clampf(18.0f + 100.0f * vel, 1.0f, 127.0f) : 0u;
    n->blocks = (uint16_t)(int32_t)fm_clampf(secs * (1.0f / DT), 1.0f, 65000.0f);
    note_w++;
}
static void hush(void)                            /* let go of everything */
{
    note_t *n = &notes[note_w % NNOTE];
    if (note_w - note_r >= NNOTE)
        note_r = note_w - NNOTE + 1u;
    n->ch = 255u;
    note_w++;
}
int snail_note(note_t *n)
{
    if (note_r == note_w)
        return 0;
    *n = notes[note_r++ % NNOTE];
    return 1;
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
static OWN_FN void osc_head(osc_t *o, uint32_t *was, const ear_t *e, const float *t, float *L, float *R)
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

static void eden_tables(void);
COLD_FN void sn_tables(void)
{
    uint32_t i;
    for (i = 0; i <= SN_TAB; i++)
        sn_sin[i] = fm_sinf(FM_TWO_PI * (float)i / (float)SN_TAB);
    sn_sin[SN_TAB] = sn_sin[0];
    eden_tables();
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

#include "grid.h"
COLD_FN void snail_grid(grid_t *g, float *way)
{
    typedef uint32_t __attribute__((may_alias)) four;
    uint32_t was, i;
    do {                                          /* (the audio may turn them while they are being taken) */
        was = TT.pulse;
        *way = grid_way();
        __asm__ volatile("" ::: "memory");
        for (i = 0; i < sizeof TT / 4u; i++)
            ((four *)(void *)g)[i] = ((const four *)(const void *)&TT)[i];
        __asm__ volatile("" ::: "memory");
    } while (was != TT.pulse);
}

/* --------------------------------------------------------------- a new life --- */
static void inverse_born(void);
static COLD_FN void eden_born(void);
static COLD_FN void babel_born(void);
static COLD_FN void runes_born(void);
static COLD_FN void liminal_born(void);
static COLD_FN void fathom_born(void);
static COLD_FN void stratus_born(void);
static COLD_FN void adder_born(void);
static COLD_FN void night_born(void);
static COLD_FN void hollow_born(void);
static void lift_begin(void);
static COLD_FN void surf_born(void);
static COLD_FN void paper_born(void);
static COLD_FN void scenes_born(void);
static float send_l[N], send_r[N];
static uint8_t becoming;                                 /* (me.born: it is another shell while it still sounds) */
static COLD_FN void born(void)                            /* the shell just swapped in: everything at its beginning */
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
    E.br_n = 0u;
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
    for (i = 0; i < NTAP; i++) {
        E.hd[i][0].w = 1.0f;
        E.hd[i][1].w = 0.5f;
        E.hd[i][0].dw = E.hd[i][1].dw = 0.0f;
        E.hd[i][0].pos = E.hd[i][1].pos = 0.0f;
        E.hd[i][0].rate = E.hd[i][1].rate = 1.0f;
    }
    for (i = 0; i < N; i++)                                 /* (DRONE and INVERSE don't write to these: the last block of the sound before went round and round in the reverb) */
        send_l[i] = send_r[i] = 0.0f;
    if (!becoming || !TT.len)                                /* (where it became another while it sounded, the tiles go on: they were all swept away at once, and somebody may be looking) */
        grid_born(s->seed);
    inverse_born();
    drift_born();
    if (E.mode == SOUND_EDEN)
        eden_born();
    if (E.mode == SOUND_BABEL)
        babel_born();
    if (E.mode == SOUND_RUNES)
        runes_born();
    if (E.mode == SOUND_LIMINAL)
        liminal_born();
    if (E.mode == SOUND_FATHOM)
        fathom_born();
    if (E.mode == SOUND_STRATUS)
        stratus_born();
    if (E.mode == SOUND_ADDER)
        adder_born();
    if (E.mode == SOUND_NIGHT)
        night_born();
    if (E.mode == SOUND_HOLLOW)
        hollow_born();
    if (E.mode == SOUND_LIFT)
        lift_begin();
    if (E.mode == SOUND_SHORE)
        surf_born();
    if (E.mode == SOUND_BOOK)
        paper_born();
    if (E.mode >= SOUND_RUSH)
        scenes_born();
    hush();
    E.ms = E.mode == SOUND_EDEN ? 0.022f : E.mode == SOUND_LIMINAL ? 0.008f : E.mode == SOUND_FATHOM ? 0.014f : E.mode == SOUND_STRATUS || E.mode == SOUND_SHORE ? 0.012f : E.mode == SOUND_ADDER ? 0.014f : E.mode == SOUND_NIGHT || E.mode == SOUND_HOLLOW || E.mode == SOUND_LIFT || E.mode >= SOUND_BOOK ? 0.008f : 0.0f;                 /* (an orchestra may be quiet: it is not turned up for it) */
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
    if (k < 40u) {
        float *t = vast_buf + (k - 32u) * (VAST_N / 8u);
        for (i = 0; i < VAST_N / 8u; i++)
            t[i] = 0.0f;
        return 0;
    }
    for (i = 0; i < 768u; i++)
        ap_buf[i] = 0.0f;
    for (i = 0; i < 4u; i++)
        E.vlp[i] = E.tlp[i] = 0.0f;
    E.vh[0] = E.vh[1] = 0.0f;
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
static uint32_t tick, half, tick_at, inhale;      /* this block: the beat fell (and where in it), or the half of one; a breath began */

static void breath_beats(float bpm)                         /* how many beats the next breath is: about 8.6 breaths a minute to begin with, about 6 in the end, whatever the tempo; two in five of them in */
{
    uint32_t n = (uint32_t)(int32_t)(bpm / mix(8.6f, S()->breath_to, E.depth) + 0.5f);
    E.br_n = n < 4u ? 4u : n;
    E.br_in = (uint32_t)(int32_t)((float)E.br_n * 0.4f + 0.5f);
}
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
    E.breath = mix(8.6f, s->breath_to, E.depth) * (1.0f + 0.03f * wander(&E.bw)) * E.tempo;
    if (E.bpmw || E.f_hz > 0.0f) {                           /* beats that somebody counts: then the breath is counted in them, and both turns of it fall on one */
        const float bpm = fm_maxf(E.beat * 15.0f, 20.0f);
        float at, step;
        if (!E.br_n) {
            breath_beats(bpm);
            E.br_from = ((E.beats - (uint32_t)(int32_t)(E.tide_ph * 4.0f * (float)E.br_n)) + 2u) & ~3u;
        }
        E.breath = bpm / (float)E.br_n;
        step = E.breath * (1.0f / 60.0f) * DT;
        at = ((float)(int32_t)(E.beats - E.br_from) + (float)(E.beat_ph >> 8) * (1.0f / 16777216.0f)) / (4.0f * (float)E.br_n) - E.tide_ph;
        at -= fm_floorf(at + 0.5f);
        E.tide_ph += step + fm_clampf(at * 0.03f, -0.6f * step, 0.6f * step);
    } else {
        E.br_n = 0u;
        E.tide_ph += E.breath * (1.0f / 60.0f) * DT;
    }
    inhale = 0;
    if (E.tide_ph >= 1.0f) {
        E.tide_ph -= 1.0f;
        E.breaths++;
        inhale = 1;
        if (E.br_n) {
            E.br_from += 4u * E.br_n;
            breath_beats(fm_maxf(E.beat * 15.0f, 20.0f));
        }
    }
    if (E.br_n) {
        float in_ = (float)E.br_in / (float)E.br_n;
        E.tide = E.tide_ph < in_ ? 0.5f - 0.5f * fm_cosf(FM_PI * E.tide_ph / in_) : 0.5f + 0.5f * fm_cosf(FM_PI * (E.tide_ph - in_) / (1.0f - in_));
    } else
    E.tide = E.tide_ph < 0.4f ? 0.5f - 0.5f * fm_cosf(FM_PI * E.tide_ph * 2.5f)
                              : 0.5f + 0.5f * fm_cosf(FM_PI * (E.tide_ph - 0.4f) * (1.0f / 0.6f));
    E.orbit += DT * E.breath * (1.0f / 60.0f) * 0.2f * (float)s->turn;       /* once round in five breaths */
    E.orbit -= fm_floorf(E.orbit);
    /* the beat: from the slow edge of alpha down into theta */
    if (E.f_new) {                                           /* a clock is followed: its beat, and its place in it */
        E.f_new = 0;
        E.f_at = E.f_ph;
    }
    if (E.f_hz > 0.0f) {
        float hz = E.f_hz;
        int32_t off;
        E.beat += (hz - E.beat) * (DT / 0.25f);
        E.beat_inc = (uint32_t)(E.beat * TURN);
        E.f_at += (uint32_t)(hz * TURN) * N;
        off = (int32_t)(E.f_at - E.beat_ph - E.beat_inc * N) / (int32_t)(N * 24u);      /* caught up with, never jumped to */
        E.beat_inc += (uint32_t)fm_clampf((float)off, -0.25f * (float)E.beat_inc, 0.25f * (float)E.beat_inc);
    } else if (E.bpmw) {                                     /* four pulses to a beat, and nothing leans on it */
        float hz = (float)E.bpmw * (1.0f / 15.0f);
        E.beat += (hz - E.beat) * (DT / 0.5f);
        if (fm_fabsf(E.beat - hz) < 0.002f)
            E.beat = hz;
        E.f_at = 1u;                                         /* (when it is let go of, that is gentle too) */
        E.beat_inc = (uint32_t)(E.beat * TURN);
    } else {
        float hz = mix(8.0f, s->beat_to, E.depth) * E.tempo * E.slip;
        if (E.tempo == 1.0f && E.slip == 1.0f && !E.f_at)
            E.beat = hz;
        else {
            E.beat += (hz - E.beat) * (DT / 0.5f);           /* (and let go of gently) */
            if (fm_fabsf(E.beat - hz) < 0.001f)
                E.f_at = 0;
        }
        E.beat_inc = (uint32_t)(E.beat * TURN);
    }
    E.beat_ph += E.beat_inc * N;
    tick = E.beat_ph < old;
    half = tick || (old < 0x80000000u && E.beat_ph >= 0x80000000u);
    E.v_clk = (E.beats + (tick ? 1u : 0u)) * 393216u + (E.beat_ph >> 16) * 6u;
    E.v_cinc = (uint32_t)(E.beat * 393.216f);
    if (tick) {
        E.beats++;
        grid_pulse();
        tick_at = (0u - old) / E.beat_inc;
        if (tick_at >= N)
            tick_at = N - 1u;
    }
    /* each organ wakes in its turn, then comes and goes like weather */
    for (i = 0; i < NORG; i++) {
        float w = s->w[i], to, sky = wander(&E.weather[i]);
        to = E.age < s->on[i] ? 0.0f : w * (i == O_SWARM ? 1.0f + 0.15f * sky : fm_maxf(0.0f, 0.78f + 0.5f * sky));
        to = faded(i, to);
        if (E.mode != SOUND_DRONE)                        /* no drone: only the trail, behind what the inverse plays, or Eden */
            to = i == O_TRAIL && E.mode != SOUND_RUNES && E.mode != SOUND_LIMINAL && E.mode < SOUND_FATHOM ? 0.26f + 0.34f * w : 0.0f;       /* (RUNES has none: slowed down and backwards, it moans) */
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
    E.place_t -= DT * E.rate;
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
        inc = hz * turn;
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
                o->inc = rinc + (uint32_t)(int32_t)(dev * turn);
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
        if (amp > 0.01f)
            tell(2u, s->root * fm_exp2f(E.th_lg[E.th_now]), 0.0f, 0.0f);
        E.th_now ^= 1u;
        E.th_lg[E.th_now] = 2.0f + step_lg(s, E.th_step);
        if (amp > 0.01f)
            tell(2u, s->root * fm_exp2f(E.th_lg[E.th_now]), amp * 2.0f, 60.0f);
    }
    vib = 0.0022f * isin((uint32_t)(E.tide_ph * 4294967040.0f) * 3u);
    for (i = 0; i < 2u; i++) {
        float to = i == E.th_now ? 0.3f + 0.7f * E.tide : 0.0f, hz, v, bh;
        E.th_env[i] += (to - E.th_env[i]) * (DT / (to > E.th_env[i] ? 1.3f : 2.6f));
        hz = s->root * fm_exp2f(E.th_lg[i] + vib);
        v = amp * E.th_env[i] * fm_minf(1.0f, 330.0f / hz + 0.25f);
        bh = hz + E.beat;
        E.th[i][0].inc = (uint32_t)(hz * turn);
        E.th[i][1].inc = (uint32_t)(bh * turn);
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
static void twin(float *L, float *R, float left)
{
    const shell_t *s = S();
    uint32_t i;
    float amp = E.org[O_SWARM] * left * s->twin * 0.075f * (0.55f + 0.45f * E.depth) * (0.8f + 0.2f * E.tide);
    for (i = 0; i < 2u; i++) {
        float hz = s->root * (i ? 6.0f : 4.0f), v = amp * (i ? 0.55f : 1.0f);
        E.twin[i][0].inc = (uint32_t)(hz * turn);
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
            o->inc = (uint32_t)(hz * turn);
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
static COLD_FN void pluck(float hz, float amp, float tau, float m2, float r2, float pan, uint32_t wait, uint32_t far)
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
    p->inc = (uint32_t)(hz * turn);
    p->inc2 = (uint32_t)(hz * r2 * turn);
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
        p->a = fm_flush(a);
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
        if (stray(late_))
            f = 0.0f;
        else
            tell(0u, b ? hz * 1.5f : hz, f * lean * up, 0.12f);
        pluck(b ? hz * 1.5f : hz, f * lean * up * 1.05f * span(0.9f, 1.05f), b ? 0.026f : 0.021f, 0.22f, 2.0f,
              ((E.beats & 1u) ? 0.22f : -0.22f), tick_at, 0);
    }
    for (i = 0; i < 3u; i++) {
        if (++E.ringn[i] < s->ring[i])
            continue;
        E.ringn[i] = 0;
        if (unit() < 0.012f)                                  /* a ring changes its note once in many turns */
            ((shell_t *)s)->ring_deg[i] = rnd() % s->ndeg + (i == 2u ? s->ndeg : 0u);
        if (dr > 0.004f && unit() < 0.93f && !stray(late_)) {
            float hz = s->root * fm_exp2f(3.0f + step_lg(s, (int32_t)s->ring_deg[i]) - (i == 0u ? 1.0f : 0.0f));
            if (drift > 0.0f)
                hz = s->root * fm_exp2f(astray(fm_log2f(hz / s->root)));
            tell(1u, hz, dr * 0.6f, 0.4f);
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
    if (inhale && amp > 0.02f && unit() < 0.42f * crowd()) {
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
                b->o[j].inc = (uint32_t)(hz * turn);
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

/* ---------------------------------------------------------------- the inverse --- */
/* A drone fills time and leaves out events. This is the other half: events, and the time between them, and nothing held.
 * Each ear is given something of its own, a different line in a different voice; neither is a tune. The pulse (the
 * beat, as in the drone) and the melody are only there once the brain has put its two halves together. */
static void bead(float hz, float amp, float ta, float tb, float ratio, float idx, float side, float leak, float split, uint32_t wait, float rise)
{
    bead_t *v = 0;
    float lo = 1e9f, t0, A = ta * SN_SR, B = tb * SN_SR, top, l, r;
    uint32_t i, late;
    for (i = 0; i < NBEAD; i++) {
        float e = E.I.bd[i].b * E.I.bd[i].lv + (E.I.bd[i].a > 1e-6f ? 1.0f : 0.0f);
        if (e < lo) {
            lo = e;
            v = &E.I.bd[i];
        }
    }
    if (lo > 0.02f || !v)
        return;                                              /* all still sounding: let go, not cut in */
    t0 = A * B / (B - A) * fm_logf(B / A);                   /* where it swells to its height, and how high: then it is 1 */
    top = (fm_expf(-t0 / B) - fm_expf(-t0 / A)) / (1.0f / A - 1.0f / B);
    v->a = 1.0f / top;
    v->b = 0.0f;
    v->da = fm_expf(-1.0f / A);
    v->db = fm_expf(-1.0f / B);
    v->ph[0] = v->ph[1] = v->phm = 0;
    v->inc[0] = (uint32_t)((hz - split * 0.5f) * turn);
    v->inc[1] = (uint32_t)((hz + split * 0.5f) * turn);
    v->incm = (uint32_t)(hz * ratio * turn);
    v->rise = (int32_t)(rise * hz * turn / B);
    v->idx = idx;
    v->wait = wait;
    if (leak >= 0.0f) {                                      /* at one ear, and only just at the other */
        l = side < 0.0f ? 1.0f : leak;
        r = side < 0.0f ? leak : 1.0f;
        late = (uint32_t)(int32_t)(fm_minf(hz * 0.00066f, 0.49f) * 4294967040.0f * 0.5f) * 2u;
        v->late[0] = side < 0.0f ? 0u : late;
        v->late[1] = side < 0.0f ? late : 0u;
    } else {                                                 /* somewhere round the head */
        ear_t e = head(hz, side);
        l = e.l;
        r = e.r;
        v->late[0] = e.late_l;
        v->late[1] = e.late_r;
    }
    v->g[0] = amp * l;
    v->g[1] = amp * r;
    v->lv = amp;
}
static void beads(void)
{
    uint32_t v, i;
    for (v = 0; v < NBEAD; v++) {
        bead_t *p = &E.I.bd[v];
        uint32_t p0 = p->ph[0], p1 = p->ph[1], pm = p->phm, i0 = p->inc[0], i1 = p->inc[1], im = p->incm, l0 = p->late[0], l1 = p->late[1];
        float a = p->a, b = p->b, da = p->da, db = p->db, g0 = p->g[0], g1 = p->g[1], idx = p->idx * 4.0e9f;
        if (a < 1e-7f && b < 2e-5f) {
            p->a = p->b = 0.0f;
            continue;
        }
        i = p->wait;
        p->wait = 0;
        for (; i < N; i++) {
            uint32_t m;
            b = (b + a) * db;
            a *= da;
            m = (uint32_t)(int32_t)(fm_clampf(isin(pm) * b * idx * 0.5f, -2.0e9f, 2.0e9f));
            near_l[i] += b * g0 * isin(p0 + m - l0);
            near_r[i] += b * g1 * isin(p1 + m - l1);
            p0 += i0;
            p1 += i1;
            pm += im;
            i0 += (uint32_t)p->rise;
            i1 += (uint32_t)p->rise;
        }
        p->a = fm_flush(a);
        p->b = b;
        p->ph[0] = p0; p->ph[1] = p1; p->phm = pm;
        p->inc[0] = i0; p->inc[1] = i1;
    }
}
static COLD_FN void inverse_deal(void)                    /* a chapter: how the two ears share it, and in what voices */
{
    static const float RATIO[7] = {1.0f, 2.0f, 0.5f, 3.0f, 1.41421f, 2.756f, 1.5f};
    static const uint32_t LEN[6] = {5, 7, 8, 9, 11, 13};
    const shell_t *s = S();
    uint32_t e, i, was = E.I.style;
    do
        E.I.style = rnd() >> 8 & 3u;
    while (E.I.style == was);
    for (e = 0; e < 2u; e++) {
        do
            E.I.len[e] = LEN[(rnd() >> 8) % 6u];
        while (e && E.I.len[1] == E.I.len[0]);
        E.I.pos[e] = 0;
        for (i = 0; i < 13u; i++)
            E.I.pat[e][i] = (int8_t)(unit() < 0.40f ? -1 : (int32_t)((rnd() >> 8) % (s->ndeg + 2u)));
        E.I.pat[e][0] = (int8_t)(e ? s->ndeg / 2u : 0u);
        E.I.ratio[e] = RATIO[(rnd() >> 8) % 7u];
        E.I.idx[e] = span(0.03f, 0.22f);
        E.I.tail[e] = span(0.10f, 0.34f);
    }
    if (E.I.ratio[0] == E.I.ratio[1])
        E.I.ratio[1] = E.I.ratio[0] == 1.0f ? 2.756f : 1.0f;
    E.I.chap = span(60.0f, 115.0f);
    E.I.n = 0;
}
static void inverse_born(void)
{
    uint32_t i, j;
    for (i = 0; i < NBEAD; i++)
        E.I.bd[i].a = E.I.bd[i].b = 0.0f;
    for (i = 0; i < 2u; i++) {
        E.I.ps[i].on = 0;
        E.I.ps[i].gap = i ? 21.0f : 9.0f;
        for (j = 0; j < 3u; j++) {
            E.I.ps[i].o[j].l = E.I.ps[i].o[j].r = E.I.ps[i].o[j].dl = E.I.ps[i].o[j].dr = 0.0f;
            E.I.ps[i].o[j].ph = 0;
            E.I.ps[i].late[j] = 0;
        }
    }
    wander_init(&E.I.mw, 23.0f);
    wander_init(&E.I.bw, 11.0f);
    wander_init(&E.I.sw, 31.0f);
    E.I.style = 9u;
    E.I.bub = 14.0f;
    E.I.rasp = 0;
    E.I.rasp_t = 26.0f;
    E.I.heart = E.I.clack = E.I.deg = 0;
    E.I.mut = 20.0f;
    inverse_deal();
}
/* one note at one ear: that ear's voice, longer the deeper it is, louder as the breath comes in */
static void at_ear(uint32_t e, float lg, float amp)
{
    const shell_t *s = S();
    float hz, morph = 1.0f + 0.7f * wander(&E.I.mw), t = E.I.tail[e] * (1.0f + 1.1f * E.depth);
    if (stray(late_))
        return;
    e ^= stray(0.25f * drift) ? 1u : 0u;
    amp = faded(e, amp);
    hz = s->root * fm_exp2f(astray(lg));
    while (hz > 900.0f)
        hz *= 0.5f;
    tell(e, hz, amp * 1.3f * (0.4f + 0.6f * E.tide), t * 1.5f);
    bead(hz, amp * (0.34f + 0.66f * E.tide) * span(0.82f, 1.0f) * fm_minf(1.0f, 330.0f / hz + 0.35f), 0.010f + 0.012f * E.depth, t,
         E.I.ratio[e], E.I.idx[e] * morph, e ? 1.0f : -1.0f, 0.05f, 0.0f, tick_at, 0.0f);
}
static OWN_FN void inverse(void)
{
    const shell_t *s = S();
    int32_t n = (int32_t)s->ndeg, k;
    uint32_t e, i, j;
    float wake = fm_minf(1.0f, E.age * 0.25f);
    E.I.chap -= DT * E.rate;
    if (E.I.chap <= 0.0f && inhale)                          /* (a new chapter only between two breaths) */
        inverse_deal();
    E.I.mut -= DT * E.rate;
    if (E.I.mut <= 0.0f) {                                   /* and inside one, a single note changes now and then */
        e = rnd() >> 9 & 1u;
        E.I.pat[e][(rnd() >> 8) % E.I.len[e]] = (int8_t)(unit() < 0.4f ? -1 : (int32_t)((rnd() >> 8) % (s->ndeg + 2u)));
        E.I.mut = span(9.0f, 24.0f);
    }
    if (tick) {
        uint32_t t = E.I.n++, odd = t & 1u;
        if (E.I.style == 0u) {                               /* a scale going up and one coming down, dealt out ear by ear */
            if (!odd) {
                uint32_t q = t / 2u;
                k = (int32_t)(q % (uint32_t)(2 * n));
                e = q & 1u;
                if ((q / (uint32_t)(2 * n)) % 3u != 2u) {    /* twice, then as long again of nothing */
                    at_ear(e, 1.7f + step_lg(s, k), 0.42f * wake);
                    at_ear(e ^ 1u, 1.7f + step_lg(s, 2 * n - k), 0.34f * wake);
                }
            }
        } else if (E.I.style == 1u) {                        /* left on the even beats, right on the odd: two lengths that drift */
            uint32_t len = E.I.len[odd], pos = E.I.pos[odd];
            k = E.I.pat[odd][pos];
            E.I.pos[odd] = pos + 1u >= len ? 0u : pos + 1u;
            if (k >= 0)
                at_ear(odd, (odd ? 2.6f : 2.0f) + step_lg(s, k), 0.46f * wake);
        } else if (E.I.style == 2u) {                        /* the same note an octave apart, changing ears */
            if (!odd) {
                uint32_t q = t / 2u;
                if (q % s->foot[0] == 0u)
                    E.I.deg = (E.I.deg + 1u + (rnd() >> 8) % 2u) % (uint32_t)n;
                if ((q / 6u) % 4u != 3u) {
                    at_ear(q & 1u, 2.0f + step_lg(s, (int32_t)E.I.deg), 0.42f * wake);
                    at_ear((q & 1u) ^ 1u, 3.0f + step_lg(s, (int32_t)E.I.deg), 0.32f * wake);
                }
            }
        } else {                                             /* far apart: each ear waits its own prime, and rings long */
            for (e = 0; e < 2u; e++)
                if (t % (E.I.len[e] | 1u) == e) {
                    k = E.I.pat[e][E.I.pos[e]];
                    E.I.pos[e] = E.I.pos[e] + 1u >= E.I.len[e] ? 0u : E.I.pos[e] + 1u;
                    E.I.tail[e] = fm_maxf(E.I.tail[e], 0.42f);
                    at_ear(e, (e ? 2.3f : 1.8f) + step_lg(s, k < 0 ? 0 : k), 0.55f * wake);
                }
        }
        /* a low one in the middle of the head, two together, the second lighter: a body somewhere, resting */
        if (E.age > 12.0f) {
            float g = 0.30f * fm_minf(1.0f, (E.age - 12.0f) * 0.1f);
            if (++E.I.heart >= s->foot[1] + 4u)
                E.I.heart = 0;
            if (E.I.heart == 0u || E.I.heart == 2u)
                tell(2u, s->root * 1.5f, E.I.heart ? g : g * 1.7f, 0.15f);
            if (E.I.heart == 0u)
                bead(s->root * 1.5f, g, 0.016f, 0.085f, 1.0f, 0.04f, 0.0f, -1.0f, 0.0f, tick_at, -0.05f);
            else if (E.I.heart == 2u)
                bead(s->root * 1.42f, g * 0.6f, 0.016f, 0.07f, 1.0f, 0.04f, 0.0f, -1.0f, 0.0f, tick_at, -0.05f);
        }
    }
    /* small round drops, each rising a little as it closes, in flocks that circle the head */
    E.I.bub -= DT * E.rate * crowd();
    if (E.I.bub <= 0.0f) {
        float flock = wander(&E.I.bw), side = 0.97f * isin((uint32_t)((E.orbit * 2.0f + 0.12f * unit()) * 65536.0f) << 16), hz = 380.0f * fm_exp2f(1.7f * unit());
        if (flock > 0.0f)
            bead(hz, span(0.07f, 0.20f) * (0.4f + 0.6f * E.tide), 0.0045f, span(0.014f, 0.038f), 1.0f, 0.0f, side, -1.0f, E.beat, rnd() >> 8 & (N - 1u), span(0.10f, 0.32f));
        E.I.bub = (0.08f + 0.60f * unit() * unit()) * (1.0f + 1.8f * E.depth) + (flock > 0.0f ? 0.0f : 0.8f);
    } else
        for (i = 0; i < 6u; i++)
            wander(&E.I.bw);                                 /* (a flock lasts seconds, not minutes) */
    /* and very close to one ear, a snail eating */
    E.I.rasp_t -= DT;
    if (E.I.rasp_t <= 0.0f) {
        if (!E.I.rasp) {
            E.I.rasp = 4u + (rnd() >> 8) % 6u;
            E.I.rasp_ear = rnd() >> 9 & 1u;
            E.I.rasp_dt = span(0.075f, 0.125f);
        }
        bead(span(170.0f, 260.0f), 0.17f * span(0.6f, 1.0f), 0.0035f, 0.011f, 1.73f, 0.16f, E.I.rasp_ear ? 1.0f : -1.0f, 0.03f, 0.0f, 0u, 0.10f);
        E.I.rasp_t = --E.I.rasp ? E.I.rasp_dt * span(0.85f, 1.15f) : span(13.0f, 34.0f);
    }
    beads();
    /* something passes: it swells from one side, goes by, and is gone; each ear hears its own pitch of it */
    for (i = 0; i < 2u; i++) {
        pass_t *p = &E.I.ps[i];
        float env, side;
        if (!p->on) {
            p->gap -= DT * E.rate * crowd();
            if (p->gap > 0.0f)
                continue;
            p->on = 1;
            p->t = 0.0f;
            p->dt = DT / span(4.5f, 9.0f);
            p->from = unit() < 0.5f ? -1.0f : 1.0f;
            p->hz = s->root * fm_exp2f(2.0f + step_lg(s, (int32_t)((rnd() >> 8) % (s->ndeg + s->ndeg / 2u))));
        }
        p->t += p->dt;
        env = p->t < 1.0f ? 0.5f - 0.5f * fm_cosf(FM_TWO_PI * p->t) : 0.0f;
        side = p->from * fm_cosf(FM_PI * fm_minf(p->t, 1.0f)) * 0.97f;
        for (j = 0; j < 3u; j++) {
            float hz = p->hz * (j == 0u ? 1.0f : j == 1u ? 2.0f : 3.0f) * (1.0f + 0.012f * side * p->from), v;
            ear_t h = head(hz, side);
            v = env * 0.20f * (j == 0u ? 1.0f : (j == 1u ? 0.42f : 0.25f) * (0.5f + 0.5f * fm_sinf(FM_TWO_PI * p->t * (float)(j + 1u))));
            p->o[j].inc = (uint32_t)(hz * turn);
            osc_to(&p->o[j], v * h.l, v * h.r);
            osc_head(&p->o[j], &p->late[j], &h, sn_sin, far_l, far_r);
        }
        if (p->t >= 1.0f + 2.0f * p->dt) {
            p->on = 0;
            p->gap = span(4.0f, 13.0f);
        }
    }
    E.sync += (0.35f + 0.55f * E.depth - E.sync) * (DT / 3.0f);
}

/* ------------------------------------------------------------------- eden --- */
/* EDEN, BABEL and RUNES keep a lot, and only one of them sounds at a time: they share the room (born clears it, in the silence) */
#define TYPES
#include "eden.h"
#include "turning.h"
#include "babel.h"
#include "runes.h"
#include "liminal.h"
#include "fathom.h"
#include "stratus.h"
#include "adder.h"
#include "night.h"
#include "hollow.h"
#include "muzak.h"
#include "surf.h"
#include "paper.h"
#include "scenes.h"
#undef TYPES
static union { eden_t eden; babel_t babel; runes_t runes; liminal_t liminal; fathom_t fathom; stratus_t stratus; adder_t adder; night_t night; hollow_t hollow; lift_t lift; surf_t surf; paper_t paper; scenes_t scenes; } one;
static void clear(void *p, uint32_t n) { uint8_t *b = p; while (n--) *b++ = 0u; }
#include "eden.h"
#include "turning.h"
#include "babel.h"
#include "runes.h"

/* ------------------------------------------------------------------ trail --- */
/* Three seconds of memory, read by three heads that never agree on which way time runs. */
static float fx_step(void)                        /* what E.fx moves by a sample, this block (space() ends it) */
{
    float d = (E.clean ? 0.0f : 1.0f) - E.fx, m = DT / 0.8f;
    return fm_clampf(d, -m, m) * (1.0f / FN);
}
/* The tape: four playing heads behind the recording one, 2, 3, 5 and 8 beats back, each further one duller, on alternate
 * sides of the head, the motor never quite steady. GRAIN breaks them up: a head lets go of its place sooner and sooner and
 * takes another near it, now and then at half speed, double, or backwards. At 0 the two heads of a tap read the same
 * place, and it is plain tape. */
static float tp_l[N], tp_r[N];
static void taps(void)
{
    static const float BACK[NTAP] = {2.0f, 3.0f, 5.0f, 8.0f}, DULL[NTAP] = {0.72f, 0.56f, 0.44f, 0.34f},
                       GAIN[NTAP] = {0.80f, 0.70f, 0.60f, 0.52f}, SIDE[NTAP] = {-0.8f, 0.8f, -0.4f, 0.45f};
    static const float RATE[4] = {0.5f, 2.0f, -1.0f, 0.5f};
    float amt = E.fxk[FX_TAPE], gr = E.fxk[FX_GRAIN], wow;
    uint32_t t, h, i, w = E.tr_w;
    for (i = 0; i < N; i++)
        tp_l[i] = tp_r[i] = 0.0f;
    if (amt < 0.002f)
        return;
    E.wow1 += DT * 0.43f;
    E.wow1 -= fm_floorf(E.wow1);
    E.wow2 += DT * 5.7f;
    E.wow2 -= fm_floorf(E.wow2);
    wow = 1.0f + 0.0030f * isin((uint32_t)(E.wow1 * 65536.0f) << 16) + 0.0007f * isin((uint32_t)(E.wow2 * 65536.0f) << 16);
    for (t = 0; t < NTAP; t++) {
        float lp = E.tlp[t], c = DULL[t], gl = GAIN[t] * (SIDE[t] > 0.0f ? 1.0f - 0.6f * SIDE[t] : 1.0f),
              g2 = GAIN[t] * (SIDE[t] < 0.0f ? 1.0f + 0.6f * SIDE[t] : 1.0f);
        for (i = 0; i < N; i++) {
            float sum = 0.0f;
            for (h = 0; h < 2u; h++) {
                headt_t *q = &E.hd[t][h];
                uint32_t k;
                float a, e, f;
                if (q->w >= 1.0f) {                          /* let go; take a place again */
                    float len = SN_SR * mix(0.55f, span(0.07f, 0.26f), smooth(gr)), back = BACK[t] * SN_SR / E.beat, lo, hi;
                    q->rate = unit() < 0.6f * gr * gr ? RATE[rnd() & 3u] : 1.0f;
                    back += (unit() - 0.5f) * gr * 0.9f * back;
                    lo = 80.0f + fm_maxf(0.0f, (q->rate - 1.0f) * len * 1.02f);
                    hi = (float)TRAIL_N - 300.0f - fm_maxf(0.0f, (1.0f - q->rate) * len * 1.02f);
                    q->pos = (float)(int32_t)((w + i) & (TRAIL_N - 1u)) - fm_clampf(back, lo, hi);
                    if (q->pos < 0.0f)
                        q->pos += (float)TRAIL_N;
                    q->w -= 1.0f;
                    q->dw = 1.0f / len;
                    if (gr < 0.02f)                          /* plain: the pair kept exactly half a turn apart */
                        E.hd[t][h ^ 1u].dw = q->dw;
                }
                k = (uint32_t)(int32_t)q->pos;
                f = q->pos - (float)(int32_t)k;
                a = (float)trail[k & (TRAIL_N - 1u)];
                a += ((float)trail[(k + 1u) & (TRAIL_N - 1u)] - a) * f;
                e = q->w < 0.5f ? 2.0f * q->w : 2.0f - 2.0f * q->w;
                sum += a * smooth(e);
                q->w += q->dw;
                q->pos += q->rate * wow;
                if (q->pos >= (float)TRAIL_N)
                    q->pos -= (float)TRAIL_N;
                else if (q->pos < 0.0f)
                    q->pos += (float)TRAIL_N;
            }
            lp += (sum * (1.0f / 14000.0f) - lp) * c;
            tp_l[i] += lp * gl;
            tp_r[i] += lp * g2;
        }
        E.tlp[t] = lp;
    }
}
/* How much of the plain sound is left, for an effect at x: all of it to 60, none at 100 (the owner: fully wet). With the
 * effects bypassed (OUTPUT CLEAN) it is all there again */
static float plain(float x)
{
    float t = fm_clampf((x - 0.60f) * 2.5f, 0.0f, 1.0f);
    return t > 0.0f ? 1.0f - smooth(t) * E.fx : 1.0f;
}
static float dry_was = 1.0f, wet_was = 1.0f;
/* GRAIN: a cloud of slices of what has just been played, each thrown somewhere round the head: up an octave, down, a fifth over, backwards,
 * or the same one again and again. (It used to work only on the tape's echoes, so with no tape it did nothing: "I can't really hear that
 * grain is doing anything", the owner.) */
#define NCLOUD 12u
static struct { float pos, rate, w, dw, l, r; int32_t wait; } cl_g[NCLOUD];
static float cl_back, cl_len, cl_amp;
static uint32_t cl_again;
static void cloud(void)
{
    static const float RATE[10] = {2.0f, 0.5f, -1.0f, 1.5f, 2.0f, -2.0f, 0.5f, 3.0f, -0.5f, 1.0f};
    float gr = E.fxk[FX_GRAIN], to = gr < 0.004f ? 0.0f : (0.35f + 0.65f * gr) * fm_minf(1.0f, gr * 5.0f) * (2.4f + 0.7f * (1.0f - plain(gr))) * E.fx, a0 = cl_amp, da = (to - cl_amp) * (1.0f / FN);
    uint32_t c, i, w = E.tr_w;
    cl_amp = to;
    if (to <= 0.0f && a0 <= 0.0f)
        return;
    for (c = 0; c < NCLOUD; c++) {
        float amp = a0;
        for (i = 0; i < N; i++) {
            uint32_t k;
            float a, e;
            amp += da;
            if (cl_g[c].wait > 0) {
                cl_g[c].wait--;
                continue;
            }
            if (cl_g[c].w >= 1.0f || cl_g[c].dw <= 0.0f) {        /* spent: another slice */
                float rate, side = span(-0.95f, 0.95f);
                if (cl_again)
                    cl_again--;                              /* (the same again: a stutter) */
                else {
                    cl_len = span(0.050f, 0.26f) * mix(1.25f, 0.70f, gr);
                    cl_back = span(0.03f, 0.20f + 1.7f * gr);
                    if (unit() < 0.10f + 0.22f * gr)
                        cl_again = 2u + (rnd() >> 9) % 5u;
                }
                rate = unit() < 0.45f * (1.0f - gr) ? 1.0f : RATE[(rnd() >> 9) % 10u];
                cl_g[c].rate = rate;
                cl_g[c].w = 0.0f;
                cl_g[c].dw = 1.0f / (cl_len * SN_SR);
                cl_g[c].wait = (int32_t)(cl_len * SN_SR * span(0.4f, 6.0f) * (1.12f - gr));
                a = (cl_back + fm_maxf(0.0f, rate - 1.0f) * cl_len) * SN_SR + 80.0f;
                cl_g[c].pos = (float)(int32_t)((w + i) & (TRAIL_N - 1u)) - a;
                if (cl_g[c].pos < 0.0f)
                    cl_g[c].pos += (float)TRAIL_N;
                a = (rate > 1.6f || rate < -1.6f ? 0.55f : 0.8f);
                cl_g[c].l = a * (side > 0.0f ? 1.0f - 0.85f * side : 1.0f);
                cl_g[c].r = a * (side < 0.0f ? 1.0f + 0.85f * side : 1.0f);
            }
            k = (uint32_t)(int32_t)cl_g[c].pos;
            a = (float)trail[k & (TRAIL_N - 1u)];
            a += ((float)trail[(k + 1u) & (TRAIL_N - 1u)] - a) * (cl_g[c].pos - (float)(int32_t)k);
            e = cl_g[c].w < 0.5f ? cl_g[c].w : 1.0f - cl_g[c].w;                     /* a quick edge, no click: up in a seventh of it */
            e = smooth(fm_minf(1.0f, e * 7.0f));
            a *= e * amp * (1.0f / 14000.0f);
            far_l[i] += a * cl_g[c].l;
            far_r[i] += a * cl_g[c].r;
            cl_g[c].w += cl_g[c].dw;
            cl_g[c].pos += cl_g[c].rate;
            if (cl_g[c].pos >= (float)TRAIL_N)
                cl_g[c].pos -= (float)TRAIL_N;
            else if (cl_g[c].pos < 0.0f)
                cl_g[c].pos += (float)TRAIL_N;
        }
    }
}
static void drain(void)                           /* TAPE or GRAIN past 60: what went on the tape is let go of, and its echoes stay */
{
    float to = plain(E.fxk[FX_TAPE]) * plain(E.fxk[FX_GRAIN]) * (1.0f - 0.5f * smooth(fm_minf(1.0f, E.fxk[FX_GRAIN] * 1.8f)) * E.fx), g = dry_was, d = (to - g) * (1.0f / FN);
    uint32_t i;
    dry_was = to;
    if (to >= 1.0f && g >= 1.0f)
        return;
    for (i = 0; i < N; i++) {
        g += d;
        near_l[i] *= g;
        near_r[i] *= g;
        far_l[i] *= g;
        far_r[i] *= g;
        send_l[i] *= g;
        send_r[i] *= g;
        air_l[2u * i] *= g;
        air_l[2u * i + 1u] *= g;
        air_r[2u * i] *= g;
        air_r[2u * i + 1u] *= g;
    }
}
static OWN_FN void trail_run(void)
{
    static const float RATE[6] = {-1.0f, 0.5f, 1.0f, -0.5f, 2.0f, 0.5f};
    uint32_t g, i, w = E.tr_w;
    float fx = E.fx, dfx = fx_step(), amp = E.org[O_TRAIL] * 0.8f, fb = 0.34f + 0.3f * E.org[O_TRAIL], lp = E.tr_lp, hp = E.tr_hp;
    float tape = E.fxk[FX_TAPE], tfb = 0.17f * tape, nsend = (E.mode == SOUND_INVERSE ? 0.20f : 0.025f) + 0.16f * tape + 0.45f * E.fxk[FX_GRAIN], loud = 1.8f + 1.4f * (1.0f - plain(tape));
    fb *= 1.0f - 0.60f * tape;                       /* (the two share the tape: were every head in step, still less than
                                                      * one goes round again: 4.24 x 0.17 + a quarter. More, and it runs away) */
    taps();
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
        float x = (far_l[i] + far_r[i]) * 0.5f + (tr_l[i] + tr_r[i]) * fb * 0.5f + (near_l[i] + near_r[i]) * nsend
                  + (tp_l[i] + tp_r[i]) * tfb + (send_l[i] + send_r[i]) * 0.45f;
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
    drain();
    for (i = 0; i < N; i++) {
        fx += dfx;
        far_l[i] += (tr_l[i] * amp + tp_l[i] * tape * loud) * fx;
        far_r[i] += (tr_r[i] * amp + tp_r[i] * tape * loud) * fx;
    }
    cloud();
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
/* DREAM: how one sound gives way to the next (below, dreaming) */
static struct { float t, blur, g, was; uint32_t left, born; } me = {0.0f, 0.0f, 1.0f, 1.0f, 0u, 0u};
static float deeper(void) { return E.want == 2u || E.state == SWAP || me.g < 1.0f ? me.blur : me.blur * me.blur; }
/* The vast: what the room gives back goes on into four far longer mirrors, all slowly moving, so it swells up after the
 * sound instead of following it, for eight seconds to most of a minute (SIZE). */
static OWN_FN void vast(const float *il, const float *ir, float *L, float *R, float amt)
{
    static float y[4][N];
    float rt = 8.0f * fm_exp2f(2.5f * fm_maxf(E.fxk[FX_SIZE], 0.95f * me.blur)), in0 = E.vh[0], in1 = E.vh[1], lev = amt * 5.6f / fm_sqrtf(1.0f + rt * 0.16f);
    float *b = vast_buf;
    uint32_t i, k;
    E.vmod += 0.071f * DT;
    E.vmod -= fm_floorf(E.vmod);
    for (k = 0; k < 4u; k++) {
        uint32_t len = VAST[k], p = E.vpos[k], q;
        float lp = E.vlp[k], g = fm_exp2f(-9.96578f * (float)len / (SN_SR * rt)), f;
        float m = 14.0f + 12.0f * isin((uint32_t)((E.vmod * (float)(k + 1u) + 0.23f * (float)k) * 65536.0f) << 16);
        uint32_t mi = (uint32_t)(int32_t)m;
        f = m - (float)(int32_t)mi;
        q = p + mi;
        if (q >= len)
            q -= len;
        for (i = 0; i < N; i++) {
            float a = b[q];
            if (++q >= len)
                q = 0u;
            a += (b[q] - a) * f;
            lp += (a - lp) * 0.60f;
            y[k][i] = lp * g;
        }
        E.vlp[k] = lp;
        b += len;
    }
    b = vast_buf;
    for (k = 0; k < 4u; k++) {
        uint32_t len = VAST[k], p = E.vpos[k];
        const float *x = k & 1u ? ir : il;
        float hp = k < 2u ? (k ? in1 : in0) : 0.0f, *hs = k & 1u ? &in1 : &in0;
        for (i = 0; i < N; i++) {
            float a = y[0][i], c = y[1][i], d = y[2][i], e = y[3][i], v, z;
            z = k == 0u ? a + c + d + e : k == 1u ? a - c + d - e : k == 2u ? a + c - d - e : a - c - d + e;
            if (k < 2u) {                                    /* no low end into it: vast, not muddy */
                hp += (x[i] - hp) * 0.09f;
                v = z * 0.5f + (x[i] - hp) * 0.42f;
            } else
                v = z * 0.5f;
            b[p] = v;
            if (++p >= len)
                p = 0u;
        }
        if (k < 2u)
            *hs = hp;
        E.vpos[k] = p;
        b += len;
    }
    E.vh[0] = in0;
    E.vh[1] = in1;
    for (i = 0; i < N; i++) {
        L[i] += (y[0][i] - y[2][i] + 0.5f * y[3][i]) * lev;
        R[i] += (y[1][i] - y[3][i] + 0.5f * y[2][i]) * lev;
    }
}
static OWN_FN void space(float *L, float *R)
{
    const shell_t *s = S();
    static float in[2][N], y[8][N], sum[N];
    const float fs = 0.42f + 0.30f * deeper();
    float g, c = 0.86f - 0.42f * s->damp - 0.14f * E.depth, rt = s->space * (0.75f + 0.45f * E.depth) * (1.0f + 1.8f * deeper());
    float nd = 1.0f - 0.38f * E.fxk[FX_SPACE] * E.fx, wet = 0.36f + 0.16f * E.depth, dry = 0.62f - 0.12f * E.depth, hl = E.rhl, hr = E.rhr;
    float *b = ap_buf, fx = E.fx, dfx = fx_step(), ns = (E.mode == SOUND_INVERSE ? 0.15f : 0.10f) + 0.16f * E.fxk[FX_SPACE] + 0.34f * deeper();
    static float vl[N], vr[N];
    float to = plain(E.fxk[FX_SPACE]), pl = wet_was, dpl = (to - pl) * (1.0f / FN);
    uint32_t i, k;
    wet_was = to;
    for (i = 0; i < N; i++) {
        float l = near_l[i] * ns + far_l[i] * fs + send_l[i], r = near_r[i] * ns + far_r[i] * fs + send_r[i];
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
        pl += dpl;
        L[i] = (near_l[i] * nd + far_l[i] * d * nd) * pl + ol * w;
        R[i] = (near_r[i] * nd + far_r[i] * d * nd) * pl + or_ * w;
        vl[i] = ol * 0.55f + in[0][i] * 0.5f;
        vr[i] = or_ * 0.55f + in[1][i] * 0.5f;
    }
    if (E.fxk[FX_SPACE] > 0.002f)
        vast(vl, vr, L, R, E.fxk[FX_SPACE] * E.fxk[FX_SPACE] * fx);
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

static void lean(void)                                   /* DRIFT: near things to one side, far things to another, slowly */
{
    static float was[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    float to[4], d[4];
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        float p = E.side[i >> 1] * (i & 1u ? -1.0f : 1.0f);          /* left first: quieter as it goes right */
        to[i] = p > 0.0f ? 1.0f - 0.85f * p : 1.0f - 0.18f * p;
        d[i] = (to[i] - was[i]) * (1.0f / FN);
    }
    for (i = 0; i < N; i++) {
        near_l[i] *= was[0] += d[0];
        near_r[i] *= was[1] += d[1];
        far_l[i] *= was[2] += d[2];
        far_r[i] *= was[3] += d[3];
        if (E.mode >= SOUND_EDEN) {
            air_l[2u * i] *= was[0];
            air_l[2u * i + 1u] *= was[0];
            air_r[2u * i] *= was[1];
            air_r[2u * i + 1u] *= was[1];
            send_l[i] *= was[2];
            send_r[i] *= was[3];
        }
    }
    for (i = 0; i < 4u; i++)
        was[i] = to[i];
}
/* The maze's neon: each piece hums, where it is, as you go past it. Heard the way anything is: later and duller at the further ear, duller
 * again behind; near, itself; far, mostly the echo of it, from all round. (They were struck, softly, once: "mellow gongs") */
static struct { float side, front, dist; } place_to[NPLACE];
static uint32_t places_used;
void snail_place(uint32_t i, float side, float front, float dist)
{
    place_to[i].side = side;
    place_to[i].front = front;
    place_to[i].dist = dist;
    if (dist >= 0.0f)
        places_used = 1u;
}
typedef struct { uint32_t ph, ph2, late_l, late_r; float l, r, f, side, front, dist, on, lp[2], t; } place_t;
static place_t stood[NPLACE];
static OWN_FN void places(void)
{
    static const int8_t STEP[NPLACE] = {0, 4, 2, 7, 5, 9};
    uint32_t i, k, heard = 0;
    if (!places_used)
        return;
    for (k = E.mode == SOUND_FATHOM ? 2u : E.mode == SOUND_LIMINAL ? 1u : 0u; k < NPLACE; k++) {         /* (there, the first of them is where the music is; and in FATHOM, what is struck, and what goes by) */
        place_t *p = &stood[k];
        float to = place_to[k].dist, hz, near_, l, r, f, dl, dr, df, cl, cr, dull;
        int32_t sl, sr;
        ear_t e;
        uint32_t ll, lr, inc, inc2;
        if (to >= 0.0f && p->on < 1e-4f) {               /* a new one: it comes up out of nothing, wherever it is */
            p->side = place_to[k].side;
            p->front = place_to[k].front;
            p->dist = to;
        }
        p->on += ((to >= 0.0f ? 1.0f : 0.0f) - p->on) * (DT / 0.7f);
        if (p->on < 1e-4f) {
            p->on = p->l = p->r = p->f = p->lp[0] = p->lp[1] = 0.0f;
            continue;
        }
        heard = 1u;
        if (to >= 0.0f) {
            p->side += (place_to[k].side - p->side) * (DT / 0.06f);
            p->front += (place_to[k].front - p->front) * (DT / 0.06f);
            p->dist += (to - p->dist) * (DT / 0.12f);
        }
        hz = S()->root * fm_exp2f(1.0f + step_lg(S(), STEP[k]));
        hz = hz > 330.0f ? hz * 0.5f : hz;
        e = head(hz * 3.0f, p->side);                    /* (its overtones are what tells you where: so its shade is theirs) */
        inc = (uint32_t)(hz * TURN);
        inc2 = (uint32_t)(hz * 1.0042f * TURN);
        e.late_l = (uint32_t)(fm_maxf(0.0f, p->side) * hz * 0.00066f * 65536.0f) << 16;
        e.late_r = (uint32_t)(fm_maxf(0.0f, -p->side) * hz * 0.00066f * 65536.0f) << 16;
        p->t += DT * (0.10f + 0.017f * (float)k);
        p->t -= fm_floorf(p->t);
        near_ = (E.mode == SOUND_EDEN ? 0.050f : E.mode == SOUND_LIMINAL ? 0.013f : 0.085f) * p->on * (0.8f + 0.2f * isin((uint32_t)(p->t * 65536.0f) << 16)) / (0.35f + p->dist * (0.45f + 0.10f * p->dist));
        f = (E.mode == SOUND_EDEN ? 0.007f : E.mode == SOUND_LIMINAL ? 0.0f : 0.012f) * p->on * fm_clampf(1.35f - 0.10f * p->dist, 0.0f, 1.0f);
        l = near_ * e.l;
        r = near_ * e.r;
        dl = (l - p->l) * (1.0f / FN);
        dr = (r - p->r) * (1.0f / FN);
        df = (f - p->f) * (1.0f / FN);
        sl = (int32_t)(e.late_l - p->late_l) / (int32_t)N;
        sr = (int32_t)(e.late_r - p->late_r) / (int32_t)N;
        ll = p->late_l;
        lr = p->late_r;
        dull = 0.62f / (1.0f + 0.22f * p->dist) * (0.70f + 0.30f * p->front);
        cl = fm_clampf(dull * (1.0f - 0.65f * fm_maxf(0.0f, p->side)), 0.05f, 0.9f);
        cr = fm_clampf(dull * (1.0f - 0.65f * fm_maxf(0.0f, -p->side)), 0.05f, 0.9f);
        for (i = 0; i < N; i++) {                        /* two of it, a hair apart: it buzzes as a transformer does */
            float x = look(saw[1], p->ph - ll) + look(saw[1], p->ph2 - ll), y = look(saw[1], p->ph - lr) + look(saw[1], p->ph2 - lr);
            p->lp[0] += (x - p->lp[0]) * cl;
            p->lp[1] += (y - p->lp[1]) * cr;
            p->l += dl;
            p->r += dr;
            p->f += df;
            near_l[i] += p->lp[0] * p->l;
            near_r[i] += p->lp[1] * p->r;
            x = (p->lp[0] + p->lp[1]) * p->f;
            far_l[i] += x;
            far_r[i] += x;
            ll += (uint32_t)sl;
            lr += (uint32_t)sr;
            p->ph += inc;
            p->ph2 += inc2;
        }
        p->late_l = e.late_l;
        p->late_r = e.late_r;
    }
    if (!heard && place_to[0].dist < 0.0f)
        places_used = 0u;
}
#include "liminal.h"
#include "fathom.h"
#include "stratus.h"
#include "adder.h"
#include "night.h"
#include "hollow.h"
#include "muzak.h"
#include "surf.h"
#include "paper.h"
#include "scenes.h"
/* DREAM (the owner's: "regenerate and shift like a fever dream and blur together"). One sound becomes another without a silence between: the room gets larger until there is nothing but the
 * room, what made the sound goes, and while the room is still full of it everything that made it is grown afresh; that comes up through it, and the room draws in again */
static void dreaming(void)                               /* once a block */
{
    me.was = me.g;
    if (E.want == 2u) {
        me.t += DT;
        me.blur = fm_maxf(me.blur, fm_minf(1.0f, me.t * (1.0f / 5.0f)));
        me.g = fm_minf(me.g, 1.0f - smooth(fm_clampf((me.t - 5.0f) * (1.0f / 3.0f), 0.0f, 1.0f)));
        if (E.state == RUN && me.t > 8.05f) {
            E.state = SWAP;                              /* (nobody asks what sounds, now: for a quarter of a second, so that whoever just did is done) */
            me.left = 44u;
        }
        return;
    }
    me.t = 0.0f;
    if (me.g < 1.0f)
        me.g = fm_minf(1.0f, me.g + DT * (1.0f / 1.6f));
    else if (me.blur > 0.0f)
        me.blur = fm_maxf(0.0f, me.blur - DT * (1.0f / 13.0f));
}
static void melted(void)
{
    const float lev = E.lev, beat = E.beat, tide = E.tide;
    hush();
    E.cur ^= 1u;
    E.mode = E.sound;
    becoming = 1u;
    born();
    E.lev = fm_minf(lev, 1.0f);                                         /* (as loud as it was: it finds its own level from there) */
    if (E.ms <= 0.0f)
        E.ms = TARGET * TARGET;
    E.beat = beat;
    E.tide = tide;
    E.age = 14.0f;                                       /* (it has been going on for a while) */
    __asm__ volatile("" ::: "memory");
    me.born = becoming = 1u;
    E.want = 0;
    E.state = RUN;
}
/* The one a turn behind is not seen only. When it is near there is a note under everything, whatever the sound is: hardly a note, a little different in each ear, that comes and goes slower than a breath */
static volatile float low_to;
static float low_g, low_ph[2], low_sw;
static OWN_FN void low(void)
{
    const float hz = S()->root * 0.75f, was = low_g;
    float g = was, d, k;
    uint32_t i, e;
    low_g += (low_to - low_g) * (DT / 5.0f);
    low_sw += DT * 0.073f;
    low_sw -= fm_floorf(low_sw);
    k = 0.62f + 0.38f * isin((uint32_t)(low_sw * 65536.0f) << 16);
    d = (low_g - was) * (1.0f / (float)N2);
    for (e = 0; e < 2u; e++) {
        float *o = e ? outr : outl, p = low_ph[e], dp = (hz + (e ? 0.21f : -0.21f)) * (1.0f / (SN_SR * 2.0f));
        g = was;
        for (i = 0; i < N2; i++) {
            const float a = isin((uint32_t)(p * 65536.0f) << 16);
            g += d;
            o[i] += g * k * (0.105f * a + 0.030f * a * a * a);
            p += dp;
            p -= p >= 1.0f ? 1.0f : 0.0f;
        }
        low_ph[e] = p;
    }
}
void snail_dread(float v) { low_to = v; }
static void block(void)
{
    uint32_t i;
    float ms = 0.0f, want, l0, dl, over, airy = E.mode >= SOUND_EDEN ? 1.0f - 0.38f * E.fxk[FX_SPACE] * E.fx : 0.45f;
    for (i = 0; i < N; i++)
        near_l[i] = near_r[i] = far_l[i] = far_r[i] = 0.0f;
    for (i = 0; i < NFX; i++)
        E.fxk[i] += (fm_maxf((float)E.fxw[i] * 0.01f, i == FX_SPACE ? me.blur : 0.0f) - E.fxk[i]) * (DT / 0.5f);
    dreaming();
    over = drift_step();
    clocks();
    if (E.state == SWAP) {
        for (i = 0; i < N2; i++)
            air_l[i] = air_r[i] = 0.0f;
        for (i = 0; i < N; i++)
            send_l[i] = send_r[i] = 0.0f;
        if (!me.left || !--me.left)
            melted();
    } else if (E.mode == SOUND_EDEN)
        eden();
    else if (E.mode == SOUND_BABEL)
        babel();
    else if (E.mode == SOUND_RUNES)
        runes();
    else if (E.mode == SOUND_LIMINAL)
        liminal();
    else if (E.mode == SOUND_FATHOM)
        fathom();
    else if (E.mode == SOUND_STRATUS)
        stratus();
    else if (E.mode == SOUND_ADDER)
        adder();
    else if (E.mode == SOUND_NIGHT)
        night();
    else if (E.mode == SOUND_HOLLOW)
        hollow();
    else if (E.mode == SOUND_LIFT)
        lift_run();
    else if (E.mode == SOUND_SHORE)
        surf();
    else if (E.mode == SOUND_BOOK)
        paper();
    else if (E.mode >= SOUND_RUSH)
        scenes();
    else if (E.mode == SOUND_INVERSE) {
        for (i = 0; i < N2; i++)
            air_l[i] = air_r[i] = 0.0f;
        inverse();
    } else {
        swarm();
        if (drift > 0.0f)
            turn = over;
        thread();
        well();
        air();
        beats();
        plucks();
        blooms();
    }
    if (drift > 0.0f)
        lean();
    places();
    if (me.g < 1.0f || me.was < 1.0f) {
        const float d = (me.g - me.was) * (1.0f / FN);
        float g = me.was;
        for (i = 0; i < N; i++) {
            g += d;
            near_l[i] *= g;
            near_r[i] *= g;
            far_l[i] *= g;
            far_r[i] *= g;
            send_l[i] *= g;
            send_r[i] *= g;
            air_l[2u * i] *= g;
            air_l[2u * i + 1u] *= g;
            air_r[2u * i] *= g;
            air_r[2u * i + 1u] *= g;
        }
    }
    trail_run();
    /* (the air went into the room at the slow rate; the dry of it goes round, below, with all its breath) */
    space(slow_l, slow_r);
    airy *= wet_was;
    if (E.mode == SOUND_DRONE)
        twin(slow_l, slow_r, wet_was * dry_was);
    else if (E.mode == SOUND_EDEN)
        eden_twin(slow_l, slow_r, wet_was * dry_was);
    up(slow_l, N, E.mpl, outl);
    up(slow_r, N, E.mpr, outr);
    for (i = 0; i < N2; i++) {                           /* below 28 Hz there is only cone movement */
        float x = outl[i] + air_l[i] * airy, y = outr[i] + air_r[i] * airy;
        E.hpl += (x - E.hpl) * 0.008f;
        E.hpr += (y - E.hpr) * 0.008f;
        x -= E.hpl;
        y -= E.hpr;
        ms += x * x + y * y;
        outl[i] = x;
        outr[i] = y;
    }
    ms *= 0.25f / FN;
    if (me.blur <= 0.0f || (E.want != 2u && E.state != SWAP && me.g >= 1.0f))       /* (one becoming another: what is left of it isn't turned up) */
        E.ms += (ms - E.ms) * (DT / (E.mode == SOUND_EDEN || E.mode == SOUND_LIMINAL || E.mode >= SOUND_FATHOM ? 45.0f : E.age < 12.0f ? 2.0f : 7.0f));    /* slower than a breath: the breath stays */
    want = (E.mode == SOUND_INVERSE ? 0.62f * TARGET : E.mode == SOUND_EDEN ? 0.85f * TARGET : E.mode == SOUND_LIMINAL ? 0.46f * TARGET : E.mode == SOUND_NIGHT || E.mode == SOUND_HOLLOW || E.mode == SOUND_LIFT ? 0.66f * TARGET : E.mode == SOUND_BOOK ? 0.58f * TARGET : E.mode == SOUND_RUSH ? 0.66f * TARGET : E.mode == SOUND_TUBE ? 0.62f * TARGET : E.mode == SOUND_MANSION ? 0.50f * TARGET : E.mode == SOUND_FATHOM ? 0.80f * TARGET : E.mode == SOUND_STRATUS || E.mode == SOUND_ADDER || E.mode == SOUND_SHORE ? 0.78f * TARGET : E.mode >= SOUND_BABEL ? 0.74f * TARGET : TARGET) / fm_sqrtf(E.ms + 1e-5f);
    want = fm_clampf(want, 0.45f - 0.35f * (1.0f - wet_was * dry_was), E.mode == SOUND_RUNES ? 1.15f + 0.9f * E.fxk[FX_GRAIN] : E.mode == SOUND_EDEN ? 1.25f : E.mode == SOUND_LIMINAL || E.mode == SOUND_NIGHT || E.mode == SOUND_HOLLOW || E.mode == SOUND_LIFT || E.mode >= SOUND_BOOK ? 1.0f : E.mode >= SOUND_FATHOM ? 1.4f : 1.9f);       /* (a long reverb alone piles up: it may be turned down further) */
    if (low_to > 0.0f || low_g > 0.0005f)
        low();
    l0 = E.lev;
#ifdef SNAIL_TOOL
    sn_lev = E.lev;
#endif
    E.lev += (want - E.lev) * (DT / (want < E.lev && wet_was * dry_was < 0.99f ? 2.0f : 5.0f));
    dl = (E.lev - l0) * (0.5f / FN);
    for (i = 0; i < N2; i++) {
        l0 += dl;
        outl[i] = soft(outl[i] * l0);
        outr[i] = soft(outr[i] * l0);
        if (!(i & 3u)) {
            scope[0][scope_w & 511u] = (int8_t)(int32_t)(outl[i] * 126.0f);
            scope[1][scope_w++ & 511u] = (int8_t)(int32_t)(outr[i] * 126.0f);
        }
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
COLD_FN void snail_init(uint32_t seed)
{
    sn_tables();
    E.cur = 0;
    shell_grow(&shells[0], seed);
    E.mode = E.sound;
    E.state = WIPE;
    E.wipe = 0;
    E.fade = 0.0f;
    E.gain = 0.0f;
    E.fx = 1.0f;
    E.rate = fm_exp2f(0.04f * (float)E.speedw);
    E.tempo = fm_exp2f(0.02f * (float)E.speedw);
    E.slip = 1.0f;
    if (E.bpmw) {
        float sp = fm_clampf(0.5f * fm_log2f((float)E.bpmw * (1.0f / 68.0f)), -0.5f, 0.5f);
        E.rate = fm_exp2f(4.0f * sp);
        E.tempo = fm_exp2f(2.0f * sp);
    } else if (!E.speedw)
        E.rate = E.tempo = 1.0f;
    E.playing = 0;
    E.want = 0;
    born();
}
void snail_play(int on) { E.playing = on != 0; }
void snail_clean(int on) { E.clean = on != 0; }
void snail_carry(float k) { E.gain *= k; }
void snail_sound(int mode) { E.sound = (uint32_t)mode; }
int snail_sounds(void) { return (int)(E.want == 1u ? E.sound : E.mode); }
void snail_fx(uint32_t which, uint32_t v) { E.fxw[which] = v; }
void snail_speed(uint32_t v) { E.speedw = (int32_t)v - 50; }
void snail_bpm(uint32_t v) { E.bpmw = v; }
uint32_t snail_breath(uint32_t *in) { uint32_t n = E.br_n, i = E.br_in; *in = i < n ? i : 0u; return n; }
void snail_drift(uint32_t v) { E.driftw = v; }
void snail_follow(float hz, float at)
{
    E.f_ph = (uint32_t)(int32_t)(at * 65536.0f) << 16;
    __asm__ volatile("" ::: "memory");
    E.f_new = hz > 0.0f && at >= 0.0f;
    E.f_hz = hz;
}
uint32_t snail_clock(uint32_t *ms) { *ms = E.v_cinc; return E.v_clk; }
int snail_playing(void) { return (int)E.playing; }
int snail_asleep(void) { return !E.playing && E.v_vol <= 0.0f; }
int snail_new(uint32_t seed)
{
    if (!snail_ready())
        return 0;
    E.want = 0;                                       /* (whatever it was dreaming of becoming) */
    __asm__ volatile("" ::: "memory");
    if (E.state == SWAP)
        return 0;
    shell_grow(&shells[E.cur ^ 1u], seed);
    __asm__ volatile("" ::: "memory");
    E.want = 1;
    return 1;
}
int snail_ready(void) { return E.want != 1u && E.state != SWAP; }
int snail_melting(void) { return E.want != 0u || E.state == SWAP || me.g < 1.0f; }
COLD_FN int snail_melt(uint32_t seed)
{
    static const float KIN[7] = {1.0f, 1.125f, 1.2f, 1.3333333f, 1.5f, 1.6666667f, 1.7777778f};
    const float was = shells[E.cur].root;
    float best = 9.0f, to = was, r;
    shell_t *s = &shells[E.cur ^ 1u];
    uint32_t i;
    if (snail_melting() || E.state != RUN)
        return 0;
    shell_grow(s, seed);
    for (i = 0; i < 21u; i++) {                       /* its lowest note a near relation of the one before: they are heard together */
        r = was * KIN[i % 7u] * (i < 7u ? 0.5f : i < 14u ? 1.0f : 2.0f);
        if (r > 43.0f && r < 66.0f && fm_fabsf(r - s->root) < best) {
            best = fm_fabsf(r - s->root);
            to = r;
        }
    }
    s->root = to;
    __asm__ volatile("" ::: "memory");
    E.want = 2;
    return 1;
}
uint32_t snail_seed(void) { return shells[E.want == 1u ? E.cur ^ 1u : E.cur].seed; }
const char *snail_name(void) { return shells[E.want == 1u ? E.cur ^ 1u : E.cur].name; }
void snail_panic(void)
{
    E.playing = 0;
    E.fade = 0.0f;
}
COLD_FN void snail_view(view_t *v)
{
    v->tide = E.v_tide;
    v->depth = E.v_depth;
    v->sync = E.v_sync;
    v->vol = E.v_vol;
    v->beat = E.v_beat;
    v->breath = E.v_breath;
    v->secs = E.v_secs;
    v->loop = E.mode == SOUND_BABEL || E.mode == SOUND_RUNES ? T.loop_ : 0.0f;
    v->melt = E.mode == SOUND_BABEL || E.mode == SOUND_RUNES ? T.v_melt : 0.0f;
    v->crowd = E.mode == SOUND_BABEL || E.mode == SOUND_RUNES ? T.v_crowd : 0.0f;
    v->pace = E.tempo;
    v->burst = bursts;
    v->clang = clangs;
    v->turns = E.mode == SOUND_NIGHT ? one.night.turns : 0u;
    v->room = E.mode == SOUND_HOLLOW && E.state != SWAP && E.state != WIPE ? one.hollow.room : 255u;
    v->step = v->room < 4u ? (float)(one.hollow.steps & 4095u) + one.hollow.foot : 0.0f;
    v->lift = E.mode == SOUND_LIFT && E.state != SWAP && E.state != WIPE ? one.lift.ph : 255u;
    v->pull = E.mode == SOUND_RUNES ? one.runes.pull : 0.0f;
    v->sound = E.mode;
    v->melted = me.born;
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
COLD_FN uint32_t snail_partials(float *hz, float *amp, uint32_t max)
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
    if (E.state == WIPE || E.state == SWAP)           /* (between two shells nothing sounds, and what each keeps is being cleared) */
        return 0;
    if (E.mode == SOUND_EDEN) {
        for (i = 0; i < NPART * NVO && n < max; i++) {
            const sect_t *v = &one.eden.st[i / NVO][i % NVO];
            if (v->on && v->amp > 0.002f) {
                hz[n] = S()->root * fm_exp2f(v->lg);
                amp[n++] = v->amp;
            }
        }
        for (i = 0; i < 2u * NVO && n < max; i++) {
            const sect_t *v = &one.eden.line[i / NVO].v[i % NVO];
            if (v->on && v->amp > 0.002f) {
                hz[n] = S()->root * fm_exp2f(v->lg);
                amp[n++] = v->amp;
            }
        }
        for (i = 0; i < NHARP && n < max; i++)
            if (one.eden.hp[i].b > 0.02f) {
                hz[n] = (float)one.eden.hp[i].inc * (2.0f / TURN);
                amp[n++] = one.eden.hp[i].b * (one.eden.hp[i].l + one.eden.hp[i].r) * 1.5f;
            }
        return n;
    }
    if (E.mode == SOUND_LIMINAL) {
        for (i = 0; i < NEP && n < max; i++)
            if (one.liminal.ep[i].top > 0.02f) {
                hz[n] = (float)one.liminal.ep[i].inc[0] * (2.0f / TURN);
                amp[n++] = 0.7f * one.liminal.ep[i].top * (0.2f + 0.5f * one.liminal.open) * one.liminal.playing;
            }
        if (n < max) {
            hz[n] = S()->root * 4.0f;
            amp[n++] = 0.10f;
        }
        return n;
    }
    if (E.mode == SOUND_FATHOM) {
        for (i = 0; i < FVO && n < max; i++)
            if (one.fathom.v[i].l + one.fathom.v[i].r > 0.01f) {
                hz[n] = S()->root * fm_exp2f(one.fathom.v[i].lg);
                amp[n++] = one.fathom.v[i].l + one.fathom.v[i].r;
            }
        for (i = 0; i < FBODY; i++)
            for (j = 0; j < 8u && n < max; j += 2u) {
                float a = 6.0f * (fm_fabsf(one.fathom.b[i].x[j]) + fm_fabsf(one.fathom.b[i].y[j]));
                if (a > 0.01f) {
                    hz[n] = one.fathom.b[i].hz * FMODES[one.fathom.b[i].kind][j / 2u];
                    amp[n++] = fm_minf(a, 0.6f);
                }
            }
        return n;
    }
    if (E.mode == SOUND_STRATUS) {
        for (i = 0; i < NBOWL && n < max; i++)
            for (j = 0; j < 2u && n < max; j++)
                if (one.stratus.b[i].now[j] > 0.004f) {
                    hz[n] = S()->root * fm_exp2f(one.stratus.b[i].lg) * BOWLP[j];
                    amp[n++] = one.stratus.b[i].now[j] * 0.7f;
                }
        return n;
    }
    if (E.mode == SOUND_HOLLOW) {
        for (i = 0; i < NLONG && n < max; i++)
            if (one.hollow.v[i].now > 0.003f) {
                hz[n] = (float)one.hollow.v[i].inc[0] * (1.0f / TURN);
                amp[n++] = 2.0f * one.hollow.v[i].now;
            }
        for (i = 0; i < NAIR && n < max; i++)
            if (one.hollow.air[i].g > 0.004f) {
                static const float AT_[NAIR] = {0.75f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f};
                hz[n] = S()->root * AT_[i];
                amp[n++] = 2.0f * one.hollow.air[i].g;
            }
        return n;
    }
    if (E.mode == SOUND_BOOK) {
        for (i = 0; i < 3u * NSG && n < max; i++) {
            const float a = one.paper.z[i / NSG][i % NSG].re[0], b = one.paper.z[i / NSG][i % NSG].im[0], q = a * a + b * b;
            if (q > 1e-5f) {
                const float c = one.paper.z[i / NSG][i % NSG].c[0], s = one.paper.z[i / NSG][i % NSG].s[0];
                hz[n] = SN_SR * (1.0f / 6.2831853f) * (s * (1.0f + s * s * (1.0f / 6.0f)) + 0.0f * c);
                amp[n++] = 1.6f * fm_sqrtf(q);
            }
        }
        return n;
    }
    if (E.mode >= SOUND_RUSH) {
        for (i = 0; i < NSV * 2u && n < max; i++) {
            const uint32_t k = i & 1u;
            if (one.scenes.v[i >> 1].now[k] > 0.004f && one.scenes.v[i >> 1].wait <= 0.0f) {
                hz[n] = (float)one.scenes.v[i >> 1].inc[k] * (1.0f / TURN);
                amp[n++] = 1.6f * one.scenes.v[i >> 1].now[k];
            }
        }
        return n;
    }
    if (E.mode == SOUND_SHORE) {
        for (i = 0; i < NSHN && n < max; i++)
            if (one.surf.v[i].now[0] > 0.003f) {
                hz[n] = (float)one.surf.v[i].inc[0] * (1.0f / TURN);
                amp[n++] = 2.0f * one.surf.v[i].now[0];
            }
        for (i = 0; i < 4u && n < max; i++)
            if (one.surf.w[i].now > 0.003f) {
                hz[n] = (float)one.surf.w[i].inc[0] * (1.0f / TURN);
                amp[n++] = 1.5f * one.surf.w[i].now;
            }
        return n;
    }
    if (E.mode == SOUND_LIFT) {
        for (i = 0; i < NLV && n < max; i++)
            if (!one.lift.v[i].wait && one.lift.v[i].now[0] > 0.004f) {
                hz[n] = (float)one.lift.v[i].inc[0] * (1.0f / TURN);
                amp[n++] = one.lift.v[i].now[0] * 0.8f;
            }
        return n;
    }
    if (E.mode == SOUND_NIGHT) {
        for (i = 0; i < NTINE && n < max; i++)
            if (one.night.v[i].now[0] > 0.004f) {
                hz[n] = (float)one.night.v[i].inc[0] * (1.0f / TURN);
                amp[n++] = one.night.v[i].now[0] * one.night.still;
            }
        for (i = 0; i < NDREAD && n < max; i++)
            if (one.night.d[i].g > 0.004f) {
                hz[n] = (float)one.night.d[i].inc[0] * (1.0f / TURN);
                amp[n++] = 2.0f * one.night.d[i].g;
            }
        return n;
    }
    if (E.mode == SOUND_ADDER) {
        for (i = 0; i < NTONE && n < max; i++)
            if (one.adder.v[i].e > 0.01f) {
                hz[n] = (float)one.adder.v[i].inc * (1.0f / TURN);
                amp[n++] = one.adder.v[i].a * one.adder.v[i].e * 2.0f;
            }
        return n;
    }
    if (E.mode >= SOUND_BABEL) {
        if (E.mode == SOUND_BABEL) {
            for (i = 0; i < NBEING && n < max; i++)
                if (one.babel.b[i].amp > 0.004f) {
                    hz[n] = S()->root * fm_exp2f(one.babel.b[i].lg);
                    amp[n++] = one.babel.b[i].amp * 0.4f;
                    for (j = 0; j < 2u && n < max; j++) {
                        hz[n] = one.babel.b[i].F[j] * one.babel.b[i].size;
                        amp[n++] = one.babel.b[i].amp * one.babel.b[i].G[j] * 0.2f;
                    }
                }
        } else {
            for (i = 0; i < NRING && n < max; i++)
                if (one.runes.rg[i].b * one.runes.rg[i].amp > 0.004f) {
                    hz[n] = (float)one.runes.rg[i].inc * (2.0f / TURN);
                    amp[n++] = one.runes.rg[i].b * one.runes.rg[i].amp * 0.8f;
                }
            for (i = 0; i < NSTONE && n < max; i++)
                if (one.runes.sn[i].b[0] > 0.02f) {
                    hz[n] = (float)one.runes.sn[i].inc[0] * (1.0f / TURN);
                    amp[n++] = one.runes.sn[i].b[0] * one.runes.sn[i].l;
                }
        }
        for (i = 0; i < NMELT && n < max; i++)
            if (T.m[i].lv > 0.01f && T.m[i].hop < 400.0f) {
                hz[n] = SN_SR / T.m[i].hop;
                amp[n++] = T.m[i].lv * 0.4f;
            }
        return n;
    }
    if (E.mode == SOUND_INVERSE) {
        for (i = 0; i < NBEAD && n < max; i++)
            if (E.I.bd[i].b > 0.02f) {
                hz[n] = (float)E.I.bd[i].inc[0] * (1.0f / TURN);
                amp[n++] = E.I.bd[i].b * (E.I.bd[i].g[0] + E.I.bd[i].g[1]) * 0.6f;
            }
        for (i = 0; i < 2u; i++)
            for (j = 0; j < 3u; j++)
                n = put(hz, amp, n, max, &E.I.ps[i].o[j]);
        return n;
    }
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
    if (E.state == RUN && E.want == 1u)
        E.state = DISSOLVE;
    /* where the fade is going: in over four seconds, out over three (stopped) or two and a half (a new shell) */
    step = (E.state == RUN || E.state == SWAP) && E.playing ? DT / 4.0f : E.state == DISSOLVE ? -DT / 2.4f : -DT / 3.0f;
    f0 = smooth(E.fade);
    E.fade = fm_clampf(E.fade + step, 0.0f, 1.0f);
    f1 = smooth(E.fade);
    if (E.fade <= 0.0f && f0 <= 0.0f) {                   /* silent: asleep, or between two shells */
        if (E.state == DISSOLVE) {
            hush();
            E.cur ^= 1u;
            E.mode = E.sound;
            __asm__ volatile("" ::: "memory");
            E.want = 0;
            E.wipe = 0;
            me.born = becoming = 0u;
            me.blur = me.t = 0.0f;
            me.g = me.was = 1.0f;
            E.state = WIPE;
        } else if (E.state == WIPE && wipe()) {
            born();
            E.state = RUN;
        }
        for (i = 0; i < 4u * N2; i++)
            lr[i] = 0;
        for (i = 0; i < 12u; i++)
            E.upl[i] = E.upr[i] = E.mpl[i] = E.mpr[i] = 0.0f;
        if (!E.hushed)
            hush();
        E.hushed = 1u;
        E.v_vol = 0.0f;
        E.v_tide = E.tide;
        E.v_depth = E.depth;
        E.v_secs = E.age;
        E.gain = gain;
        return;
    }
    E.hushed = 0u;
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
