/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: a seed grows into a shell. Runs in the main loop, never in the audio. */
#include "snail.h"
#include "fastmath.h"

typedef struct { uint32_t s; } dice_t;
static uint32_t roll(dice_t *d)
{
    uint32_t x = d->s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    d->s = x;
    return x * 2654435761u;
}
static uint32_t pick(dice_t *d, uint32_t n) { return (roll(d) >> 8) % n; }
static float unit(dice_t *d) { return (float)(roll(d) >> 8) * (1.0f / 16777216.0f); }
static float span(dice_t *d, float a, float b) { return a + (b - a) * unit(d); }

/* The tunings. Whole-number ratios fuse with the drone: their beats are slow or none, so the ear stops sorting notes
 * and hears one thing. Each family is a different light; a shell keeps five to seven of its steps. */
static const float FAMILY[6][8] = {
    {1.0f, 9.0f / 8.0f, 5.0f / 4.0f, 11.0f / 8.0f, 3.0f / 2.0f, 13.0f / 8.0f, 7.0f / 4.0f, 15.0f / 8.0f},   /* harmonics 8-15 */
    {1.0f, 9.0f / 8.0f, 7.0f / 6.0f, 4.0f / 3.0f, 3.0f / 2.0f, 14.0f / 9.0f, 7.0f / 4.0f, 0.0f},            /* sevens: dark, wide */
    {1.0f, 8.0f / 7.0f, 6.0f / 5.0f, 4.0f / 3.0f, 3.0f / 2.0f, 8.0f / 5.0f, 16.0f / 9.0f, 0.0f},            /* the ladder upside down */
    {1.0f, 9.0f / 8.0f, 4.0f / 3.0f, 3.0f / 2.0f, 27.0f / 16.0f, 16.0f / 9.0f, 0.0f, 0.0f},                 /* fifths: open */
    {1.0f, 12.0f / 11.0f, 11.0f / 9.0f, 4.0f / 3.0f, 3.0f / 2.0f, 18.0f / 11.0f, 11.0f / 6.0f, 0.0f},       /* elevens: between major and minor */
    {1.0f, 10.0f / 9.0f, 5.0f / 4.0f, 4.0f / 3.0f, 3.0f / 2.0f, 5.0f / 3.0f, 15.0f / 8.0f, 0.0f},           /* fives: warm */
};

static const char *const SY_A[20] = {"OLU", "MERI", "VAHN", "NAUTI", "ILA", "SOMA", "UMBRI", "HELI", "THUL", "ORRA",
                                     "LIMA", "COCH", "MURE", "AEO", "NACRE", "WHOR", "SILT", "TIDA", "ECHI", "LULLA"};
static const char *const SY_B[20] = {"NE", "RIS", "UM", "LUS", "THEA", "MIR", "ONA", "VEL", "DRIN", "SHA",
                                     "LEA", "X", "RA", "NOX", "LIS", "MU", "TOR", "WEN", "IA", "ZEN"};

static void add_word(char *d, uint32_t max, const char *s)
{
    uint32_t n = 0;
    while (d[n])
        n++;
    while (*s && n + 1u < max)
        d[n++] = *s++;
    d[n] = 0;
}

/* a wave of its own: the shell's harmonics, their weights drawn round a slope, all in different phases (no edges) */
static void grow_wave(float *t, dice_t *d, uint32_t top, float slope)
{
    uint32_t h, i;
    float sum = 0.0f, g;
    for (i = 0; i <= SN_TAB; i++)
        t[i] = 0.0f;
    for (h = 1; h <= top; h++) {
        float a = fm_powf((float)h, -slope) * (h == 1u ? 1.0f : span(d, 0.25f, 1.25f));
        uint32_t p = pick(d, SN_TAB);
        if ((h == 11u || h == 13u) || (h == 7u && slope > 1.5f))
            a *= 0.4f;                    /* the ladder's sourest rungs, further back */
        sum += a * a;
        for (i = 0; i < SN_TAB; i++)
            t[i] += a * sn_sin[(h * i + p) % SN_TAB];
    }
    g = 1.0f / fm_sqrtf(sum);             /* every wave as strong as a sine */
    for (i = 0; i < SN_TAB; i++)
        t[i] *= g;
    t[SN_TAB] = t[0];
}

void shell_grow(shell_t *s, uint32_t seed)
{
    static const uint32_t RINGS[9] = {13, 17, 19, 23, 29, 31, 37, 41, 43};   /* primes: they meet only after hours */
    static const uint32_t FOOT[6] = {5, 7, 8, 9, 11, 13};
    dice_t d;
    uint32_t i, j, lead, second;
    d.s = seed * 747796405u + 2891336453u;
    if (!d.s)
        d.s = 1u;
    for (i = 0; i < 6u; i++)
        roll(&d);
    s->seed = seed;
    s->name[0] = 0;
    add_word(s->name, sizeof s->name, SY_A[pick(&d, 20)]);
    add_word(s->name, sizeof s->name, SY_B[pick(&d, 20)]);

    s->root = 44.0f * fm_exp2f(unit(&d) * 0.54f);      /* not on any piano's grid */
    s->family = pick(&d, 6);
    do {
        s->ndeg = 0;
        for (i = 0; i < 8u; i++) {
            float r = FAMILY[s->family][i];
            /* the fifth always; a few of the others left out (five steps at least), so two shells of one family differ */
            int keep = i == 0u || (r > 1.49f && r < 1.51f) || unit(&d) < 0.78f;
            if (r > 0.0f && keep)
                s->deg[s->ndeg++] = fm_log2f(r);
        }
    } while (s->ndeg < 5u);
    for (i = s->ndeg; i < 8u; i++)
        s->deg[i] = 0.0f;

    s->beat_to = span(&d, 4.0f, 5.3f);                 /* theta: where the drums of trance sit (4-4.5) and a little over */
    s->breath_to = span(&d, 5.3f, 6.3f);               /* round 0.1 Hz, the heart's own resonance */

    /* who leads: one organ in front, another beside it, the rest behind */
    for (i = 0; i < NORG; i++)
        s->w[i] = span(&d, 0.25f, 0.6f);
    lead = pick(&d, NORG);
    do
        second = pick(&d, NORG);
    while (second == lead);
    {   /* the air never leads (the owner, v0.3: barely there, underneath): its turn goes to another, by the seed alone,
         * so every other thing about a shell stays as it was */
        static const uint32_t INSTEAD[4] = {O_THREAD, O_WELL, O_BLOOM, O_TRAIL};
        uint32_t *who = lead == O_AIR ? &lead : second == O_AIR ? &second : 0;
        if (who) {
            i = (seed >> 7) & 3u;
            if (INSTEAD[i] == (who == &lead ? second : lead))
                i = (i + 1u) & 3u;
            *who = INSTEAD[i];
        }
    }
    s->w[lead] = 1.0f;
    s->w[second] = span(&d, 0.75f, 0.95f);
    s->w[O_SWARM] = fm_maxf(s->w[O_SWARM], 0.6f);      /* the drone is the ground: always there */
    s->w[O_AIR] = 0.30f + 0.25f * (s->w[O_AIR] - 0.25f);   /* and something always breathes, far off */
    if (lead != O_STEP && second != O_STEP && unit(&d) < 0.3f)
        s->w[O_STEP] = 0.0f;                           /* some shells have no foot */
    if (lead != O_DROPS && second != O_DROPS && unit(&d) < 0.2f)
        s->w[O_DROPS] = 0.0f;
    if (lead == O_WELL)
        s->w[O_WELL] = 0.85f;                          /* (falling for ever is a strong drug: never the whole cup) */
    {   /* the order they wake in: the leader at once, the others a breath or so apart */
        float t = 7.0f;
        for (i = 0; i < NORG; i++)
            s->on[i] = -1.0f;
        s->on[O_SWARM] = 0.0f;
        if (lead != O_SWARM)
            s->on[lead] = 2.5f;
        for (j = 0; j < NORG; j++) {
            i = (pick(&d, NORG) + j) % NORG;
            while (s->on[i] >= 0.0f) {
                uint32_t k, left = 0;
                for (k = 0; k < NORG; k++)
                    left += s->on[k] < 0.0f;
                if (!left)
                    break;
                i = (i + 1u) % NORG;
            }
            if (s->on[i] < 0.0f) {
                s->on[i] = t;
                t += span(&d, 6.0f, 13.0f);
            }
        }
    }
    s->well_rate = 1.0f / span(&d, 75.0f, 150.0f);     /* an octave in one to two and a half minutes */
    s->well_rest = span(&d, 0.7f, 0.97f);
    for (i = 0; i < 3u; i++) {
        int again;
        do {
            s->ring[i] = RINGS[pick(&d, 9)];
            again = 0;
            for (j = 0; j < i; j++)
                again |= s->ring[j] == s->ring[i];
        } while (again);
        s->ring_deg[i] = pick(&d, s->ndeg) + (i == 2u ? s->ndeg : 0u);
    }
    s->foot[0] = FOOT[pick(&d, 6)];
    do
        s->foot[1] = FOOT[pick(&d, 6)];
    while (s->foot[1] == s->foot[0]);
    s->space = span(&d, 7.0f, 15.0f);
    s->damp = span(&d, 0.25f, 0.6f);
    s->bright = span(&d, 0.25f, 0.95f);
    s->spread = span(&d, 0.12f, 0.5f);
    s->tilt = span(&d, -0.8f, 1.2f);
    s->twin = span(&d, 0.6f, 1.0f);
    s->gold = unit(&d) < 0.45f;

    grow_wave(s->tab[0], &d, 5, span(&d, 2.0f, 3.0f));     /* low places: closed, open */
    grow_wave(s->tab[1], &d, 14, span(&d, 0.9f, 1.5f));
    grow_wave(s->tab[2], &d, 2, 2.6f);                     /* high places */
    grow_wave(s->tab[3], &d, 5, span(&d, 1.3f, 2.0f));

    s->hue = roll(&d) >> 24;
    s->hue_span = 40u + pick(&d, 150);
    s->sat = 120u + pick(&d, 110);
    s->ridge[0] = 3u + pick(&d, 9);
    s->ridge[1] = 2u + pick(&d, 6);
    s->slant[0] = (int32_t)pick(&d, 5) - 2;
    s->slant[1] = (int32_t)pick(&d, 7) - 3;
    if (s->slant[1] == s->slant[0])
        s->slant[1] = -s->slant[0] + 1;
    s->turn = roll(&d) >> 31 ? 1 : -1;
}

/* What REC rolls for FX with a shell: its seed decides. Often no tape, now and then no reverb, never neither */
uint32_t shell_sound(uint32_t seed)
{
    uint32_t h = (seed ^ 0x51A115u) * 2654435769u;
    if (((h ^ h >> 13) * 0x297A2D39u >> 9) % 7u == 0u)       /* (one in seven; the rest as they were before it came, so that a shell that is kept keeps its sound, mostly) */
        return SOUND_FATHOM;
    if (((h ^ h >> 11) * 0x5BD1E995u >> 9) % 7u == 0u)       /* (and another) */
        return SOUND_STRATUS;
    if (((h ^ h >> 14) * 0x1B873593u >> 9) % 7u == 0u)
        return SOUND_ADDER;
    if (((h ^ h >> 12) * 0xCC9E2D51u >> 9) % 7u == 0u)
        return SOUND_NIGHT;
    if (((h ^ h >> 10) * 0x85EBCA6Bu >> 9) % 8u == 0u)
        return SOUND_HOLLOW;
    if (((h ^ h >> 9) * 0x9E3779B1u >> 9) % 8u == 0u)
        return SOUND_LIFT;
    if (((h ^ h >> 8) * 0xC2B2AE35u >> 9) % 8u == 0u)
        return SOUND_SHORE;
    if (((h ^ h >> 7) * 0x7FEB352Du >> 9) % 8u == 0u)
        return SOUND_BOOK;
    if (((h ^ h >> 6) * 0xB5297A4Du >> 9) % 4u == 0u)
        return SOUND_RUSH + ((h * 0x68E31DA5u >> 11) % 3u);
    return ((h ^ h >> 15) * 0x2C1B3C6Du >> 16) % SOUND_FATHOM;
}
void shell_fx(uint32_t seed, uint32_t sound, uint8_t *fx)
{
    dice_t d;
    uint32_t i;
    d.s = seed ^ 0x5EA5E11Fu;
    for (i = 0; i < 6u; i++)
        roll(&d);
    fx[FX_SPACE] = pick(&d, 6) == 0u ? 0u : (uint8_t)(18u + pick(&d, 53));      /* (up to 70: past 60 the dry begins to go) */
    fx[FX_SIZE] = (uint8_t)(20u + pick(&d, 81));
    fx[FX_TAPE] = fx[FX_SPACE] && pick(&d, 5) < 2u ? 0u : (uint8_t)(16u + pick(&d, 53));
    i = pick(&d, 91);
    fx[FX_GRAIN] = (uint8_t)(i * i / 104u);                  /* (up to 77, but mostly a little) */
    if (sound == SOUND_BABEL) {                              /* its voices only from far inside the reverb and the echoes (the owner's) */
        fx[FX_SPACE] = 100u;
        fx[FX_SIZE] = (uint8_t)(60u + pick(&d, 41));
        fx[FX_TAPE] = (uint8_t)(72u + pick(&d, 29));
        fx[FX_GRAIN] = (uint8_t)(35u + pick(&d, 51));
    }
    if (sound == SOUND_STRATUS) {                            /* a room with a dome */
        fx[FX_SPACE] = (uint8_t)(40u + pick(&d, 32));
        fx[FX_SIZE] = (uint8_t)(65u + pick(&d, 36));
        fx[FX_TAPE] = (uint8_t)pick(&d, 30);
        fx[FX_GRAIN] = (uint8_t)pick(&d, 24);
    }
    if (sound == SOUND_ADDER) {                              /* out of doors, with an echo in the tune's own time, or near it */
        fx[FX_SPACE] = (uint8_t)(22u + pick(&d, 30));
        fx[FX_SIZE] = (uint8_t)(35u + pick(&d, 45));
        fx[FX_TAPE] = (uint8_t)(12u + pick(&d, 36));
        fx[FX_GRAIN] = (uint8_t)pick(&d, 30);
    }
    if (sound == SOUND_NIGHT) {                              /* long hard corridors; it is all somewhere else in the building */
        fx[FX_SPACE] = (uint8_t)(38u + pick(&d, 24));
        fx[FX_SIZE] = (uint8_t)(55u + pick(&d, 40));
        fx[FX_TAPE] = (uint8_t)pick(&d, 26);
        fx[FX_GRAIN] = (uint8_t)pick(&d, 10);
    }
    if (sound == SOUND_HOLLOW) {                             /* (what it is in is its own; round that, more of it) */
        fx[FX_SPACE] = (uint8_t)(46u + pick(&d, 20));
        fx[FX_SIZE] = (uint8_t)(66u + pick(&d, 35));
        fx[FX_TAPE] = (uint8_t)pick(&d, 18);
        fx[FX_GRAIN] = (uint8_t)pick(&d, 8);
    }
    if (sound == SOUND_SHORE) {                              /* out of doors; the notes further off than the water */
        fx[FX_SPACE] = (uint8_t)(30u + pick(&d, 28));
        fx[FX_SIZE] = (uint8_t)(55u + pick(&d, 40));
        fx[FX_TAPE] = (uint8_t)pick(&d, 30);
        fx[FX_GRAIN] = (uint8_t)(pick(&d, 16) & 0u);                /* (grains of a wave are what a bad recording is made of) */
    }
    if (sound == SOUND_BOOK) {                               /* a long quiet room; it has echoes of its own */
        fx[FX_SPACE] = (uint8_t)(36u + pick(&d, 26));
        fx[FX_SIZE] = (uint8_t)(58u + pick(&d, 38));
        fx[FX_TAPE] = (uint8_t)pick(&d, 34);
        fx[FX_GRAIN] = (uint8_t)pick(&d, 14);
    }
    if (sound == SOUND_RUSH || sound == SOUND_TUBE || sound == SOUND_MANSION) {          /* somewhere without an end; a tunnel; a hall */
        fx[FX_SPACE] = (uint8_t)((sound == SOUND_MANSION ? 28u : 40u) + pick(&d, 22));
        fx[FX_SIZE] = (uint8_t)((sound == SOUND_MANSION ? 40u : 62u) + pick(&d, 34));
        fx[FX_TAPE] = (uint8_t)((sound == SOUND_RUSH ? 20u : 0u) + pick(&d, sound == SOUND_TUBE ? 34 : 22));
        fx[FX_GRAIN] = 0u;
    }
    if (sound == SOUND_LIFT) {                               /* (it has a room of its own on every floor) */
        fx[FX_SPACE] = (uint8_t)(24u + pick(&d, 26));
        fx[FX_SIZE] = (uint8_t)(40u + pick(&d, 45));
        fx[FX_TAPE] = (uint8_t)pick(&d, 14);
        fx[FX_GRAIN] = (uint8_t)pick(&d, 8);
    }
    if (sound == SOUND_FATHOM) {                             /* a very large room, and nothing to chop it up */
        fx[FX_SPACE] = (uint8_t)(52u + pick(&d, 34));
        fx[FX_SIZE] = (uint8_t)(70u + pick(&d, 31));
        fx[FX_TAPE] = (uint8_t)pick(&d, 34);
        fx[FX_GRAIN] = (uint8_t)pick(&d, 16);
    }
}

/* An alphabet: a letter is one stroke, bending as it goes, seven ways to bend, no two alike. RUNES draws with them;
 * BABEL plays them */
void shell_letters(uint32_t seed, float kap[][NJ], float *ang)
{
    dice_t d;
    uint32_t i, j;
    d.s = seed ^ 0x1E77E45Bu ? seed ^ 0x1E77E45Bu : 9u;
    for (i = 0; i < 8u; i++)
        roll(&d);
    for (i = 0; i < NLETTER; i++) {
        uint32_t way = i < 8u ? 0u : pick(&d, 7), at = 2u + pick(&d, 4);
        float side = roll(&d) >> 31 ? 1.0f : -1.0f, much = 0.75f + 0.5f * unit(&d);
        ang[i] = 0.25f * (float)pick(&d, 4) + 0.09f * (2.0f * unit(&d) - 1.0f);
        for (j = 0; j < NJ; j++) {
            float b = way == 0u ? (j > at + 2u ? 0.17f : 0.01f)                       /* a hook */
                    : way == 1u ? (j < NJ / 2 ? 0.095f : -0.115f)                     /* two bows */
                    : way == 2u ? (j >= at && j < at + 5u ? 0.21f : 0.0f)             /* a loop in the stem */
                    : way == 3u ? (j == at || j == at + 4u ? (j == at ? 0.36f : -0.36f) : 0.0f)     /* corners */
                    : way == 4u ? 0.075f                                              /* an arch */
                    : way == 5u ? (j == at + 1u ? 0.40f : j > at + 1u ? -0.07f : 0.03f)             /* a stem and a belly */
                    : (j & 3u) == 1u ? 0.25f : (j & 3u) == 3u ? -0.25f : 0.0f;        /* a flame */
            kap[i][j] = b * side * much;
        }
    }
}
