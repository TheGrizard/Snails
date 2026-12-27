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
    uint32_t version;                    /* 3 (2: before GLO and FX; 1: before USB AUDIO) */
    uint32_t seed;                       /* the shell it was on when it was last stopped */
    uint8_t usb_full, usb_lvl;           /* USB AUDIO's CONTROL (bit 0: FIXED) and OUTPUT (bit 1: CLEAN); GAIN 0..100 */
    uint8_t picture, sound;              /* GLO: 0 REC deals it, or 1 + a world (PICTURE); SOUND_DRONE, SOUND_INVERSE */
    uint8_t fx[4];                       /* SPACE, SIZE, TAPE, GRAIN: 0..100 */
    uint32_t rsv[3];
} settings_t;
static settings_t set;

static struct {
    uint32_t btn, last, quiet_t, seeds, want_seed;
    uint8_t want, saved;                 /* want: 1 a new shell, 2 the same one, the other way of sounding */
    char msg[24];
    uint32_t msg_t, msg_ms;              /* when the words came, how long they stay */
    uint32_t page, shown, page_t;        /* the page open (PG_), the one still fading; when it was last touched */
    float t, page_a;                     /* page_a: how far the page has faded in, 0..1 */
    uint32_t home_t, cpu, peak, read_t;  /* HOME's reading: when it was pressed; the load now, and the most this shell took */
    uint32_t xr_seen, xr_save, save_t;   /* the sound's drops: a save makes one that nobody hears, kept apart */
    float dt;                            /* a frame's length, smoothed */
    uint8_t store;                       /* 0 nothing saved yet since switched on, 1 it worked, 2 it didn't */
} ui;
enum { PG_NONE, PG_USB, PG_GLO, PG_FX, PG_CPU };
/* PICTURE's choices, in the owner's order; the first leaves it to REC */
static const char *const PICTURE[5] = {"REC PICKS", "LIDS", "TRAILS", "SAND", "FUR"};
static const int8_t WORLD[5] = {-1, W_LIDS, W_TRAILS, W_SAND, W_FUR};
#define WORD_H 26u
static PLAT_POOL uint16_t behind[240u * WORD_H];   /* the picture under the words, to fade them over it */

/* ------------------------------------------------------------------ sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    float g;
    while (plat_midi_in(&pkt, &port))
        ;                                /* nobody plays a snail */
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

static void chosen(void)                 /* GLO's and FX's settings, to the picture and the sound */
{
    uint32_t i;
    look_pick(WORLD[set.picture]);
    snail_sound(set.sound);
    for (i = 0; i < NFX; i++)
        snail_fx(i, set.fx[i]);
}
static void usb_set(void) { plat_usb_audio_full(set.usb_full & 1u); snail_clean(set.usb_full >> 1 & 1u); }

void app_init(void)
{
    const uint8_t *id = plat_chip_uid();
    uint32_t i;
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC || set.version < 1u || set.version > 3u) {
        set.magic = SET_MAGIC;
        set.version = 0u;
        set.seed = 0u;
        for (i = 0; i < 3u; i++)
            set.rsv[i] = 0u;
    }
    if (set.version < 2u || set.usb_full > 3u || set.usb_lvl > 100u) {   /* new, or from before USB AUDIO: its shell kept */
        set.usb_full = 0u;                                               /* as the siblings start: MIX, MASTER, 80 */
        set.usb_lvl = 80u;
        set.version = 2u;
    }
    if (set.version < 3u || set.picture > 4u || set.sound > 1u) {        /* new, or from before GLO and FX: the rest kept */
        set.picture = 0u;
        set.sound = SOUND_DRONE;
        for (i = 0; i < NFX; i++)
            set.fx[i] = i == FX_SIZE ? 60u : i == FX_GRAIN ? 25u : 0u;
        set.version = 3u;
    }
    for (i = 0; i < NFX; i++)
        set.fx[i] = set.fx[i] > 100u ? 100u : set.fx[i];
    usb_set();
    chosen();
    ui.seeds = set.seed;
    for (i = 0; i < 16u && id; i++)
        ui.seeds = ui.seeds * 31u + id[i];
    ui.saved = set.seed != 0u;
    snail_init(set.seed ? set.seed : fresh_seed());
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
    shell_fx(seed, set.fx);
    for (i = 0; i < NFX; i++)
        snail_fx(i, set.fx[i]);
}
static void grow(void)
{
    uint32_t i = 0;
    do
        ui.want_seed = fresh_seed();
    while (look_world(ui.want_seed) == look_world(snail_seed()) && (look_world(ui.want_seed) != W_LIDS || i++ < 1u));
    /* (never the same picture twice running, but the lids, his favourite, may now and then) */
    ui.want = 1;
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
/* GLO: K1 PICTURE, K3 SOUND. The picture changes at once, through the dark; the sound dissolves into the same shell, the
 * other way of hearing it */
static const char *glo_input(int32_t k1, int32_t k3)
{
    const char *say = 0;
    int32_t p = (int32_t)set.picture + k1;
    p = p < 0 ? 0 : p > 4 ? 4 : p;
    if (k1 && p != (int32_t)set.picture) {
        set.picture = (uint8_t)p;
        chosen();
        ui.saved = 0;
        say = PICTURE[p];
    }
    if (k3 && (k3 > 0 ? SOUND_INVERSE : SOUND_DRONE) != (int)set.sound) {
        set.sound = k3 > 0 ? SOUND_INVERSE : SOUND_DRONE;
        ui.saved = 0;
        if (!ui.want)
            ui.want_seed = snail_seed();
        ui.want = 2;
        say = k3 > 0 ? "INVERSE" : "DRONE";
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
static void page_input(uint32_t down)
{
    static const uint8_t EN[4] = {EN_K1, EN_K2, EN_K3, EN_K4};
    int32_t k[4];
    uint32_t i, hit = down >> B_ARP & 1u ? PG_USB : down >> B_GLO & 1u ? PG_GLO : down >> B_FX & 1u ? PG_FX : PG_NONE;
    const char *say = 0;
    for (i = 0; i < 4u; i++)
        k[i] = plat_enc(EN[i]);
    if (hit) {
        ui.page = ui.page == hit ? PG_NONE : hit;
        if (ui.page)
            ui.shown = ui.page;
        ui.page_t = plat_ms();
        ui.msg[0] = 0;
        if (ann_on())
            ann_say(!ui.page ? "SNAILS" : ui.page == PG_USB ? "USB AUDIO" : ui.page == PG_GLO ? "GLOBAL" : "EFFECTS", 0, ANN_NOW);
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
        say = glo_input(way(k[0]), way(k[2]));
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
    if (down >> B_REC & 1u)
        grow();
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
        snail_sound(set.sound);
        snail_new(ui.want_seed);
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

static void keep(void)                       /* the shell and USB AUDIO remembered, once it is silent: a write stops the sound */
{
    uint32_t now = plat_ms();
    if (!snail_asleep()) {
        ui.quiet_t = now;
        return;
    }
    if (ui.saved || now - ui.quiet_t < 500u)
        return;
    set.seed = snail_seed();
    ui.store = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? 1u : 2u;
    ui.save_t = plat_ms() | 1u;
    ui.saved = 1;
}

/* the keys breathe: the light spreads from the middle as the breath comes in, and draws back; none ever blinks */
static void lights(const view_t *v)
{
    float still = 1.0f - v->vol, own = 0.5f - 0.5f * fm_cosf(FM_TWO_PI * ui.t), tide = v->tide * v->vol + own * still * 0.35f;
    int32_t k, r = (int32_t)(tide * 13.6f);
    uint32_t keys = 0;
    for (k = 0; k < NKEYS; k++)
        if (k - 13 <= r && 13 - k <= r)
            keys |= 1u << k;
    plat_dim_ns(500u + (uint32_t)(int32_t)(2300.0f * tide));
    plat_lights((ui.want ? 1u << B_REC : 0u) | (ui.page == PG_USB ? 1u << B_ARP : ui.page == PG_GLO ? 1u << B_GLO : ui.page == PG_FX ? 1u << B_FX : 0u), 0u, 1u << B_REC | (snail_playing() ? LED_PLAY_GREEN : 1u << B_PLAY), keys, 1);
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
static void draw_words(uint32_t top)         /* over the band just drawn, at row top of it, as faint as they need be */
{
    uint32_t age = plat_ms() - ui.msg_t, i, a;
    uint16_t *px = cv_px + top * 240u;
    int32_t x;
    if (!ui.msg[0] || age >= ui.msg_ms)
        return;
    a = age < 700u ? age * 32u / 700u : ui.msg_ms - age < 1500u ? (ui.msg_ms - age) * 32u / 1500u : 32u;
    for (i = 0; i < 240u * WORD_H; i++)
        behind[i] = px[i];
    x = (240 - text_w(&FONT_B, ui.msg)) / 2;
    cv_text(x + 1, (int32_t)top + 3, &FONT_B, ui.msg, C_BLACK);
    cv_text(x - 1, (int32_t)top + 1, &FONT_B, ui.msg, C_BLACK);
    cv_text(x, (int32_t)top + 2, &FONT_B, ui.msg, (uint16_t)look_text(1.0f));
    for (i = 0; i < 240u * WORD_H; i++)
        if (px[i] != behind[i])
            px[i] = (uint16_t)blend(behind[i], px[i], a);
}
#define PAGE_Y 134                           /* the page: from here down, as on the siblings */
static void page_text(int32_t x, int32_t y, int32_t room, const char *t, uint16_t c)     /* the large letters if they fit */
{
    if (text_w(&FONT_B, t) <= room)
        cv_text(x, y, &FONT_B, t, c);
    else
        cv_text(x, y + 4, &FONT_XS, t, c);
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
static void draw_page(uint32_t y0)           /* over the band from row y0: the picture dimmed under it, never gone */
{
    int32_t top = PAGE_Y - (int32_t)y0;
    uint32_t i, a = (uint32_t)(int32_t)(ui.page_a * 27.0f);
    uint16_t val = (uint16_t)look_text(ui.page_a), lab = swap16(blend(0u, swap16(val), 21u)), dim = (uint16_t)look_text(0.25f * ui.page_a);
    char n[8];
    if (top >= 60)
        return;
    for (i = top > 0 ? (uint32_t)top * 240u : 0u; i < 240u * 60u; i++)
        cv_px[i] = (uint16_t)blend(cv_px[i], 0u, a);
    if (ui.shown == PG_USB) {
        cv_text(6, top + 4, &FONT_B, "USB AUDIO", val);
        cv_text(6, top + 27, &FONT_XS, set.usb_full & 2u ? "CLEAN: NO REVERB, NO ECHO" : "MIX: EVERYTHING", lab);
        cv_text(10, top + 50, &FONT_XS, "OUTPUT", lab);
        page_text(10, top + 64, 108, set.usb_full & 2u ? "CLEAN" : "MIX", val);
        cv_text(126, top + 50, &FONT_XS, "CONTROL", lab);
        page_text(126, top + 64, 66, set.usb_full & 1u ? "FIXED" : "MASTER", val);
        if (set.usb_full & 1u) {
            number(n, set.usb_lvl);
            cv_text(198, top + 50, &FONT_XS, "GAIN", lab);
            page_text(198, top + 64, 42, n, val);
            cv_rect(198, top + 90, 34, 3, dim);
            cv_rect(198, top + 90, (int32_t)(set.usb_lvl * 34u / 100u), 3, val);
        }
    } else if (ui.shown == PG_GLO) {
        cv_text(6, top + 4, &FONT_B, "GLOBAL", val);
        cv_text(6, top + 27, &FONT_XS, set.sound == SOUND_INVERSE ? "NO DRONE: EACH EAR ITS OWN" : "ONE LONG DRONE", lab);
        cv_text(10, top + 50, &FONT_XS, "PICTURE", lab);
        page_text(10, top + 64, 108, PICTURE[set.picture], val);
        cv_text(126, top + 50, &FONT_XS, "SOUND", lab);
        page_text(126, top + 64, 112, set.sound == SOUND_INVERSE ? "INVERSE" : "DRONE", val);
    } else if (ui.shown == PG_CPU) {
        static const char *const NAME[4] = {"CPU %", "PEAK %", "DROPS", "FRAMES"};
        uint32_t is[4];
        is[0] = ui.cpu;
        is[1] = ui.peak;
        is[2] = drops();
        is[3] = (uint32_t)(int32_t)(1.0f / fm_maxf(ui.dt, 0.01f) + 0.5f);
        cv_text(6, top + 4, &FONT_B, "PROCESSOR", val);
        cv_text(6, top + 27, &FONT_XS, ui.store == 0u ? "NOTHING SAVED YET" : ui.store == 1u ? "SAVING OK" : "NOT SAVING", lab);
        for (i = 0; i < 4u; i++) {
            int32_t x = 10 + (int32_t)i * 58;
            number(n, is[i]);
            cv_text(x, top + 50, &FONT_XS, NAME[i], lab);
            page_text(x, top + 64, 52, n, val);
        }
        for (i = 0; i < 2u; i++) {
            cv_rect(10 + (int32_t)i * 58, top + 90, 44, 3, dim);
            cv_rect(10 + (int32_t)i * 58, top + 90, (int32_t)((is[i] > 100u ? 100u : is[i]) * 44u / 100u), 3, val);
        }
    } else {
        static const char *const NAME[NFX] = {"SPACE", "SIZE", "TAPE", "GRAIN"};
        cv_text(6, top + 4, &FONT_B, "EFFECTS", val);
        cv_text(6, top + 27, &FONT_XS, "REVERB", lab);
        cv_text(126, top + 27, &FONT_XS, "TAPE DELAY", lab);
        for (i = 0; i < NFX; i++) {
            int32_t x = 10 + (int32_t)i * 58;
            number(n, set.fx[i]);
            cv_text(x, top + 50, &FONT_XS, NAME[i], lab);
            page_text(x, top + 64, 52, n, val);
            cv_rect(x, top + 90, 44, 3, dim);
            cv_rect(x, top + 90, (int32_t)(set.fx[i] * 44u / 100u), 3, val);
        }
    }
}
static void draw(const view_t *v, float dt)
{
    uint32_t b;
    look_frame(v, dt);
    ui.page_a += ((ui.page ? 1.0f : 0.0f) - ui.page_a) * fm_minf(1.0f, dt * 7.0f);
    for (b = 0; b < 4u; b++) {
        lcd_sync();                          /* (cv_begin without its fill: every pixel is drawn) */
        cv_w = 240u;
        cv_h = 60u;
        cv_oy = cv_y0 = 0;
        cv_y1 = 60;
        look_band(cv_px, b * 60u, 60u);
        if (ui.page_a > 0.03f)
            draw_page(b * 60u);
        else if (b == 3u)
            draw_words(27u);
        cv_blit(0, b * 60u);
    }
}

void app_ui_init(void)
{
    static uint8_t once;
    look_init();
    if (!once) {
        once = 1;
        words("SNAILS", 4500u);
    }
    ui.last = plat_ms();
    ui.dt = 0.034f;
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    float dt;
    view_t v;
    input();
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
    else if (!strcmp(what, "rolled")) {      /* 1: the effects are what this shell's seed rolls */
        uint8_t f[NFX];
        shell_fx(snail_seed(), f);
        *got = !memcmp(f, set.fx, NFX);
    } else if (!strcmp(what, "frames")) *got = (int)(1.0f / ui.dt + 0.5f);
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
