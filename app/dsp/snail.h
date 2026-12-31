/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the sound engine. One seed grows one shell (a whole piece: its tuning, its breath, its beat, which of the
 * eight organs lead); the engine then plays it for as long as it is left alone, never the same twice.
 * docs/SCIENCE.md says why each organ is here; docs/MACHINE.md how each works. */
#pragma once
#include <stdint.h>

#define SN_SR 11025.0f                  /* the tones' own rate (none over 3.2 kHz); the air's is twice it (snail.c) */
#define SN_BLOCK 64u                    /* engine frames a block: 256 at the FM-1's 44.1 kHz, 5.8 ms */
#define SN_TAB 512u                     /* one turn of a wave */

/* the eight organs of a snail */
enum { O_SWARM,                         /* the drone: 35 oscillators that fall into step with one another */
       O_THREAD,                        /* one slow line high in the drone, a note a breath */
       O_WELL,                          /* a stair that sinks for ever and never gets lower */
       O_AIR,                           /* breath: noise through a mouth that never quite says a word */
       O_STEP,                          /* the foot: a soft pulse at the beat, four to five a second when deep */
       O_DROPS,                         /* the mantra: three rings of drops, lengths that share no factor */
       O_BLOOM,                         /* slow swells, their parts a golden ratio apart or on the tuning */
       O_TRAIL,                         /* the slime trail: what was played comes back, slower, reversed */
       NORG };

#define SN_GROUPS 7u                    /* the swarm's: places on the harmonic ladder */
#define SN_PER 5u                       /* oscillators in each: three hold the note, two a beat above it */

typedef struct {                        /* a shell: everything one seed decides */
    uint32_t seed;
    char name[16];
    float root;                         /* Hz, 44..64 */
    uint32_t ndeg;
    float deg[8];                       /* the tuning: log2 ratios inside one octave, rising from 0 */
    uint32_t family;
    float beat_to, breath_to;           /* where the descent ends: beats a second, breaths a minute */
    float w[NORG], on[NORG];            /* each organ's weight, and when it wakes (s) */
    float well_rate;                    /* octaves a second */
    float well_rest;                    /* 0 slides .. 1 rests on every step */
    uint32_t ring[3];                   /* the rings' lengths, in beats: co-prime */
    uint32_t ring_deg[3];
    uint32_t foot[2];                   /* the foot's own two counts */
    float space, damp;                  /* the reverb's seconds, its darkness */
    float bright, spread;
    float tilt;                         /* a big dark shell -1 .. a small bright one */
    float twin;                         /* the binaural pair's weight */
    uint32_t gold;                      /* the blooms' parts: 1 golden, 0 on the tuning */
    /* the look (shell.c) */
    uint32_t hue, hue_span, sat, ridge[2];
    int32_t slant[2], turn;
    float tab[4][SN_TAB + 1u];          /* two waves for the low places, two for the high */
} shell_t;

enum { SOUND_DRONE, SOUND_INVERSE, SOUND_EDEN, SOUND_BABEL, SOUND_RUNES, SOUND_LIMINAL, SOUND_FATHOM, SOUND_STRATUS, SOUND_ADDER, SOUND_NIGHT, SOUND_HOLLOW, SOUND_LIFT, SOUND_SHORE, SOUND_BOOK, SOUND_RUSH, SOUND_TUBE, SOUND_MANSION, NSOUND };       /* the ways a shell can sound (snail.c: the inverse; eden.h; babel.h; runes.h; liminal.h; fathom.h; stratus.h; adder.h; night.h) */
enum { FX_SPACE, FX_SIZE, FX_TAPE, FX_GRAIN, NFX };

typedef struct { uint8_t ch, note, vel; uint16_t blocks; } note_t;     /* ch 0..2; 255 let go of all. vel 0 let go of this one. blocks: how long */

typedef struct { int8_t x, y; } mark_t;         /* a note: where it fell, across and up, -126..126 */

typedef struct {                        /* what the eyes need of the ears */
    float tide;                         /* the breath, 0 empty .. 1 full */
    float depth;                        /* how far down, 0..1 */
    float sync;                         /* how far the swarm is in step, 0..1 */
    float vol;                          /* 0 silent .. 1 */
    float beat, breath;                 /* now: Hz, breaths a minute */
    float secs;                         /* this shell's age */
    float loop, melt, crowd;            /* BABEL: a word going round; become a chord; everyone at once. 0..1 */
    float pace;                         /* SPEED: 1/2..2 */
    float pull;                         /* RUNES: 0..1 everything rushing to one point, -1..0 let go again */
    uint32_t burst;                     /* how many times the music has come to something big */
    uint32_t clang;                     /* FATHOM: how many times something has been struck; NIGHT SHIFT: something put down, on another floor */
    uint32_t turns;                     /* NIGHT SHIFT: how many times it has been time for the next room */
    uint32_t sound;
    uint32_t room;                      /* HOLLOW: a passage, a hall, a stair, a hole (0..3); 255: another sound */
    float step;                         /* and how many steps we have taken in it */
    uint32_t lift;                      /* LIFT: going, stopping, its doors opening, open, shutting (0..4); 255: another sound */
    uint32_t melted;                    /* DREAM: this shell came up through the one before */
    const shell_t *shell;
} view_t;

void snail_init(uint32_t seed);                   /* boot: the first shell, silent */
void snail_play(int on);                          /* breathe in / breathe out */
int snail_playing(void);
int snail_asleep(void);                           /* 1: stopped and silent */
int snail_new(uint32_t seed);                     /* main loop: grow a shell; the old one dissolves into it. 0: busy */
int snail_melt(uint32_t seed);                    /* DREAM: become another, in the sound that was chosen last, with no silence between. 0: not now */
int snail_melting(void);
void snail_dread(float v);                        /* 0..1: how near something is (look_dread) */
int snail_ready(void);                            /* 1: snail_new would be taken now */
uint32_t snail_seed(void);                        /* the newest shell's */
const char *snail_name(void);
void snail_render(int32_t *lr, uint32_t n, float gain);   /* 256 frames, 24-bit, in the audio interrupt */
void snail_sound(int mode);                       /* for the next shell taken up: snail_new after it, the same seed or another */
int snail_sounds(void);                           /* the way it sounds, or is about to */
void snail_fx(uint32_t which, uint32_t v);        /* 0..100 each; 0 0 0 0: none of it */
void snail_speed(uint32_t v);                     /* 0..100, 50 as it was grown: how fast it changes (x 1/4..4), its pulse and breath (x 1/2..2) */
void snail_bpm(uint32_t v);                       /* or beats a minute, 30..150, four pulses to one, and the breath counted in them; 0: as it was grown */
uint32_t snail_breath(uint32_t *in);              /* then: how many beats a breath is, and how many of them are in. 0: it isn't counted */
void snail_drift(uint32_t v);                     /* 0..100, 0 as it was grown: fades, sides, crowds and gaps, out of tune, out of time */
void snail_follow(float hz, float at);            /* a clock's beat: beats a second, and where in the beat it is now, 0..1 (< 0: not said). 0 0: let go */
uint32_t snail_clock(uint32_t *ms);               /* the beat as a clock of 6 to the beat, 16.16; and what a millisecond adds */
int snail_mark(mark_t *m);                        /* main loop: where notes fell. 0: no more */
void snail_wave(int8_t *l, int8_t *r);            /* main loop: the last 512 of what is heard, every fourth sample of 22 kHz */
#define NPLACE 6u
void snail_place(uint32_t i, float side, float front, float dist);   /* main loop: a light in the maze hums: how far to the right (-1..1) and ahead (-1..1), how many steps away. dist < 0: nothing there */
int snail_note(note_t *n);                        /* where snail_render is called, after it: the notes it played. 0: no more */
void snail_leaf(uint32_t how, float secs);         /* main loop: a page turns, for so long: 1 over, 2 half way and back, 3 back again. BOOK is what hears it */
void snail_clean(int on);                         /* 1: without the room and the trail, for a recording to add its own */
void snail_carry(float k);                        /* audio interrupt: the volume moved elsewhere at once, by this much */
void snail_view(view_t *v);
void snail_panic(void);
/* the tiles (grid.h): three sizes of triangle, one over another; a byte is two of them, the one that points down and the one that points up on its right */
#define TILE_L0 16u                     /* so many each way of the small ones, round and round */
#define TILE_L1 8u
#define TILE_L2 4u
#define TILE_M 4u                       /* each size is so many times the one before */
#define NSEED 6u
#define NLIT 6u
typedef struct { uint8_t x, y, up, layer, k, at; } tseed_t;           /* what was dropped in, how far through the turn; it is added at the end of it */
typedef struct { uint8_t x, y, up, vel, n; } tlit_t;                  /* a tile that sounded; n: how many times this place has been used */
typedef struct {
    uint8_t fine[TILE_L0 * TILE_L0], mid[TILE_L1 * TILE_L1], big[TILE_L2 * TILE_L2];
    tseed_t seed[NSEED];
    tlit_t lit[NLIT];
    uint32_t pulse, turns, nlit;
    uint32_t at, len;                   /* so many pulses into the small ones' turn, of so many */
} grid_t;
void snail_grid(grid_t *g, float *way);          /* main loop: as they are; how far the small ones' turn has got, 0..1 */
uint32_t snail_partials(float *hz, float *amp, uint32_t max);   /* what sounds now, for the picture */
void shell_grow(shell_t *s, uint32_t seed);       /* seed -> shell (trip.c) */
#define NLETTER 20u                     /* the shell's alphabet: eight vowels', twelve consonants' */
#define NJ 13                           /* a letter is one stroke of so many joints */
void shell_letters(uint32_t seed, float kap[][NJ], float *ang);   /* seed -> how each letter bends at each joint, which way it starts; in turns */
uint32_t shell_sound(uint32_t seed);              /* the way of sounding that is a shell's own (SOUND at REC PICKS) */
void shell_fx(uint32_t seed, uint32_t sound, uint8_t *fx);        /* seed -> the NFX effects REC rolls with it, for that sound (trip.c) */

extern float sn_sin[SN_TAB + 1u];
void sn_tables(void);
#ifdef SNAIL_TOOL
extern float sn_solo[NORG];                       /* the desktop renderer: an organ alone */
extern float sn_lev;                               /* the leveller now */
extern float sn_skip;                             /* and time run faster (the descent only) */
#endif
