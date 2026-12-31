/* SPDX-License-Identifier: MPL-2.0 */
/* EDEN (part of snail.c): an orchestra, all of it. (The first was slow, dim and full of bells: "I want Eden to be big orchestra not mellow
 * gongs", the owner.) Strings in six parts, horns and trombones, trumpets, woodwind one at a time, timpani, a harp that only ever runs up
 * into something, short bows driving underneath, and a choir when everybody is in. Nothing is recorded, and nobody wrote the tune: each
 * shell makes up a theme of its own and keeps to it, so that it can be known again when it comes back in the brass.
 *
 * It has a shape, as music for a hall does, some two minutes long, and then goes on in another key:
 *   RISE    everything gathers: trembling strings, a drum roll, brass from nothing
 *   TUTTI   the theme, by everybody
 *   REST    what is left ringing; a horn, a long way back
 *   SOLO    one player has the theme, over quiet strings
 *   DRIVE   the strings have it; short bows start underneath, and it grows
 * Made at 22 kHz, twice the drone's rate: bows and brass need the top. */
#ifdef TYPES
#define NPART 6u                         /* basses, cellos, violas, two violins, the high ones */
#define NPLY 5u                          /* players to a part */
#define NSING 3u
#define NCHO 3u                          /* the choir's parts: the strings' upper ones, sung */
#define NBR 4u                           /* horns and trombones */
#define NVO 2u                           /* notes a part can have at once: one held, the one before it still fading */
#define NHARP 14u
enum { RISE, TUTTI, REST, SOLO, DRIVE };
typedef struct {                         /* one note of one part: a few players, never quite together */
    uint32_t ph[NPLY];
    float det[NPLY], vib[NPLY], vr[NPLY], pan[NPLY], lg, to, wait, slow, env, amp, lp[4];
    int on;
} sect_t;
typedef struct { uint32_t ph, inc, wait; float a, b, da, db, l, r, br; uint32_t mul; const float *w; } harp_t;
typedef struct { sect_t v[NVO]; uint32_t now, who; float level; } line_t;
typedef struct {
    sect_t st[NPART][NVO], ch[NCHO][NVO], br[NBR][NVO];
    uint32_t sn[NPART], cn[NCHO], bn[NBR];
    float part[NPART];                   /* where each part is: log2 above the tonic's lowest */
    line_t line[2];                      /* who has the theme, and who goes with them */
    harp_t hp[NHARP];
    svf_t cf[2][3], bf[2][2];
    float key, age_;
    uint32_t root, qual, chords, scene, bar, bars, step, run, rng_, turns;
    int32_t run_k;
    int8_t theme[4][16];                 /* four bars of sixteenths: 127 nothing new, or how many steps of the scale from the middle */
    uint8_t drive[16];
    float loud, want, tail;              /* how big it is, 0..1; where that is going */
    float drum[4], dph_lg, hit, roll_t, roll, clash, cy[4];
    uint32_t dp[4];
    walk_t sec[4], woo;
    osc_t ped[2];
    float ped_lg, ped_on, last, cl_was[2];
    float wv[4][2u * SN_TAB];            /* the bows' waves again, each place with how steep it is from there: half of what it costs to look between two */
} eden_t;
#else
#define D one.eden
#ifdef SNAIL_TOOL
#define ALONE(i) sn_solo[i]              /* the desktop renderer: strings, brass, choir, harp and short bows, the theme, the low pair, the drums */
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
static const float MIDDLE[NPART] = {0.9f, 1.75f, 2.35f, 2.85f, 3.3f, 3.8f};
static float trembling, body_l[N2], body_r[N2];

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
static COLD_FN void sect_new(sect_t *v, uint32_t n, float lg, float wait, float pan, float wide)
{
    uint32_t i;
    v->on = 1;
    v->lg = v->to = lg;
    v->wait = wait;
    v->slow = v->env = 0.0f;                               /* (amp is left: whatever this one still played is let down in a block, not dropped) */
    if (v->amp > 1e-5f)
        v->wait = 0.0f;
    for (i = 0; i < n; i++) {
        float p = n > 1u ? (float)i / (float)(n - 1u) * 2.0f - 1.0f : 0.0f;
        v->ph[i] = rnd();
        v->det[i] = (2.0f * unit() - 1.0f) * 0.0056f;      /* ten cents either way: many of them */
        v->vib[i] = unit();
        v->vr[i] = span(4.4f, 6.1f);
        v->pan[i] = fm_clampf(pan + wide * p + 0.1f * (unit() - 0.5f), -0.95f, 0.95f);
    }
}
/* a part takes its next note: a fresh one, begun as the last is let go. Nobody ever slides */
static void next_note(sect_t *v, uint32_t *now, uint32_t n, float lg, float wait, float pan, float wide)
{
    uint32_t i, best = (*now + 1u) % NVO;
    float lo = 9.0f;
    if (v[*now].on == 1 && fm_fabsf(v[*now].to - lg) < 0.012f) {
        v[*now].to = lg;                                   /* the same note, a hair's breadth away: it leans over */
        return;
    }
    for (i = 0; i < NVO; i++)
        if (i != *now && (!v[i].on || v[i].env < lo)) {
            lo = v[i].on ? v[i].env : -1.0f;
            best = i;
        }
    if (v[*now].on)
        v[*now].on = v[*now].wait > 0.0f && v[*now].env <= 0.0f ? 0 : 2;
    *now = best;
    sect_new(&v[best], n, lg, wait, pan, wide);
}
/* ---- the score ---- */
static uint32_t rich(void) { return D.loud > 0.62f ? 3u : D.loud > 0.35f ? 4u : 5u; }        /* the louder, the plainer: fifths and thirds carry */
static void eden_chord(void)
{
    static const float SEAT[NPART] = {0.40f, 0.55f, 0.15f, -0.30f, -0.65f, -0.45f};
    uint32_t i, j, sum = 0, was = D.qual, pick, n;
    D.chords++;
    if (D.chords > 1u) {
        for (i = 0; i < 9u; i++)
            sum += GO[was][i];
        pick = (rnd() >> 8) % sum;
        for (i = 0; pick >= GO[was][i]; i++)
            pick -= GO[was][i];
        D.qual = i;
    }
    if ((D.scene == TUTTI || D.scene == SOLO) && D.bar == 0u)
        D.qual = D.scene == TUTTI ? 0u : (rnd() >> 9) % 3u;                    /* (home, when it matters) */
    n = CHORD[D.qual].n < rich() ? CHORD[D.qual].n : rich();
    for (i = 0; i < NPART; i++) {
        float mid = MIDDLE[i] + (i > 2u ? 0.42f * D.loud : 0.0f), best = 99.0f, is = mid, from = D.part[i];
        for (j = 0; j < n; j++) {
            float t = tone_lg(j), c, o;
            uint32_t k;
            if ((i == 0u && j) || (i == 1u && j > 1u))
                break;                                     /* the basses stand on the root, the cellos keep it open: nothing thick down there */
            t += fm_floorf(mid - t + 0.5f);
            for (o = -1.0f; o < 2.0f; o += 1.0f) {
                c = 0.8f * fm_fabsf(t + o - from) + fm_fabsf(t + o - mid) + 0.10f * unit();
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
            tell(0u, S()->root * fm_exp2f(is), 0.30f + 0.6f * D.loud, 120.0f);
        }
        D.part[i] = is;
        next_note(D.st[i], &D.sn[i], NPLY, is, i ? 0.05f * unit() : 0.0f, SEAT[i], 0.30f);
        if (i >= NPART - NCHO)
            next_note(D.ch[i - (NPART - NCHO)], &D.cn[i - (NPART - NCHO)], NSING, is, 0.1f * unit(), (float)i * 0.45f - 1.8f, 0.5f);
    }
    for (i = 0; i < NBR; i++) {                             /* the brass: the same chord, closer together and lower */
        float at = near_tone(1.65f + 0.44f * (float)i + 0.12f * D.loud, i ? 0u : 0u);
        if (i && at < D.br[i - 1u][D.bn[i - 1u]].to + 0.1f)
            at = near_tone(at + 0.35f, 0u);
        next_note(D.br[i], &D.bn[i], 2u, at, 0.04f * unit(), 0.62f - 0.36f * (float)i, 0.12f);
    }
}
static COLD_FN void theme_new(void)                                /* a tune: a bar, the bar answered, somewhere else, and home */
{
    static const uint8_t CELL[7][6] = {{0, 6, 8, 16, 0, 0}, {0, 8, 12, 16, 0, 0}, {0, 4, 8, 16, 0, 0}, {0, 6, 8, 12, 16, 0}, {0, 4, 6, 8, 16, 0}, {0, 12, 16, 0, 0, 0}, {0, 3, 6, 8, 12, 16}};
    uint32_t b, i, k[4];
    int32_t at = 0;
    k[0] = (rnd() >> 9) % 7u;
    k[1] = unit() < 0.6f ? k[0] : (rnd() >> 9) % 7u;
    k[2] = (k[0] + 1u + (rnd() >> 9) % 6u) % 7u;
    k[3] = unit() < 0.5f ? 5u : 1u;
    for (b = 0; b < 4u; b++) {
        static const int8_t GOAL[4] = {2, 4, 6, 0};
        for (i = 0; i < 16u; i++)
            D.theme[b][i] = 127;
        for (i = 0; i < 6u && (CELL[k[b]][i] < 16u) && (i == 0u || CELL[k[b]][i]); i++) {
            int32_t jump = i == 0u && b ? (GOAL[b] - at) : unit() < 0.24f ? (at < GOAL[b] ? 3 : -3) : (at < GOAL[b] || (at == GOAL[b] && unit() < 0.5f) ? 1 : -1);
            at += jump;
            at = at > 8 ? 8 : at < -4 ? -4 : at;
            if (b == 1u && k[1] == k[0] && i < 2u)
                at = D.theme[0][CELL[k[0]][i]] + (i ? 0 : 1);       /* (the answer begins as the question did, a step up) */
            D.theme[b][CELL[k[b]][i]] = (int8_t)at;
        }
    }
    for (i = 0; i < 16u; i++)                               /* and what the short bows do under it */
        D.drive[i] = (uint8_t)(i % 4u == 0u ? 1u : unit() < 0.72f ? 2u + (rnd() >> 9) % 4u : 0u);
}
/* who can have the theme: how many of them, how bright soft and loud, how soon they speak, vibrato, where they sit, where their middle is, how loud */
typedef struct { uint8_t n, reed; float lo, hi, rise, fall, vib, pan, mid, level; } who_t;
enum { VIOLINS, HORNS, TRUMPETS, CELLOS, FLUTE, OBOE, NWHO };
static const who_t WHO[NWHO] = {
    {5, 0, 0.55f, 1.70f, 0.20f, 0.34f, 0.0046f, -0.45f, 3.42f, 0.30f}, {3, 0, 0.10f, 0.95f, 0.17f, 0.34f, 0.0012f, 0.40f, 2.55f, 0.36f}, {3, 0, 0.50f, 2.10f, 0.11f, 0.26f, 0.0022f, 0.15f, 3.30f, 0.22f},
    {4, 0, 0.45f, 1.20f, 0.20f, 0.36f, 0.0050f, 0.45f, 2.40f, 0.34f}, {1, 0, 0.02f, 0.10f, 0.15f, 0.22f, 0.0050f, -0.15f, 3.75f, 0.52f}, {1, 1, 0.55f, 0.90f, 0.10f, 0.18f, 0.0045f, 0.10f, 3.25f, 0.42f},
};
static float scale_near(float lg)                          /* the nearest note of the key that doesn't rub against the chord */
{
    static const uint8_t IN[7] = {0, 2, 4, 5, 7, 9, 11};
    float best = 9.0f, is = lg;
    uint32_t i, j;
    for (i = 0; i < 7u; i++) {
        float t = D.key + (float)IN[i] * (1.0f / 12.0f), d;
        int rubs = 0;
        for (j = 0; j < 3u; j++) {
            d = t - tone_lg(j);
            d = fm_fabsf(d - fm_floorf(d + 0.5f));
            rubs |= d > 0.03f && d < 0.10f;
        }
        t += fm_floorf(lg - t + 0.5f);
        if (!rubs && fm_fabsf(t - lg) < best) {
            best = fm_fabsf(t - lg);
            is = t;
        }
    }
    return is;
}
static void line_note(line_t *l, float at, float vel)
{
    const who_t *w = &WHO[l->who];
    uint32_t next = l->now ^ 1u;
    if (l->v[l->now].on)
        l->v[l->now].on = 2;
    l->now = next;
    sect_new(&l->v[next], w->n, at, 0.0f, w->pan, 0.22f);
    l->level = vel;
}
static void line_off(line_t *l) { if (l->v[l->now].on) l->v[l->now].on = 2; }
static void line_who(line_t *l, uint32_t who)              /* handed to somebody else, between notes */
{
    line_off(l);
    l->who = who;
}
static void next_scene(uint32_t s)
{
    static const uint8_t BARS[5] = {4, 8, 3, 8, 8};
    D.scene = s;
    D.bar = 0;
    D.bars = BARS[s];
    if (s == RISE && !D.turns)
        D.bars = 2u;                                       /* (it doesn't keep you waiting) */
    if (s == SOLO) {                                       /* the light changes: another key, a third away; and now and then another tune */
        static const int8_t BY[4] = {4, 3, -4, -3};
        D.key += (float)BY[(rnd() >> 9) & 3u] * (1.0f / 12.0f);
        while (D.key > 0.42f) D.key -= 1.0f;
        while (D.key < -0.5f) D.key += 1.0f;
        D.turns++;
        if (D.turns > 1u && (D.turns & 1u))
            theme_new();
        line_who(&D.line[0], FLUTE + ((rnd() >> 9) & 1u) - (unit() < 0.4f ? 2u : 0u));        /* flute, oboe; or horns, trumpets' places taken by cellos */
        if (D.line[0].who == TRUMPETS)
            D.line[0].who = CELLOS;
    } else if (s == DRIVE) {
        line_who(&D.line[0], unit() < 0.65f ? VIOLINS : CELLOS);
        line_who(&D.line[1], HORNS);
    } else if (s == TUTTI) {
        line_who(&D.line[0], VIOLINS);
        line_who(&D.line[1], TRUMPETS);
        D.clash = 1.0f;
        bursts++;
    } else if (s == REST)
        line_who(&D.line[0], HORNS);
}
static void stroke(float amp) { D.hit = fm_minf(D.hit + amp, 1.3f); }
static void harp(float lg, float amp, float secs, float bright, uint32_t mul, float side, uint32_t wait);
static void score(void)                                    /* once a sixteenth */
{
    uint32_t s = D.step & 15u, b;
    float t;
    if (s == 0u) {
        if (D.step) {
            D.bar++;
            if (D.bar >= D.bars)
                next_scene(D.scene == RISE ? TUTTI : D.scene == TUTTI ? REST : D.scene == REST ? SOLO : D.scene == SOLO ? DRIVE : RISE);
        }
        if (D.scene != RISE || !(D.bar & 1u))
            eden_chord();
    }
    b = D.bar & 3u;
    /* the theme, by whoever has it */
    if (D.scene != RISE) {
        int32_t deg = D.theme[b][s];
        if (D.scene == REST)
            deg = D.bar == 1u && s < 12u ? D.theme[0][s] : 127;                /* only its first bar, far off */
        if (deg != 127) {
            float mid = WHO[D.line[0].who].mid + 0.18f * D.loud, want = mid + (float)deg * (1.72f / 12.0f), at = s % 8u ? scale_near(want) : near_tone(want, 0u), amp = (s % 8u ? 0.85f : 1.0f) * span(0.93f, 1.0f);
            line_note(&D.line[0], at, amp);
            tell(2u, S()->root * fm_exp2f(at), 0.35f + 0.6f * D.loud, 0.5f);
            if (D.scene == TUTTI) {                        /* an octave below them, the trumpets */
                float low = at;
                while (low > WHO[TRUMPETS].mid + 0.42f)
                    low -= 1.0f;
                line_note(&D.line[1], low, amp);
            }
        } else if (D.scene == REST && D.bar > 1u && s == 0u)
            line_off(&D.line[0]);
        if (D.scene == DRIVE && (s == 0u || s == 8u) && D.bar > 1u)              /* horns, against it: long notes that lean the other way */
            line_note(&D.line[1], near_tone(WHO[HORNS].mid + (s ? 0.22f : -0.1f) + 0.12f * (float)b, 1u), 0.75f);
    } else if (s == 0u && D.bar == 0u) {
        line_off(&D.line[0]);
        line_off(&D.line[1]);
    }
    /* the short bows */
    if ((D.scene == DRIVE || D.scene == TUTTI || (D.scene == RISE && D.turns)) && D.drive[s] && unit() < 0.4f + 0.6f * crowd()) {
        uint32_t j = D.drive[s] - 1u, n = CHORD[D.qual].n > 3u ? 3u : CHORD[D.qual].n;
        float v = 0.055f * (0.45f + 0.75f * D.loud) * (s % 4u ? 0.72f : 1.0f);
        t = tone_lg(j % n);
        t += fm_floorf(2.0f - t + 0.5f) + (float)(j / n);
        harp(t, v, 0.16f, 1.5f, 0u, 0.42f, (rnd() >> 8) % 60u);
        harp(t + 0.0024f, v, 0.17f, 1.5f, 0u, 0.62f, (rnd() >> 8) % 100u);
        harp(t + (s % 4u ? 0.0f : 1.0f) - 0.002f, 0.8f * v, 0.15f, 1.5f, 0u, -0.45f, (rnd() >> 8) % 100u);
    }
    /* the drums */
    if (D.scene == TUTTI && (s == 0u || (s == 8u && (b & 1u)) || (b == 3u && s >= 12u)))
        stroke(s ? 0.55f : 0.95f);
    if (D.scene == DRIVE && D.bar >= 4u && s == 0u)
        stroke(0.45f);
    D.roll = D.scene == RISE ? ((float)(D.bar * 16u + s) + 1.0f) / (float)(D.bars * 16u) : D.scene == TUTTI && D.bar == 7u ? 0.15f * (float)s * 0.06f : 0.0f;
    /* the harp runs up into it */
    if (D.scene == RISE && D.bar + 1u == D.bars && s == 0u && D.turns) {
        D.run = 26u;
        D.run_k = 0;
    }
    if (D.scene == SOLO && b == 1u && s == 8u && unit() < 0.6f) {
        D.run = 8u;
        D.run_k = 6;
    }
    /* how big it is by now */
    t = ((float)(D.bar * 16u + s)) / (float)(D.bars * 16u);
    D.want = D.scene == RISE ? (D.turns ? 0.50f : 0.18f) + (D.turns ? 0.42f : 0.70f) * t : D.scene == TUTTI ? 1.0f - 0.12f * (b == 0u && D.bar == 4u ? 1.0f : 0.0f) : D.scene == REST ? 0.30f - 0.16f * t : D.scene == SOLO ? 0.24f + 0.12f * t : 0.38f + 0.24f * t;
    D.step++;
}
static COLD_FN void eden_born(void)
{
    uint32_t i;
    clear(&D, sizeof D);
    for (i = 0; i < 4u * SN_TAB; i++) {
        const float *t = &saw[i / SN_TAB][i % SN_TAB];
        D.wv[i / SN_TAB][2u * (i % SN_TAB)] = t[0];
        D.wv[i / SN_TAB][2u * (i % SN_TAB) + 1u] = (t[1] - t[0]) * FRAC;
    }
    D.key = 0.0f;
    for (i = 0; i < NPART; i++)
        D.part[i] = MIDDLE[i];
    for (i = 0; i < 4u; i++)
        wander_init(&D.sec[i], 29.0f);
    wander_init(&D.woo, 7.0f);
    theme_new();
    next_scene(RISE);
    D.clash = 0.0f;
    D.loud = 0.1f;
    for (i = 0; i < N; i++)
        send_l[i] = send_r[i] = 0.0f;
}
/* a note of a part: its players, a bow's (or a throat's) slow beginning, and through two gentle poles: dull when soft, open when not */
#define LOOK2(ph_) (w[(ph_) >> 23 << 1] + w[((ph_) >> 23 << 1) + 1u] * (float)(int32_t)((ph_) & 0x7FFFFFu))
static void sect_run(sect_t *v, uint32_t n, float level, float open, float rise, float fall, float woo, float vdep, const float *wave, float *L, float *R, uint32_t len)
{
    static float a[N2], b[N2];
    const float often = len == N ? 2.0f : 1.0f;            /* (N: at half the rate, for what has no top) */
    float hz, amp0 = v->amp, d, c, l0 = v->lp[0], l1 = v->lp[1], r0 = v->lp[2], r1 = v->lp[3], gl[2], gr[2], last = 1.0f;
    const float *w;
    uint32_t i, p, inc[2], ph[2];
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
    if (v->on == 2 && v->env < 0.0015f) {
        v->on = 0;
        return;
    }
    v->lg += (v->to - v->lg) * (DT / 1.2f);
    hz = S()->root * fm_exp2f(v->lg + woo);
    w = D.wv[(uint32_t)((wave ? wave : bow_wave(S()->root * fm_exp2f(v->to))) - saw[0]) / (SN_TAB + 1u)];
    if (n == NPLY && !wave) {                               /* when everybody plays, nobody hears the fifth: he rests, and the others lean in */
        last = fm_clampf((0.74f - D.loud) * 6.0f, 0.0f, 1.0f);
        level *= 1.0f + 0.118f * (1.0f - last);
        n -= last <= 0.0f;
    }
    v->amp = v->env * level * fm_minf(1.0f, 520.0f / hz + 0.25f);
    for (i = 0; i < len; i++)
        a[i] = b[i] = 0.0f;
    for (p = 0; p < n; p += 2u) {                           /* two players at a time: what they share is fetched and put back once */
        uint32_t k, two = p + 1u < n;
        for (k = 0; k <= two; k++) {
            const uint32_t q_ = p + k;
            gl[k] = 0.5f - 0.42f * v->pan[q_];
            gr[k] = 0.5f + 0.42f * v->pan[q_];
            if (trembling > 0.01f && !wave) {               /* the bow going to and fro as fast as it can, nobody together */
                float q = 1.0f - trembling * (0.5f + 0.5f * isin((uint32_t)(v->vib[q_] * 65536.0f) << 17));
                gl[k] *= q;
                gr[k] *= q;
            }
            if (q_ == NPLY - 1u) {
                gl[k] *= last;
                gr[k] *= last;
            }
            v->vib[q_] += v->vr[q_] * DT;
            v->vib[q_] -= fm_floorf(v->vib[q_]);
            inc[k] = (uint32_t)(hz * (1.0f + v->det[q_] + vdep * v->env * isin((uint32_t)(v->vib[q_] * 65536.0f) << 16)) * turn * 0.5f * often);
            ph[k] = v->ph[q_];
        }
        if (two) {
            const float la = gl[0], lb = gl[1], ra = gr[0], rb = gr[1];
            const uint32_t ia = inc[0], ib = inc[1];
            uint32_t pa = ph[0], pb = ph[1];
            for (i = 0; i < len; i++) {
                const float x = LOOK2(pa), y = LOOK2(pb);
                pa += ia;
                pb += ib;
                a[i] += x * la + y * lb;
                b[i] += x * ra + y * rb;
            }
            v->ph[p] = pa;
            v->ph[p + 1u] = pb;
        } else {
            const float la = gl[0], ra = gr[0];
            const uint32_t ia = inc[0];
            uint32_t pa = ph[0];
            for (i = 0; i < len; i++) {
                const float x = LOOK2(pa);
                pa += ia;
                a[i] += x * la;
                b[i] += x * ra;
            }
            v->ph[p] = pa;
        }
    }
    c = (hz * 1.6f + 260.0f + open * (0.30f + 0.70f * v->env * v->env) * 4200.0f) * (FM_TWO_PI / SR2) * often;
    c = fm_clampf(c / (1.0f + c), 0.02f, 0.9f);
    d = (v->amp - amp0) * (1.0f / (float)N2) * often;
    for (i = 0; i < len; i++) {
        amp0 += d;
        l0 += (a[i] * amp0 - l0) * c;
        l1 += (l0 - l1) * c;
        r0 += (b[i] * amp0 - r0) * c;
        r1 += (r0 - r1) * c;
        L[i] += l1;
        R[i] += r1;
    }
    v->lp[0] = l0; v->lp[1] = l1; v->lp[2] = r0; v->lp[3] = r1;
}
#undef LOOK2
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
        p->a = fm_flush(a);
        p->b = b;
        p->ph = ph;
    }
}
static void drums(float *L, float *R)                      /* timpani: one skin, four of its ways to shake; and a cymbal, from nothing, up into it */
{
    static const float WAY[4] = {1.0f, 1.504f, 1.99f, 2.44f}, FALL[4] = {0.75f, 0.60f, 0.34f, 0.22f}, HOW[4] = {1.0f, 0.62f, 0.34f, 0.24f};
    float hz, push, k[4], up_, c0 = D.cy[2], c1;
    uint32_t i, m, inc[4];
    if (D.roll > 0.0f) {                                    /* a roll: two sticks, never quite even */
        D.roll_t -= DT;
        if (D.roll_t <= 0.0f) {
            D.roll_t += span(0.060f, 0.078f);
            stroke((0.02f + 0.13f * D.roll * D.roll) * span(0.7f, 1.0f));
        }
    }
    D.dph_lg = D.part[0] < 0.75f ? D.part[0] + 1.0f : D.part[0];
    hz = S()->root * fm_exp2f(D.dph_lg);
    hz = hz > 135.0f ? hz * 0.5f : hz;
    for (m = 0; m < 4u; m++) {
        inc[m] = (uint32_t)(hz * WAY[m] * turn * 0.5f);
        k[m] = fm_expf(-1.0f / (FALL[m] * SR2));
    }
    /* the cymbal swells through the last two bars of the rise, and is let ring */
    c1 = D.scene == RISE && D.roll > 0.45f ? (D.roll - 0.45f) * (D.roll - 0.45f) * 0.20f : 0.0f;
    if (D.clash > 0.0f) {
        c1 = 0.055f * D.clash;
        D.clash *= 1.0f - DT / 0.85f;
        D.clash = D.clash < 0.003f ? 0.0f : D.clash;
    }
    c1 *= ALONE(6);
    D.cy[2] = c0 + (c1 - c0) * 0.25f;
    push = D.hit;
    up_ = 1.0f - fm_expf(-1.0f / (0.0035f * SR2));
    for (i = 0; i < N2; i++) {
        float x = 0.0f, n, a, h = push * up_;
        push -= h;
        for (m = 0; m < 4u; m++) {
            D.drum[m] = D.drum[m] * k[m] + h * HOW[m];
            x += D.drum[m] * isin(D.dp[m]);
            D.dp[m] += inc[m];
        }
        x *= 0.21f * ALONE(6);
        n = (float)(int32_t)rnd() * (1.0f / 2147483648.0f);
        D.cy[0] += (n - D.cy[0]) * 0.72f;                   /* (only the top of it) */
        a = n - D.cy[0];
        D.cy[1] += (a - D.cy[1]) * 0.55f;
        c0 += (D.cy[2] - c0) * 0.02f;
        n = D.cy[1] * c0;
        L[i] += x * 0.95f + n;
        R[i] += x * 1.05f + n * 0.8f;
    }
    D.hit = push < 1e-6f ? 0.0f : push;
    for (m = 0; m < 4u; m++)
        D.drum[m] = fm_flush(D.drum[m]);
}
static OWN_FN void eden(void)
{
    static float cl[N2], cr[N2];
    const shell_t *s = S();
    uint32_t i, j, k;
    float woo, open, sec[4], full, big, dry;
    if (tick)
        score();
    D.loud += (D.want - D.loud) * (DT / (D.scene == TUTTI ? 0.35f : D.scene == REST ? 1.6f : 0.9f));
    big = D.loud * D.loud;
    trembling = D.scene == RISE && D.turns ? fm_minf(0.75f, trembling + DT * 0.6f) : fm_maxf(0.0f, trembling - DT * 1.2f);
    woo = 0.0010f * wander(&D.woo) + 0.0025f * drift * wander(&D.woo);
    for (i = 0; i < 4u; i++)
        sec[i] = faded(4u + i, 0.94f + 0.12f * wander(&D.sec[i]));
    full = fm_minf(1.0f, E.age * 0.7f);
    for (i = 0; i < N2; i++)
        ed_l[i] = ed_r[i] = es_l[i] = es_r[i] = cl[i] = cr[i] = body_l[i] = body_r[i] = 0.0f;
    /* the strings */
    open = (0.34f + 1.20f * D.loud) * (0.85f + 0.3f * s->bright);
    for (i = 0; i < NPART; i++) {
        static const float LEVEL[NPART] = {0.46f, 0.38f, 0.29f, 0.26f, 0.24f, 0.17f};
        float lv = LEVEL[i] * full * (0.40f + 0.72f * D.loud) * sec[i < 2u ? 0 : 1] * 0.30f * (i == 5u ? fm_minf(1.0f, 0.25f + D.loud) : 1.0f) * ALONE(0);
        for (j = 0; j < NVO; j++)
            sect_run(&D.st[i][j], NPLY, lv, open, D.loud > 0.5f ? 0.28f : 0.75f, 0.60f, woo, 0.0036f, 0, body_l, body_r, N2);
    }
    /* the brass: what makes them brass is that they brighten as they swell */
    if (big > 0.05f)
        for (i = 0; i < NBR; i++)
            for (j = 0; j < NVO; j++)
                sect_run(&D.br[i][j], 2u, 0.22f * ALONE(1) * full * sec[2] * (big - 0.05f), 0.10f + 1.55f * big, 0.24f, 0.45f, woo, 0.0008f, 0, es_l, es_r, N2);
    /* the theme */
    for (i = 0; i < 2u; i++) {
        const who_t *w = &WHO[D.line[i].who];
        for (j = 0; j < NVO; j++)
            sect_run(&D.line[i].v[j], w->n, 0.74f * w->level * D.line[i].level * ALONE(4) * full * sec[2] * (0.55f + 0.62f * D.loud) * (i ? 0.75f : 1.0f), mix(w->lo, w->hi, D.loud), w->rise, w->fall, woo, w->vib,
                     w->reed ? saw[2] : D.line[i].who == FLUTE ? saw[3] : 0, w->n > 3u ? body_l : es_l, w->n > 3u ? body_r : es_r, N2);
    }
    /* wood: a string section is heard through its boxes, and the edge of the bow over them */
    {
        svfc_t c0 = svf_set(480.0f, 1.1f), c1 = svf_set(2500.0f, 1.3f);
        for (k = 0; k < 2u; k++) {
            float *x = k ? body_r : body_l, *o = k ? ed_r : ed_l;
            svf_t f0 = D.bf[k][0], f1 = D.bf[k][1];
            for (i = 0; i < N2; i++)
                o[i] += x[i] * 0.72f + svf_bp(&f0, &c0, x[i]) * 0.35f + svf_bp(&f1, &c1, x[i]) * 1.10f;
            D.bf[k][0] = f0;
            D.bf[k][1] = f1;
        }
    }
    /* the choir, only when everybody is in: one great "ah", behind */
    if (big > 0.30f) {
        static const float HZ[3] = {740.0f, 1180.0f, 2800.0f}, G[3] = {0.9f, 0.8f, 0.5f};
        for (i = 0; i < NCHO; i++)
            for (j = 0; j < NVO; j++)
                sect_run(&D.ch[i][j], NSING, 0.40f * ALONE(2) * full * sec[3] * (big - 0.30f), 0.9f, 0.7f, 0.9f, woo, 0.0040f, 0, cl, cr, N);
        for (k = 0; k < 2u; k++) {                          /* (sung at half the rate: no throat of theirs goes higher than that; what is between is between) */
            float *x = k ? cr : cl, *o = k ? es_r : es_l, next = x[N - 1u];
            for (i = N; i--;) {
                const float was_ = i ? x[i - 1u] : D.cl_was[k];
                x[2u * i + 1u] = x[i];
                x[2u * i] = 0.5f * (was_ + x[i]);
            }
            D.cl_was[k] = next;
            for (j = 0; j < 3u; j++) {
                svfc_t c = svf_set(HZ[j] * (k ? 1.03f : 0.97f), 3.4f + 2.0f * (float)j);
                svf_t f = D.cf[k][j];
                for (i = 0; i < N2; i++)
                    o[i] += svf_bp(&f, &c, x[i]) * G[j];
                D.cf[k][j] = f;
            }
        }
    }
    /* the harp's run */
    if (D.run && half) {
        uint32_t n = 3u, o = (uint32_t)D.run_k / n, t = (uint32_t)D.run_k % n;
        float q[3], x;
        for (i = 0; i < n; i++) {                           /* its notes, sorted into one octave */
            q[i] = tone_lg(i);
            q[i] -= fm_floorf(q[i] - D.key);
        }
        for (i = 1; i < n; i++)
            for (j = i; j && q[j] < q[j - 1u]; j--) {
                x = q[j]; q[j] = q[j - 1u]; q[j - 1u] = x;
            }
        if (o < 5u)
            harp(1.0f + q[t] + (float)o + (D.key < 0.0f ? 1.0f : 0.0f), 0.085f * (0.6f + 0.6f * D.loud), 0.50f - 0.05f * (float)o, 0.75f, 0u, fm_clampf((float)D.run_k * 0.09f - 0.8f, -0.9f, 0.9f), 0u);
        D.run_k++;
        D.run--;
    }
    harps();
    drums(es_l, es_r);
    /* and the lowest root, in each ear by itself, a beat apart: the drone's own trick, very quiet */
    if (fm_fabsf(D.part[0] - D.ped_lg) > 1e-4f) {
        D.ped_on -= DT / 1.0f;
        if (D.ped_on <= 0.0f) {
            D.ped_on = 0.0f;
            D.ped_lg = D.part[0];
        }
    } else
        D.ped_on = fm_minf(1.0f, D.ped_on + DT / 1.5f);
    /* out: a big hall, the louder the more of it */
    dry = 0.36f + 0.10f * D.loud;
    for (i = 0; i < N; i++) {
        float a = ed_l[2u * i] + ed_l[2u * i + 1u], b = ed_r[2u * i] + ed_r[2u * i + 1u], c = es_l[2u * i] + es_l[2u * i + 1u], d = es_r[2u * i] + es_r[2u * i + 1u];
        send_l[i] = (a * dry + c * 0.46f) * 0.66f;
        send_r[i] = (b * dry + d * 0.46f) * 0.66f;
    }
    for (i = 0; i < N2; i++) {
        air_l[i] = (ed_l[i] * 1.75f + es_l[i] * 1.45f) * 0.66f;
        air_r[i] = (ed_r[i] * 1.75f + es_r[i] * 1.45f) * 0.66f;
    }
    E.sync += (0.25f + 0.65f * D.loud - E.sync) * (DT / 2.0f);
}
static void eden_twin(float *L, float *R, float left)
{
    float hz = S()->root * fm_exp2f(D.ped_lg + 1.0f), v = 0.045f * left * ALONE(5) * smooth(D.ped_on) * fm_minf(1.0f, E.age * 0.05f) * (0.7f + 0.3f * E.tide);
    D.ped[0].inc = (uint32_t)(hz * turn);
    D.ped[1].inc = D.ped[0].inc + E.beat_inc;
    osc_to(&D.ped[0], v, 0.0f);
    osc_to(&D.ped[1], 0.0f, v);
    osc_run(&D.ped[0], sn_sin, L, R);
    osc_run(&D.ped[1], sn_sin, L, R);
}
#undef D
#endif
