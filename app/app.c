/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the app. Two buttons: REC grows a new shell, PLAY stops and starts it; MASTER is the volume. Three
 * pages, each on its button: GLO (the picture, the kind of sound), FX (reverb, tape) and ARP (USB AUDIO, as on its
 * siblings After Images, Expectation Reality, Wavers, Bubble Gardens). HOME, held or tapped: how the FM-1 is doing. Everything else on the panel only breathes. Part of the unity build (device/unity.c, host/plat_host.c): gfx.c, announce.c in scope. */
#include "fastmath.h"
#include "dsp/snail.h"
#include "dsp/look.h"

#define SET_MAGIC 0x314C4E53u            /* "SNL1" */
typedef struct {
    uint32_t magic;
    uint32_t version;                    /* 7 (6: before SHADOW, HOUSE, RUSH, FILM and DREAM; 5: before LIGHTS; 4: before GRAIN by itself and MAZE; 3: before SPEED, DRIFT and MIDI; 2: before GLO and FX; 1: before USB AUDIO) */
    uint32_t seed;                       /* the shell it was on when it was last stopped */
    uint8_t usb_full, usb_lvl;           /* USB AUDIO's CONTROL (bit 0: FIXED) and OUTPUT (bit 1: CLEAN); GAIN 0..100 */
    uint8_t picture, sound;              /* GLO: 0 REC deals it, or 1 + a world (PICTURE); SOUND_* */
    uint8_t fx[4];                       /* SPACE, SIZE, TAPE, GRAIN: 0..100 */
    uint8_t speed, drift;                /* GLO: SPEED 0 (FREE: the shell as it was grown) or 30..150 beats a minute; DRIFT 0..100 */
    uint8_t clock, notes, chan;          /* MIDI (ARP, again): CLOCK_*; NOTES OUT 0 1; its first channel, 0..13 */
    uint8_t lights, shadow, near_;       /* GLO, again: the keys' and buttons' light, 0..100; (test 1 had a knob for how much of the story there is: not read). And how near it had got, 0..255 */
    uint32_t home;                       /* the shell it began with, and goes back to; 0: the next one is */
} settings_t;
_Static_assert(sizeof(settings_t) == 32, "the settings' size: what is saved stays readable");
static settings_t set;

static struct {
    uint32_t btn, last, quiet_t, seeds, want_seed, next;
    uint8_t want, saved;                 /* want: 1 a new shell, 2 the same one, the other way of sounding */
    char msg[24];
    uint32_t msg_t, msg_ms;              /* when the words came, how long they stay */
    uint32_t page, shown, page_t;        /* the page open (PG_), the one still fading; when it was last touched */
    uint32_t sum[3], many, took[3];      /* where a picture's time goes, ms, over the last 24 of them: working it out, drawing it, and the page and the waiting for the screen */
    float t, page_a;                     /* page_a: how far the page has faded in, 0..1 */
    uint32_t home_t, cpu, peak, read_t;  /* HOME's reading: when it was pressed; the load now, and the most this shell took */
    uint32_t xr_seen, xr_save, save_t;   /* the sound's drops: a save makes one that nobody hears, kept apart */
    float dt;                            /* a frame's length, smoothed */
    int32_t lamps;                       /* which of the lights' two middle strengths is set */
    uint8_t fx_was[NFX], fx_kept;        /* the effects as they were before BABEL, for after it */
    uint8_t store;                       /* 0 nothing saved yet since switched on, 1 it worked, 2 it didn't */
} ui;
enum { PG_NONE, PG_USB, PG_GLO, PG_FX, PG_CPU, PG_MIDI, PG_GLO2 };
enum { CLOCK_INT, CLOCK_IN, CLOCK_OUT, NCLOCK };          /* as on the siblings */
static const char *const CLOCK[NCLOCK] = {"INT", "IN", "OUT"};
static const char *const SOUND[NSOUND] = {"DRONE", "INVERSE", "EDEN", "BABEL", "RUNES", "LIMINAL", "FATHOM", "STRATUS", "ADDER", "NIGHT", "HOLLOW", "LIFT", "SHORE", "BOOK", "RUSH", "TUBE", "MANSION"};
/* PICTURE's choices, in the owner's order. (0 was REC PICKS: "let's remove rec picks I don't think we need it if auto is playing and you can press rec to move to the next scene") */
#define NPICTURE 19
static const char *const PICTURE[NPICTURE] = {"", "LIDS", "TRAILS", "SAND", "MAZE", "RAIN", "WOOD", "SUNKEN", "ALOFT", "TILES", "WATCH", "RUSH", "MANSION", "TUBE", "VOID", "AUTO", "LIFT", "SHORE", "BOOK"};
static const int8_t WORLD[NPICTURE] = {-1, W_LIDS, W_TRAILS, W_SAND, W_MAZE, W_RAIN, W_WOOD, W_SUNKEN, W_ALOFT, W_TILES, W_WATCH, W_RUSH, W_HOUSE, W_TUBE, W_VOID, LOOK_FILM, W_LIFT, W_SHORE, W_BOOK};
/* (the numbers are what is stored, and stay. The knob's order: AUTO, and then each: the owner's, "I want film and dream to be the first of each modes and call them something more obvious like auto") */
#define P_AUTO 15u
static int32_t knob_of(uint32_t p) { return p == P_AUTO ? 0 : p < P_AUTO ? (int32_t)p : (int32_t)p - 1; }
static uint32_t picture_at(int32_t k) { return k == 0 ? P_AUTO : k < (int32_t)P_AUTO ? (uint32_t)k : (uint32_t)k + 1u; }
#define WORD_H 26u
#define WORD_S 9u                                   /* (so many rows at a time: a third of the memory) */
static PLAT_POOL uint16_t behind[240u * WORD_S];   /* the picture under the words, to fade them over it */

/* ------------------------------------------------------------------- MIDI --- */
/* CLOCK, as on the siblings: INT its own pulse; IN follows a clock from USB or the MIDI jack (a pulse of Snails' is a sixteenth, or
 * whichever doubling or halving of one it can sit still at), start and stop with it; OUT sends its own, start and stop too.
 * NOTES OUT: what the shell plays, on three channels in a row: DRONE the foot, the drops, the line; INVERSE the left ear, the
 * right, the low pair; EDEN the strings, harp and short bows, the theme; LIMINAL the chords, the tune, the bass; FATHOM the drone, what is struck; STRATUS the bowls, the one that leads, the low ones; ADDER wood and reeds, what is small and bright, the bass; NIGHT SHIFT the tune, what is put down, the dread. All in the audio's time, but the clock out: the tick's */
static struct {
    struct { uint8_t on, ch, note; uint16_t left; } held[24];
    uint32_t t[25], n, count, per, ago, was_play, was_out, was_notes;      /* CLOCK IN: its last 25 clocks; how many to a pulse */
    volatile uint32_t out, want, inc, pos, next;                           /* CLOCK OUT, 16.16 clocks */
    float hz;
} mid;
#ifdef PLAT_HOST
static struct { uint32_t ons, offs, clocks, last, lo, hi; } saw_;       /* the simulator's checks: notes on and off, the clock's gaps */
#define SAW(...) __VA_ARGS__
#else
#define SAW(...)
#endif
static void send1(uint32_t st) { plat_midi_send(0x0Fu | st << 8, TO_USB); }
static void note_send(uint32_t on, uint32_t ch, uint32_t note, uint32_t vel)
{
    SAW(*(on ? &saw_.ons : &saw_.offs) += 1u;)
    plat_midi_send((on ? 0x09u | (0x90u | ch) << 8 : 0x08u | (0x80u | ch) << 8) | note << 16 | vel << 24, TO_USB);
}
static void held_off(uint32_t i)
{
    note_send(0, mid.held[i].ch, mid.held[i].note, 0);
    mid.held[i].on = 0;
}
static void notes_out(void)                       /* once a block, after the render */
{
    note_t n;
    uint32_t i, free_, on = set.notes;
    for (i = 0; i < 24u; i++)
        if (mid.held[i].on && (!on || mid.held[i].left == 0u || --mid.held[i].left == 0u))
            held_off(i);
    while (snail_note(&n)) {
        if (!on)
            continue;
        free_ = 24u;
        if (n.ch != 255u)
            n.ch = (uint8_t)((n.ch + set.chan) & 15u);
        for (i = 0; i < 24u; i++) {
            if (!mid.held[i].on)
                free_ = i;
            else if (n.ch == 255u || (mid.held[i].ch == n.ch && mid.held[i].note == n.note)) {
                held_off(i);
                free_ = i;
            }
        }
        /* (never a note without the room to let go of all that is held) */
        if (n.ch != 255u && n.vel && free_ < 24u && plat_midi_out_room(TO_USB) > 26u) {
            mid.held[free_].on = 1;
            mid.held[free_].ch = n.ch;
            mid.held[free_].note = n.note;
            mid.held[free_].left = n.blocks;
            note_send(1, n.ch, n.note, n.vel);
        }
    }
}
#ifdef PLAT_HOST                                  /* (the simulator's own time: its 24 MHz clock is the computer's) */
#define now24() (plat_ms() * 1000u * PLAT_TICKS_PER_US)
#define came24() now24()
#else
#define now24() plat_ticks24()
#define came24() plat_midi_in_t24()
#endif
static void clock_came(uint32_t at)               /* at: when, on plat_ticks24's clock */
{
    uint32_t i, k = mid.n < 24u ? mid.n : 24u;
    if (k && at - mid.t[(mid.n - 1u) % 25u] > PLAT_TICKS_PER_US * 400000u)
        k = mid.n = 0u;                           /* it had stopped: timed afresh */
    mid.t[mid.n++ % 25u] = at;
    mid.ago = 0;
    mid.count++;
    if (k >= 6u) {
        float c = (float)k * 1.0e6f * (float)PLAT_TICKS_PER_US / (float)(at - mid.t[(mid.n - 1u - k) % 25u]), hz = c / (float)(mid.per ? mid.per : 6u);
        i = mid.per ? mid.per : 6u;
        while (hz > 8.8f && i < 48u) { hz *= 0.5f; i *= 2u; }
        while (hz < 3.4f && i > 3u && !(i & 1u)) { hz *= 2.0f; i /= 2u; }
        mid.per = i;
        mid.hz = hz;
        snail_follow(hz, (float)((mid.count - 1u) % i) / (float)i + (float)(now24() - at) * (1.0e-6f / (float)PLAT_TICKS_PER_US) * hz);
    }
}
static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = pkt >> 8 & 0xFFu;
        if (set.clock != CLOCK_IN)
            continue;
        if (st == 0xF8u)
            clock_came(came24());
        else if (st == 0xFAu || st == 0xFBu) {
            if (st == 0xFAu)
                mid.count = 0;                    /* (the next clock is the first) */
            snail_play(1);
        } else if (st == 0xFCu)
            snail_play(0);
    }
    if (mid.hz > 0.0f && (set.clock != CLOCK_IN || ++mid.ago > 172u)) {      /* gone for a second: its own pulse again */
        mid.hz = 0.0f;
        mid.n = 0;
        snail_follow(0.0f, 0.0f);
    }
}
static void clock_out(void)                       /* once a block: where the tick's clock should be */
{
    uint32_t on = set.clock == CLOCK_OUT, play = (uint32_t)snail_playing(), inc, at = snail_clock(&inc);
    if (on && play && (!mid.was_play || !mid.was_out)) {
        mid.pos = at;
        mid.next = (at / 393216u + 1u) * 393216u;             /* from the next pulse */
        send1(0xFAu);
    } else if (mid.was_out && mid.was_play && (!on || !play))
        send1(0xFCu);
    if (at - mid.want > 0x40000000u)                          /* a new shell: its beats begin again */
        mid.pos = at, mid.next = (at / 65536u + 1u) * 65536u;
    mid.want = at;
    mid.inc = inc;
    mid.out = on && play;
    mid.was_play = play;
    mid.was_out = on;
}
void app_tick(void)
{
    int32_t off;
    if (!mid.out)
        return;
    off = (int32_t)(mid.want - mid.pos) / 48;
    off = off > (int32_t)(mid.inc / 2u) ? (int32_t)(mid.inc / 2u) : off < -(int32_t)(mid.inc / 2u) ? -(int32_t)(mid.inc / 2u) : off;
    mid.pos += mid.inc + (uint32_t)off;
    if ((int32_t)(mid.pos - mid.next) >= 0) {
        mid.next += 65536u;
        send1(0xF8u);
        SAW({ uint32_t t = plat_ms(), g = t - saw_.last; saw_.last = t; if (saw_.clocks++) { saw_.lo = g < saw_.lo ? g : saw_.lo; saw_.hi = g > saw_.hi ? g : saw_.hi; } else saw_.lo = 999u, saw_.hi = 0u; })
    }
}

/* ------------------------------------------------------------------ sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    float g;
    midi_in();                           /* (a clock, if it is to be followed; nobody plays a snail) */
    g = (float)master_q12 * (1.0f / 4096.0f);
    if (set.usb_full & 1u)
        g *= (float)set.usb_lvl * (float)set.usb_lvl * 0.0001f;      /* GAIN, on MASTER's own curve; 100 is full scale */
    {   /* CONTROL switched: MASTER moves at once between here and the platform (after the computer's copy is taken),
         * so the level is carried across, then glided: no step, whatever MASTER is at */
        static int was;
        int full = (set.usb_full & 1u) && master_q12 >= 4096u;
        if (full != was) {
            float m = (float)APP_GAIN(plat_master()) * (1.0f / 4096.0f);
            snail_carry(full ? 1.0f / fm_maxf(m, 0.0025f) : m);
            was = full;
        }
    }
    snail_render(lr, n, g * 8300000.0f);
    notes_out();
    clock_out();
}
void app_panic(void) { snail_panic(); }

static uint32_t mix32(uint32_t x)
{
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    return x ^ x >> 16;
}
static uint32_t fresh_seed(void)         /* the moment of the press, to a 24th of a microsecond: never the same twice */
{
    ui.seeds = mix32(ui.seeds + 0x9E3779B9u) ^ plat_ticks24() ^ plat_ms() << 12;
    return mix32(ui.seeds) | 1u;
}

/* SOUND at AUTO: it goes on, by itself or by REC, from one to another (dream) */
#define SOUND_PICKS 255u                 /* (what was REC PICKS: AUTO, now) */
#define SOUND_DREAM 254u                 /* (a number no sound will ever have: it is what is stored) */
static const char *sound_word(uint32_t s) { return s < NSOUND ? SOUND[s] : "AUTO"; }
static uint32_t sound_of(uint32_t seed)  /* (AUTO begins with the shell's own; but never with BABEL, which wants the effects all to itself, and would leave them turned about) */
{
    const uint32_t own = shell_sound(seed);
    return set.sound < NSOUND ? set.sound : own == SOUND_BABEL ? SOUND_STRATUS : own;
}
static int belongs(uint32_t sound) { return sound == SOUND_LIMINAL ? W_MAZE : sound == SOUND_FATHOM ? W_SUNKEN : sound == SOUND_STRATUS ? W_ALOFT : sound == SOUND_ADDER ? W_TILES : sound == SOUND_NIGHT ? W_WATCH : sound == SOUND_HOLLOW ? W_VOID : sound == SOUND_LIFT ? W_LIFT : sound == SOUND_SHORE ? W_SHORE : sound == SOUND_BOOK ? W_BOOK : sound == SOUND_RUSH ? W_RUSH : sound == SOUND_TUBE ? W_TUBE : sound == SOUND_MANSION ? W_HOUSE : -1; }        /* (left to REC, LIMINAL is always in the maze and FATHOM in the drowned city: what is heard there has a place; and STRATUS in the air) */
static uint32_t world_of(uint32_t seed) { return belongs(sound_of(seed)) >= 0 ? (uint32_t)belongs(sound_of(seed)) : look_world(seed); }
static void ways(uint32_t seed)          /* the picture and the sound that shell is to have. (Some belong together: where both are AUTO, the one brings the other) */
{
    look_pick(WORLD[set.picture]);
    if (set.picture == P_AUTO && set.sound == SOUND_DREAM)
        look_want(belongs(sound_of(seed)));
    snail_sound(!snail_seed() && set.picture == P_AUTO && set.sound == SOUND_DREAM ? SOUND_BOOK : (int)sound_of(seed));          /* (switched on, it is a book, and opens) */
}
static void chosen(uint32_t seed)        /* GLO's and FX's settings, to the picture and the sound */
{
    uint32_t i;
    ways(seed);
    for (i = 0; i < NFX; i++)
        snail_fx(i, set.fx[i]);
    snail_bpm(set.speed);
    snail_drift(set.drift);
}
#define STORY 40u                        /* of 100 */
static void usb_set(void) { plat_usb_audio_full(set.usb_full & 1u); snail_clean(set.usb_full >> 1 & 1u); }

void app_init(void)
{
    const uint8_t *id = plat_chip_uid();
    uint32_t i;
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC || set.version < 1u || set.version > 7u) {
        set.magic = SET_MAGIC;
        set.version = 0u;
        set.seed = 0u;
    }
    if (set.version < 2u || set.usb_full > 3u || set.usb_lvl > 100u) {   /* new, or from before USB AUDIO: its shell kept */
        set.usb_full = 0u;                                               /* as the siblings start: MIX, MASTER, 80 */
        set.usb_lvl = 80u;
        set.version = 2u;
    }
    if (set.version < 3u || set.picture >= NPICTURE || (set.sound >= NSOUND && set.sound != SOUND_PICKS && set.sound != SOUND_DREAM)) {   /* new, or from before GLO and FX: the rest kept */
        set.picture = P_AUTO;
        set.sound = SOUND_DREAM;
        for (i = 0; i < NFX; i++)
            set.fx[i] = i == FX_SIZE ? 60u : 0u;
        set.version = 3u;
    }
    if (set.version < 4u || set.speed > 150u || set.drift > 100u || set.clock >= NCLOCK || set.notes > 1u || set.chan > 13u) {
        set.speed = 50u;                                                 /* new, or from before these: as it always was */
        set.drift = 0u;
        set.clock = CLOCK_INT;
        set.notes = 0u;
        set.chan = 0u;
        set.version = 4u;
    }
    if (set.version < 5u) {                                              /* from before GRAIN was a thing of its own, and FUR (4) went */
        if (set.picture > 3u)
            set.picture = P_AUTO;
        if (!set.fx[FX_TAPE])
            set.fx[FX_GRAIN] = 0u;                                       /* (it did nothing then: so it does nothing now, until it is turned) */
        set.version = 5u;
    }
    if (set.version < 6u || set.lights > 100u) {                         /* from before LIGHTS, and before SPEED was in beats a minute: 50 was as grown, 0 half of that, 100 twice */
        if (set.version < 6u)
            set.speed = set.speed == 50u || set.speed > 100u ? 0u : (uint8_t)(int32_t)(68.0f * fm_exp2f(((float)set.speed - 50.0f) * 0.02f) + 0.5f);
        set.lights = 75u;
        set.version = 6u;
    }
    if (set.version < 7u || set.shadow > 100u) {                         /* from before the story */
        set.shadow = 40u;
        set.near_ = 0u;
        set.home = 0u;
        set.version = 7u;
    }
    if (!set.picture)                                                    /* from when there was REC PICKS */
        set.picture = P_AUTO;
    if (set.sound == SOUND_PICKS)
        set.sound = SOUND_DREAM;
    for (i = 0; i < NFX; i++)
        set.fx[i] = set.fx[i] > 100u ? 100u : set.fx[i];
    usb_set();
    look_story(STORY, set.near_, set.near_ < 158u ? set.near_ : 158u);
    ui.seeds = set.seed;
    for (i = 0; i < 16u && id; i++)
        ui.seeds = ui.seeds * 31u + id[i];
    ui.saved = set.seed != 0u;
    i = set.seed ? set.seed : fresh_seed();
    chosen(i);
    look_cover();
    if (!set.home)
        set.home = i;
    snail_init(i);
    snail_play(1);                       /* switched on, it wakes by itself, from silence */
}

/* ------------------------------------------------------------------ words --- */
static void words(const char *a, uint32_t ms)
{
    uint32_t i;
    for (i = 0; i < sizeof ui.msg - 1u && a[i]; i++)
        ui.msg[i] = a[i];
    ui.msg[i] = 0;
    ui.msg_t = plat_ms();
    ui.msg_ms = ms;
}
void app_say(const char *a, const char *b)   /* the platform's own messages too */
{
    char t[24];
    uint32_t n = 0;
    while (a && *a && n < 22u)
        t[n++] = *a++;
    if (b && *b && n < 22u)
        t[n++] = ' ';
    while (b && *b && n < 23u)
        t[n++] = *b++;
    t[n] = 0;
    words(t, 3000u);
    if (ann_on())
        ann_say(t, 0, ANN_NOW);
}

/* --------------------------------------------------------------- the panel --- */
/* REC rolls the effects with the shell (the owner's); FX changes them from there, until the next */
static void roll_fx(uint32_t seed)
{
    uint32_t i;
    shell_fx(seed, sound_of(seed), set.fx);
    for (i = 0; i < NFX; i++)
        snail_fx(i, set.fx[i]);
}
static void grow(void)
{
    uint32_t i = 0;
    look_leave();                        /* (a last look; and a turn further in) */
    look_deeper();
    do
        ui.want_seed = fresh_seed();
    while (i++ < 40u && ((world_of(ui.want_seed) == world_of(snail_seed()) && (world_of(ui.want_seed) != W_LIDS || i < 3u)) || (set.sound >= NSOUND && sound_of(ui.want_seed) == (uint32_t)snail_sounds())));
    /* (never the same picture twice running, but the lids, his favourite, may now and then; nor the same sound, if REC picks it) */
    ui.want = 1;
}
/* REC, where PICTURE or SOUND is AUTO: nothing stops. The picture goes on to its next, now; so does the sound, or it becomes another of its kind. (The owner's: "a press of rec on these modes to
 * move to next transition") */
static void go_on(void)
{
    const uint32_t seed = fresh_seed();
    look_deeper();
    if (set.sound == SOUND_DREAM)
        ui.next = 1u;                    /* (dream) */
    else if (!snail_melting()) {
        snail_sound((int)sound_of(seed));
        if (snail_melt(seed)) {
            roll_fx(seed);
            ui.saved = 0;
        }
    }
    look_cut();
}
static int32_t way(int32_t d) { return d > 0 ? 1 : d < 0 ? -1 : 0; }
/* USB AUDIO, knob for knob as on the siblings: K1 OUTPUT, K3 CONTROL, K4 GAIN (FIXED's alone) */
static const char *usb_input(int32_t k1, int32_t k3, int32_t k4)
{
    uint32_t full = set.usb_full, lvl = set.usb_lvl;
    const char *say = 0;
    if (k1) {
        full = (full & 1u) | (k1 > 0 ? 2u : 0u);
        say = k1 > 0 ? "CLEAN" : "MIX";
    }
    if (k3) {
        full = (full & 2u) | (k3 > 0 ? 1u : 0u);
        say = k3 > 0 ? "FIXED" : "MASTER";
    }
    if (k4 && (full & 1u)) {
        int32_t v = (int32_t)lvl + k4 * 5;
        lvl = (uint32_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    }
    if (full == set.usb_full && lvl == set.usb_lvl)
        return 0;
    if (!(full & 1u))                            /* (going back to MASTER, the platform first; to FIXED, it last: the
                                                  * sound's interrupt between the two never sees half of it) */
        plat_usb_audio_full(0);
    set.usb_full = (uint8_t)full;
    set.usb_lvl = (uint8_t)lvl;
    usb_set();
    ui.saved = 0;
    return say;
}
/* GLO: K1 PICTURE, K2 SPEED, K3 SOUND, K4 DRIFT. The picture changes at once, through the dark; the sound dissolves into the same shell, the
 * other way of hearing it */
static const char *glo_input(int32_t k1, int32_t k2, int32_t k3, int32_t k4)
{
    const char *say = 0;
    int32_t p = knob_of(set.picture) + k1;
    p = (int32_t)picture_at(p < 0 ? 0 : p > NPICTURE - 2 ? NPICTURE - 2 : p);
    if (k1 && p != (int32_t)set.picture) {
        set.picture = (uint8_t)p;
        chosen(ui.want ? ui.want_seed : snail_seed());
        ui.saved = 0;
        say = PICTURE[p];
    }
    p = (set.sound == SOUND_DREAM ? 0 : (int32_t)set.sound + 1) + k3;    /* (AUTO, and each) */
    if (k3 && p >= 0 && p <= (int32_t)NSOUND) {
        const uint32_t seed = ui.want ? ui.want_seed : snail_seed(), was = ui.want ? sound_of(seed) : (uint32_t)snail_sounds();        /* (what is heard: at AUTO that isn't the shell's own for long. It was asked for the shell's, and one turn in twelve did nothing) */
        uint32_t is;
        p = !p ? (int32_t)SOUND_DREAM : p - 1;
        set.sound = (uint8_t)p;
        is = sound_of(seed);
        if (is != was && (is == SOUND_BABEL || was == SOUND_BABEL)) {      /* BABEL comes with effects of its own, fully wet; the others' wait */
            uint32_t i;
            uint8_t f[NFX];
            for (i = 0; i < NFX; i++) {
                f[i] = ui.fx_was[i];
                ui.fx_was[i] = set.fx[i];
            }
            if (is == SOUND_BABEL || !ui.fx_kept)
                shell_fx(seed, is, f);
            ui.fx_kept = is == SOUND_BABEL;
            for (i = 0; i < NFX; i++)
                set.fx[i] = f[i];
        }
        chosen(seed);
        ui.saved = 0;
        if (!ui.want)
            ui.want_seed = seed;
        if (is != was || ui.want)
            ui.want = ui.want == 1u ? 1u : 2u;
        say = sound_word((uint32_t)p);
    }
    p = (int32_t)set.speed;                      /* (left of 30 is FREE, and the first turn out of FREE is 60) */
    p = !p ? (k2 > 0 ? 60 : 0) : p + (k2 > 1 || k2 < -1 ? k2 * 3 : k2);
    p = p < 30 ? 0 : p > 150 ? 150 : p;
    if (k2 && p != (int32_t)set.speed) {
        set.speed = (uint8_t)p;
        snail_bpm(set.speed);
        ui.saved = 0;
    }
    p = (int32_t)set.drift + k4 * 5;
    p = p < 0 ? 0 : p > 100 ? 100 : p;
    if (k4 && p != (int32_t)set.drift) {
        set.drift = (uint8_t)p;
        snail_drift(set.drift);
        ui.saved = 0;
    }
    return say;
}
/* MIDI: K1 CLOCK, K2 NOTES OUT, K3 the first of its three channels (while notes go out) */
static const char *midi_input(int32_t k1, int32_t k2, int32_t k3)
{
    const char *say = 0;
    int32_t p = (int32_t)set.clock + k1;
    if (k1 && p >= 0 && p < (int32_t)NCLOCK) {
        set.clock = (uint8_t)p;
        ui.saved = 0;
        say = CLOCK[p];
    }
    if (k2 && (k2 > 0) != (int)set.notes) {
        set.notes = k2 > 0;
        ui.saved = 0;
        say = k2 > 0 ? "ON" : "OFF";
    }
    p = (int32_t)set.chan + k3;
    if (k3 && set.notes && p >= 0 && p <= 13) {
        set.chan = (uint8_t)p;                       /* (what is held is let go of where it began: note_out) */
        ui.saved = 0;
    }
    return say;
}
/* FX: the four knobs, SPACE, SIZE, TAPE, GRAIN */
static void fx_input(const int32_t *k)
{
    uint32_t i;
    for (i = 0; i < NFX; i++) {
        int32_t v = (int32_t)set.fx[i] + k[i] * 4;
        v = v < 0 ? 0 : v > 100 ? 100 : v;
        if (k[i] && v != (int32_t)set.fx[i]) {
            set.fx[i] = (uint8_t)v;
            snail_fx(i, set.fx[i]);
            ui.saved = 0;
        }
    }
}
/* HOME: how the FM-1 is doing, as on the siblings (there a tap; here a tap or held) */
static void home_page(void)
{
    ui.page = ui.shown = PG_CPU;
    ui.page_t = plat_ms();
    ui.msg[0] = 0;
    if (ann_on())
        ann_say("PROCESSOR", 0, ANN_NOW);
}
static uint32_t drops(void) { return plat_xruns() - ui.xr_save; }
static void measure(uint32_t now)
{
    uint32_t c = plat_cpu_pct(), x = plat_xruns();
    if (x != ui.xr_seen) {
        if (ui.save_t && now - ui.save_t < 500u)
            ui.xr_save += x - ui.xr_seen;
        ui.xr_seen = x;
    }
    if (c > ui.peak)
        ui.peak = c;
    if (now - ui.read_t >= 400u) {               /* (slowly enough to read) */
        ui.read_t = now;
        ui.cpu = c;
    }
}
/* A page's button opens it, and shuts it; HOME shuts any. Off a page the knobs are read and let go, so a turn made
 * earlier never lands here */
/* GLO, again: K1 LIGHTS, how bright the keys and the buttons are (the owner's); 0, none of them. (There was a SHADOW beside it: "I don't want the shadow menu it's confusing really want ui to be easy". How much
 * of the story there is is settled, then: STORY) */
static void light_input(int32_t k1)
{
    int32_t v = (int32_t)set.lights + k1 * 5;
    v = v < 0 ? 0 : v > 100 ? 100 : v;
    if (v != (int32_t)set.lights) {
        set.lights = (uint8_t)v;
        ui.saved = 0;
    }
}
static void page_input(uint32_t down)
{
    static const uint8_t EN[4] = {EN_K1, EN_K2, EN_K3, EN_K4};
    int32_t k[4];
    uint32_t i, hit = down >> B_ARP & 1u ? PG_USB : down >> B_GLO & 1u ? PG_GLO : down >> B_FX & 1u ? PG_FX : PG_NONE;
    const char *say = 0;
    for (i = 0; i < 4u; i++)
        k[i] = plat_enc(EN[i]);
    if (hit) {
        ui.page = hit == PG_USB && ui.page == PG_USB ? PG_MIDI : hit == PG_USB && ui.page == PG_MIDI ? PG_NONE : hit == PG_GLO && ui.page == PG_GLO ? PG_GLO2 : hit == PG_GLO && ui.page == PG_GLO2 ? PG_NONE : ui.page == hit ? PG_NONE : hit;
        if (ui.page)
            ui.shown = ui.page;
        ui.page_t = plat_ms();
        ui.msg[0] = 0;
        if (ann_on())
            ann_say(!ui.page ? "SNAILS" : ui.page == PG_USB ? "USB AUDIO" : ui.page == PG_MIDI ? "MIDI" : ui.page == PG_GLO ? "GLOBAL" : ui.page == PG_GLO2 ? "GLOBAL 2" : "EFFECTS", 0, ANN_NOW);
        return;
    }
    if (down >> B_HOME & 1u) {
        ui.home_t = plat_ms();
        if (ui.page == PG_NONE || ui.page == PG_CPU)
            home_page();
        else
            ui.page = PG_NONE;
    } else if (ui.btn >> B_HOME & 1u) {          /* held: there as long as it is (over a page: that shut first) */
        if (ui.page == PG_CPU)
            ui.page_t = plat_ms();
        else if (!ui.page && plat_ms() - ui.home_t > 500u)
            home_page();
    }
    if (ui.page == PG_CPU && plat_ms() - ui.page_t > 3500u)
        ui.page = PG_NONE;
    if (!ui.page || ui.page == PG_CPU)
        return;
    if (k[0] || k[1] || k[2] || k[3])
        ui.page_t = plat_ms();
    else if (plat_ms() - ui.page_t > 20000u)     /* left alone, it goes: only the picture should be there */
        ui.page = PG_NONE;
    if (ui.page == PG_USB)
        say = usb_input(way(k[0]), way(k[2]), k[3]);
    else if (ui.page == PG_GLO)
        say = glo_input(way(k[0]), k[1], way(k[2]), k[3]);
    else if (ui.page == PG_GLO2)
        light_input(k[0]);
    else if (ui.page == PG_MIDI)
        say = midi_input(way(k[0]), way(k[1]), way(k[2]));
    else if (ui.page == PG_FX)
        fx_input(k);
    if (say && ann_on())
        ann_say(say, 0, ANN_NOW);
}
static void input(void)
{
    uint32_t btn = plat_buttons(), down = btn & ~ui.btn;
    ui.btn = btn;
    page_input(down);
    if (down >> B_REC & 1u) {
        if ((set.picture == P_AUTO || set.sound == SOUND_DREAM) && snail_playing() && !ui.want)
            go_on();
        else
            grow();
    }
    else if (down >> B_PLAY & 1u) {
        int on = !snail_playing();
        snail_play(on);
        if (ann_on())
            ann_say(on ? "PLAYING" : "STOPPED", 0, ANN_NOW);
    }
    if (ui.want && snail_ready()) {              /* (one still coming in: the newest press waits its turn) */
        int fresh = ui.want == 1u;
        if (fresh)
            roll_fx(ui.want_seed);
        ways(ui.want_seed);
        if (!snail_new(ui.want_seed))        /* (just that moment it became another by itself: then as soon as it has) */
            return;
        ui.peak = 0;
        ui.want = 0;
        ui.saved = 0;
        if (fresh) {                             /* (SOUND turned while it sleeps: it stays asleep) */
            snail_play(1);
            app_say(snail_name(), "");
            ui.msg_ms = 5200u;
        }
    }
}
void app_input_only(void) { input(); }

/* AUTO: every so often, while it plays, it becomes another. Which, and when, nobody knows */
static void dream(uint32_t now)
{
    static uint32_t at, was[3] = {99u, 99u, 99u};
    uint32_t to = 0u, i, seed;
    if (set.sound != SOUND_DREAM || !snail_playing() || ui.want || snail_melting()) {
        if (set.sound != SOUND_DREAM || !snail_playing() || ui.want)
            at = 0u;
        return;
    }
    if (ui.next)
        at = now | 1u;                               /* (REC) */
    ui.next = 0;
    if (!at) {
        at = (now + 35000u + (fresh_seed() >> 7) % 45000u) | 1u;
        return;
    }
    if ((int32_t)(now - at) < 0)
        return;
    seed = fresh_seed();
    for (i = 0; i < 40u; i++) {
        to = (mix32(seed + i) >> 5) % NSOUND;
        if (to != SOUND_BABEL && to != was[0] && to != was[1] && to != was[2] && to != (uint32_t)snail_sounds() && (look_ahead() < 0 || belongs(to) < 0))
            break;
    }
    for (i = 0; look_ahead() >= 0 && i < NSOUND; i++)          /* (in the book the next place is printed already: what belongs there, if anything does) */
        if (belongs(i) == look_ahead() && i != (uint32_t)snail_sounds())
            to = i;
    snail_sound((int)to);
    if (snail_melt(seed)) {
        was[2] = was[1];
        was[1] = was[0];
        was[0] = to;
        look_want(belongs(to));                      /* (and the picture that belongs to it, if that may choose too) */
        if (belongs(to) >= 0)
            look_next();
        at = 0u;
        ui.saved = 0;
    }
}
static void keep(void)                       /* the shell and USB AUDIO remembered, once it is silent: a write stops the sound */
{
    uint32_t now = plat_ms();
    if (!snail_asleep()) {
        ui.quiet_t = now;
        return;
    }
    {
        uint32_t base, n = look_near(&base);
        if (n > (uint32_t)set.near_ + 6u || n + 6u < set.near_)
            ui.saved = 0;
        if (ui.saved || now - ui.quiet_t < 500u)
            return;
        set.near_ = (uint8_t)n;
    }
    set.seed = snail_seed();
    ui.store = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? 1u : 2u;
    ui.save_t = plat_ms() | 1u;
    ui.saved = 1;
}

/* the keys breathe. (The owner's, the third time: "I want it to get brighter as it expands to the outer sides, bright there, and only hits full brightness in the middle when it's hit the sides, then collapse
 * back to dim in the middle".) So as the breath comes in the light goes out to both sides, brightest where it has got to; there it is full, and that fills back in to the middle; and as the breath
 * goes out it draws in from the sides, dimmer and dimmer, and is last seen, faint, in the middle. None ever blinks */
static void lights(const view_t *v)
{
    static float was;
    static int up;
    float still = 1.0f - v->vol, own = 0.5f - 0.5f * fm_cosf(FM_TWO_PI * ui.t), tide = v->tide * v->vol + own * still * 0.35f;
    int32_t k, dim;
    uint32_t keys = 0u, half_ = 0u, full = 0u, menu = 1u << B_REC | 1u << B_ARP | 1u << B_GLO | 1u << B_FX | (snail_playing() ? 0u : 1u << B_PLAY);
    /* (the lamps have a faint light, that can be any strength up to a 24th of all they have; then an eighth, which is what the menu's buttons have; then all: LIGHTS says from where on each of them has it) */
    const float to_half = set.lights < 20u ? 9.0f : 0.30f, to_full = set.lights < 55u ? 9.0f : 0.62f + 0.005f * (float)(100u - (set.lights < 100u ? set.lights : 100u));
    if (tide > was + 1e-4f)
        up = 1;
    else if (tide < was - 1e-4f)
        up = 0;
    was = tide;
    for (k = 0; k < NKEYS; k++) {
        const float d = (float)(k > 13 ? k - 13 : 13 - k), r = up ? tide * 17.6f : tide * 14.2f, in = r - d;          /* (going out they are at the sides three quarters of the way through the breath) */
        float l;
        if (in < 0.0f || tide < 0.02f)
            continue;
        if (up)
            l = tide > 0.76f && d >= 13.0f - (tide - 0.76f) * 68.0f ? 1.0f : fm_minf(tide * 1.32f, 0.97f) - 0.055f * in;
        else
            l = tide * 1.12f - 0.22f * (1.0f - d * (1.0f / 13.0f));
        keys |= 1u << k;
        if (l >= to_full)
            full |= 1u << k;
        else if (l >= to_half)
            half_ |= 1u << k;
    }
    /* the menu's buttons, steady, at the lamps' own middle strength, of which there are two (the owner's: "the menu buttons breathe too I want them to be solid
     * medium brightness"). The keys share one faint light with
     * PLAY's green, which has no middle */
    dim = set.lights < 35u ? 1 : 2;
    if (dim != ui.lamps) {                       /* (which of the two strengths is only taken when the faint light is handed back) */
        ui.lamps = dim;
        plat_dim_ns(0u);
        plat_lights(0u, 0u, 0u, 0u, dim);
    }
    tide = fm_clampf(tide, 0.0f, 1.0f);
    plat_dim_ns(500u + (uint32_t)(int32_t)(fm_minf(3500.0f, 300.0f + 54.0f * (float)set.lights) * tide * (0.35f + 0.65f * tide)));
    plat_lights((set.lights > 85u ? menu : 0u) | (ui.want ? 1u << B_REC : 0u) | (ui.page == PG_USB || ui.page == PG_MIDI ? 1u << B_ARP : ui.page == PG_GLO || ui.page == PG_GLO2 ? 1u << B_GLO : ui.page == PG_FX ? 1u << B_FX : 0u), full, set.lights && snail_playing() ? LED_PLAY_GREEN : 0u, set.lights ? keys : 0u, dim);
    plat_lights_mid(set.lights ? menu : 0u, half_);
}

/* -------------------------------------------------------------- the screen --- */
void app_splash(void) { lcd_fill(0, 0, 240, 240, C_BLACK); }

static uint32_t blend(uint32_t a, uint32_t b, uint32_t t)      /* two of the screen's pixels, t 0..32 of b */
{
    uint32_t x = swap16(a), y = swap16(b), p, q;
    p = (x | x << 16) & 0x07E0F81Fu;
    q = (y | y << 16) & 0x07E0F81Fu;
    p = (p + (((q - p) * t) >> 5)) & 0x07E0F81Fu;
    return swap16((p | p >> 16) & 0xFFFFu);
}
static void draw_words(uint16_t *px)         /* over the last band, just drawn, as faint as they need be */
{
    uint32_t age = plat_ms() - ui.msg_t, i, a, s;
    const uint32_t top = 0;
    int32_t x;
    if (!ui.msg[0] || age >= ui.msg_ms)
        return;
    a = age < 700u ? age * 32u / 700u : ui.msg_ms - age < 1500u ? (ui.msg_ms - age) * 32u / 1500u : 32u;
    x = (240 - text_w(&FONT_B, ui.msg)) / 2;
    for (s = 0; s < WORD_H; s += WORD_S) {
        uint16_t *q = px + s * 240u;
        const uint32_t n = 240u * (WORD_H - s < WORD_S ? WORD_H - s : WORD_S);
        cv_y0 = cv_oy + (int32_t)s;
        cv_y1 = cv_y0 + (int32_t)(n / 240u);
        for (i = 0; i < n; i++)
            behind[i] = q[i];
        cv_text(x + 1, (int32_t)top + 3, &FONT_B, ui.msg, C_BLACK);
        cv_text(x - 1, (int32_t)top + 1, &FONT_B, ui.msg, C_BLACK);
        cv_text(x, (int32_t)top + 2, &FONT_B, ui.msg, (uint16_t)look_text(1.0f));
        for (i = 0; i < n; i++)
            if (q[i] != behind[i])
                q[i] = (uint16_t)blend(behind[i], q[i], a);
    }
}
/* a page's words, where this band has any of them. (cv_text works every dot of a word out before it finds that it is not in the band: eight times over, the page
 * cost more than some pictures) */
static void text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    if (y < 30 && y > -40)
        cv_text(x, y, f, s, c);
}
#define PAGE_Y 134                           /* the page: from here down, as on the siblings */
static void page_text(int32_t x, int32_t y, int32_t room, const char *t, uint16_t c)     /* the large letters if they fit */
{
    if (text_w(&FONT_B, t) <= room)
        text(x, y, &FONT_B, t, c);
    else
        text(x, y + 4, &FONT_XS, t, c);
}
static void number(char *n, uint32_t v)      /* 0..9999 */
{
    uint32_t k = 0, d;
    v = v > 9999u ? 9999u : v;
    for (d = 1000u; d; d /= 10u)
        if (v >= d || d == 1u)
            n[k++] = (char)('0' + v / d % 10u);
    n[k] = 0;
}
static void draw_page(uint32_t y0, uint16_t *px)     /* over the band from row y0: the picture dimmed under it, never gone */
{
    int32_t top = PAGE_Y - (int32_t)y0;
    uint32_t i, a = (uint32_t)(int32_t)(ui.page_a * 27.0f);
    uint16_t val = (uint16_t)look_text(ui.page_a), lab = swap16(blend(0u, swap16(val), 21u)), dim = (uint16_t)look_text(0.25f * ui.page_a);
    char n[8];
    if (top >= 30)
        return;
    for (i = top > 0 ? (uint32_t)top * 240u : 0u; i < 240u * 30u; i++)
    {                                            /* (towards black: the same as blend, for a third of the work. The page took a third as long as the maze under it) */
        uint32_t c = swap16(px[i]);
        c = (((c | c << 16) & 0x07E0F81Fu) * (32u - a) + (16u << 21 | 16u << 11 | 16u)) >> 5 & 0x07C0F81Fu;           /* (to the nearest, and green no finer than the others: greys were green under it) */
        px[i] = (uint16_t)swap16((c | c >> 16) & 0xFFFFu);
    }
    if (ui.shown == PG_USB) {
        text(6, top + 4, &FONT_B, "USB AUDIO", val);
        text(6, top + 27, &FONT_XS, set.usb_full & 2u ? "CLEAN: NO REVERB, NO ECHO" : "MIX: EVERYTHING", lab);
        text(10, top + 50, &FONT_XS, "OUTPUT", lab);
        page_text(10, top + 64, 108, set.usb_full & 2u ? "CLEAN" : "MIX", val);
        text(126, top + 50, &FONT_XS, "CONTROL", lab);
        page_text(126, top + 64, 66, set.usb_full & 1u ? "FIXED" : "MASTER", val);
        if (set.usb_full & 1u) {
            number(n, set.usb_lvl);
            text(198, top + 50, &FONT_XS, "GAIN", lab);
            page_text(198, top + 64, 42, n, val);
            cv_rect(198, top + 90, 34, 3, dim);
            cv_rect(198, top + 90, (int32_t)(set.usb_lvl * 34u / 100u), 3, val);
        }
    } else if (ui.shown == PG_GLO) {
        const uint32_t now_ = (uint32_t)snail_sounds();
        uint32_t in, all = snail_breath(&in);
        text(6, top + 4, &FONT_B, "GLOBAL", val);
        if (all && !(ui.btn >> B_GLO & 1u)) {        /* a tempo is set: how to breathe with it */
            text(6, top + 27, &FONT_XS, "BREATHE IN FOR", lab);
            number(n, in);
            text(87, top + 27, &FONT_XS, n, val);
            text(104, top + 27, &FONT_XS, "BEATS, OUT FOR", lab);
            number(n, all - in);
            text(186, top + 27, &FONT_XS, n, val);
        } else
            text(6, top + 27, &FONT_XS, set.sound == SOUND_DREAM ? "IT NEVER SETTLES" : now_ == SOUND_INVERSE ? "NO DRONE: EACH EAR ITS OWN" : now_ == SOUND_EDEN ? "THE WHOLE ORCHESTRA" : now_ == SOUND_BABEL ? "VOICES, FAR OFF" : now_ == SOUND_RUNES ? "YOU ARE HEARING DRAWINGS" : now_ == SOUND_LIMINAL ? "THERE IS NOBODY HERE" : now_ == SOUND_FATHOM ? "A LONG WAY DOWN" : now_ == SOUND_STRATUS ? "LIE BACK" : now_ == SOUND_ADDER ? "YOU ARE HEARING THE TILES" : now_ == SOUND_HOLLOW ? "IT IS LARGER THAN IT WAS" : now_ == SOUND_LIFT ? "MIND THE DOORS" : now_ == SOUND_SHORE ? "THE SEA BREATHES WITH YOU" : now_ == SOUND_BOOK ? "ALL OF IT IS PAPER" : now_ == SOUND_RUSH ? "FASTER, FOR EVER" : now_ == SOUND_TUBE ? "SOMEBODY PLAYS, FAR DOWN" : now_ == SOUND_MANSION ? "A CLOCK, A FIRE, A LUTE" : now_ == SOUND_NIGHT ? "KEEP AN EYE ON THE ROOMS" : "ONE LONG DRONE", lab);
        text(10, top + 50, &FONT_XS, "PICTURE", lab);
        page_text(10, top + 64, 54, PICTURE[set.picture], val);
        text(126, top + 50, &FONT_XS, "SOUND", lab);
        page_text(126, top + 64, 54, sound_word(set.sound), val);
        for (i = 0; i < 2u; i++) {
            int32_t x = 68 + (int32_t)i * 116, is = i ? set.drift : set.speed ? (set.speed - 30) * 100 / 120 : 0;
            number(n, i ? set.drift : set.speed);
            text(x, top + 50, &FONT_XS, i ? "DRIFT" : set.speed ? "BPM" : "SPEED", lab);
            page_text(x, top + 64, 52, i || set.speed ? n : "FREE", val);
            cv_rect(x, top + 90, 44, 3, dim);
            cv_rect(x, top + 90, is * 44 / 100, 3, val);
        }
    } else if (ui.shown == PG_GLO2) {
        text(6, top + 4, &FONT_B, "LIGHTS", val);
        text(6, top + 27, &FONT_XS, "THE KEYS AND THE BUTTONS", lab);
        text(10, top + 50, &FONT_XS, "HOW BRIGHT", lab);
        number(n, set.lights);
        page_text(10, top + 64, 54, set.lights ? n : "OFF", val);
        cv_rect(10, top + 90, 44, 3, dim);
        cv_rect(10, top + 90, (int32_t)set.lights * 44 / 100, 3, val);
    } else if (ui.shown == PG_MIDI) {
        text(6, top + 4, &FONT_B, "MIDI", val);
        text(6, top + 27, &FONT_XS, set.clock == CLOCK_IN ? (mid.hz > 0.0f ? "FOLLOWING A CLOCK" : "WAITING FOR A CLOCK") : set.clock == CLOCK_OUT ? "SENDING ITS CLOCK BY USB" : "ITS OWN TIME", lab);
        text(10, top + 50, &FONT_XS, "CLOCK", lab);
        page_text(10, top + 64, 52, CLOCK[set.clock], val);
        text(68, top + 50, &FONT_XS, "NOTES", lab);
        page_text(68, top + 64, 52, set.notes ? "ON" : "OFF", val);
        if (set.notes) {
            number(n, set.chan + 1u);
            i = set.chan > 8u ? 2u : 1u;
            n[i++] = '-';
            number(n + i, set.chan + 3u);
            text(126, top + 50, &FONT_XS, "CHANNELS", lab);
            page_text(126, top + 64, 108, n, val);
        }
    } else if (ui.shown == PG_CPU) {
        static const char *const NAME[4] = {"CPU %", "PEAK %", "DROPS", "FRAMES"};
        uint32_t is[4];
        is[0] = ui.cpu;
        is[1] = ui.peak;
        is[2] = drops();
        is[3] = (uint32_t)(int32_t)(1.0f / fm_maxf(ui.dt, 0.01f) + 0.5f);
        text(6, top + 4, &FONT_B, "PROCESSOR", val);
        text(6, top + 27, &FONT_XS, ui.store == 0u ? "NOTHING SAVED YET" : ui.store == 1u ? "SAVING OK" : "NOT SAVING", lab);
        text(118, top + 27, &FONT_XS, "DRAWING", lab);              /* (where a picture's time goes: for the workshop) */
        for (i = 0; i < 3u; i++) {
            number(n, ui.took[i]);
            text(172 + (int32_t)i * 22, top + 27, &FONT_XS, n, val);
        }
        for (i = 0; i < 4u; i++) {
            int32_t x = 10 + (int32_t)i * 58;
            number(n, is[i]);
            text(x, top + 50, &FONT_XS, NAME[i], lab);
            page_text(x, top + 64, 52, n, val);
        }
        for (i = 0; i < 2u; i++) {
            cv_rect(10 + (int32_t)i * 58, top + 90, 44, 3, dim);
            cv_rect(10 + (int32_t)i * 58, top + 90, (int32_t)((is[i] > 100u ? 100u : is[i]) * 44u / 100u), 3, val);
        }
    } else {
        static const char *const NAME[NFX] = {"SPACE", "SIZE", "TAPE", "GRAIN"};
        text(6, top + 4, &FONT_B, "EFFECTS", val);
        text(6, top + 27, &FONT_XS, "REVERB", lab);
        text(126, top + 27, &FONT_XS, "TAPE DELAY", lab);
        for (i = 0; i < NFX; i++) {
            int32_t x = 10 + (int32_t)i * 58;
            number(n, set.fx[i]);
            text(x, top + 50, &FONT_XS, NAME[i], lab);
            page_text(x, top + 64, 52, n, val);
            cv_rect(x, top + 90, 44, 3, dim);
            cv_rect(x, top + 90, (int32_t)(set.fx[i] * 44u / 100u), 3, val);
        }
    }
}
static void draw(const view_t *v, float dt)
{
    uint32_t b, t0 = plat_ms(), t1;
    look_frame(v, dt);
    t1 = plat_ms();
    ui.sum[0] += t1 - t0;
    t0 = t1;
    ui.page_a += ((ui.page ? 1.0f : 0.0f) - ui.page_a) * fm_minf(1.0f, dt * 7.0f);
    for (b = 0; b < 8u; b++) {               /* thirty rows at a time, in one half of the canvas while the other is still being sent: half a frame was only waiting for that */
        uint16_t *px = cv_px + (b & 1u) * 30u * 240u;
        cv_w = 240u;
        cv_h = 60u;
        cv_oy = cv_y0 = (int32_t)(b & 1u) * 30;
        cv_y1 = cv_y0 + 30;
        look_band(px, b * 30u, 30u);
        t1 = plat_ms();
        ui.sum[1] += t1 - t0;
        t0 = t1;
        if (ui.page_a > 0.03f)
            draw_page(b * 30u, px);
        else if (b == 7u)
            draw_words(px);
        lcd_blit(0, b * 30u, 240, 30, px);   /* (it waits for the one before first: so the half drawn next is free) */
        t1 = plat_ms();
        ui.sum[2] += t1 - t0;
        t0 = t1;
    }
    if (++ui.many >= 24u) {
        for (b = 0; b < 3u; b++) {
            ui.took[b] = (ui.sum[b] + 12u) / 24u;
            ui.sum[b] = 0u;
        }
        ui.many = 0u;
    }
}

void app_ui_init(void)
{
    look_init();                             /* (its name is on the cover) */
    ui.last = plat_ms();
    ui.dt = 0.034f;
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    float dt;
    view_t v;
    input();
    dream(now);
    if (look_over()) {                           /* it came. The first shell again, and everything as it was */
        ui.want_seed = set.home;
        ui.want = 1;
    }
    snail_dread(look_dread());
    keep();
    measure(now);
    if (ann_on() && ann_where())
        ann_say(snail_playing() ? "SNAILS PLAYING" : "SNAILS STOPPED", snail_name(), ANN_NOW);
    ann_tick(now);
    if (now - ui.last < 30u)                     /* (asked every 16 ms: every other time. At 33 it was every third) */
        return;
    dt = (float)(now - ui.last) * 0.001f;
    ui.last = now;
    ui.dt += (dt - ui.dt) * 0.06f;
    ui.t += dt * (5.0f / 60.0f);
    ui.t -= fm_floorf(ui.t);
    snail_view(&v);
    lights(&v);
    draw(&v, dt);
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)          /* the simulator's checks */
{
    view_t v;
    snail_view(&v);
    if (!strcmp(what, "playing")) *got = snail_playing();
    else if (!strcmp(what, "asleep")) *got = snail_asleep();
    else if (!strcmp(what, "seed")) *got = (int)(snail_seed() & 0xFFFFu);
    else if (!strcmp(what, "vol")) *got = (int)(v.vol * 100.0f);
    else if (!strcmp(what, "saved")) *got = ui.saved && set.seed == snail_seed();
    else if (!strcmp(what, "world_changed")) {
        static uint32_t was = 99u;
        *got = look_world(snail_seed()) != was;
        was = look_world(snail_seed());
    } else if (!strcmp(what, "page")) *got = (int)ui.page;
    else if (!strcmp(what, "picture")) *got = set.picture;
    else if (!strcmp(what, "sound")) *got = snail_sounds();
    else if (!strcmp(what, "lights")) *got = (int)set.lights;
    else if (!strcmp(what, "dream")) *got = set.sound == SOUND_DREAM;
    else if (!strcmp(what, "another")) {         /* another sound than when it was last asked */
        static int heard = -1;
        *got = snail_sounds() != heard && (uint32_t)snail_sounds() == sound_of(snail_seed());
        heard = snail_sounds();
    }
    else if (!strcmp(what, "rolled")) {      /* 1: the effects are what this shell's seed rolls */
        uint8_t f[NFX];
        shell_fx(snail_seed(), sound_of(snail_seed()), f);
        *got = !memcmp(f, set.fx, NFX);
    } else if (!strcmp(what, "frames")) *got = (int)(1.0f / ui.dt + 0.5f);
    else if (!strcmp(what, "speed")) *got = set.speed;
    else if (!strcmp(what, "drift")) *got = set.drift;
    else if (!strcmp(what, "clock")) *got = set.clock;
    else if (!strcmp(what, "notes")) *got = set.notes;
    else if (!strcmp(what, "chan")) *got = set.chan;
    else if (!strcmp(what, "played")) *got = saw_.ons > 0u, saw_.ons = 0;       /* notes went out since last asked */
    else if (!strcmp(what, "held")) {
        uint32_t i;
        for (*got = 0, i = 0; i < 24u; i++)
            *got += mid.held[i].on;
    } else if (!strcmp(what, "clocks")) *got = saw_.clocks > 55u && saw_.clocks < 85u, saw_.clocks = 0;     /* (in a second and a half, a new shell) */
    else if (!strcmp(what, "even")) *got = saw_.clocks > 100u && saw_.hi - saw_.lo < 3u;       /* the gaps between clocks alike, to 2 ms */
    else if (!strcmp(what, "follow")) *got = (int)(mid.hz * 10.0f + 0.5f);
    else if (!strcmp(what, "beat")) *got = (int)(v.beat * 10.0f + 0.5f);
    else if (!strcmp(what, "space")) *got = set.fx[FX_SPACE];
    else if (!strcmp(what, "size")) *got = set.fx[FX_SIZE];
    else if (!strcmp(what, "tape")) *got = set.fx[FX_TAPE];
    else if (!strcmp(what, "grain")) *got = set.fx[FX_GRAIN];
    else if (!strcmp(what, "usb_full")) *got = set.usb_full;
    else if (!strcmp(what, "usb_lvl")) *got = set.usb_lvl;
    else if (!strcmp(what, "changed")) {     /* 1: another shell since this was last asked */
        static uint32_t seen;
        *got = snail_seed() != seen;
        seen = snail_seed();
    } else return 0;
    return 1;
}
#endif
