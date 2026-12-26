/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the app. Two buttons: REC grows a new shell, PLAY stops and starts it; MASTER is the volume. Everything else
 * on the panel only breathes. Part of the unity build (device/unity.c, host/plat_host.c): gfx.c, announce.c in scope. */
#include "fastmath.h"
#include "dsp/snail.h"
#include "dsp/look.h"

#define SET_MAGIC 0x314C4E53u            /* "SNL1" */
typedef struct {
    uint32_t magic;
    uint32_t version;                    /* 1 */
    uint32_t seed;                       /* the shell it was on when it was last stopped */
    uint32_t rsv[5];
} settings_t;
static settings_t set;

static struct {
    uint32_t btn, last, quiet_t, seeds, want_seed;
    uint8_t want, saved, pairs, slow, timed;   /* pairs: the picture drawn two pixels at a time (draw) */
    char msg[24];
    uint32_t msg_t, msg_ms;              /* when the words came, how long they stay */
    float t;
} ui;
#define WORD_H 26u
static PLAT_POOL uint16_t behind[240u * WORD_H];   /* the picture under the words, to fade them over it */

/* ------------------------------------------------------------------ sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port))
        ;                                /* nobody plays a snail */
    snail_render(lr, n, (float)master_q12 / 4096.0f * 8300000.0f);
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

void app_init(void)
{
    const uint8_t *id = plat_chip_uid();
    uint32_t i;
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC || set.version != 1u || !set.seed) {
        set.magic = SET_MAGIC;
        set.version = 1u;
        set.seed = 0u;
        for (i = 0; i < 5u; i++)
            set.rsv[i] = 0u;
    }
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
static void grow(void)
{
    ui.want_seed = fresh_seed();
    ui.want = 1;
}
static void input(void)
{
    uint32_t btn = plat_buttons(), down = btn & ~ui.btn;
    ui.btn = btn;
    if (down >> B_REC & 1u)
        grow();
    else if (down >> B_PLAY & 1u) {
        int on = !snail_playing();
        snail_play(on);
        if (ann_on())
            ann_say(on ? "PLAYING" : "STOPPED", 0, ANN_NOW);
    }
    if (ui.want && snail_new(ui.want_seed)) {    /* (one still coming in: the newest press waits its turn) */
        ui.want = 0;
        ui.saved = 0;
        snail_play(1);
        app_say(snail_name(), "");
        ui.msg_ms = 5200u;
    }
}
void app_input_only(void) { input(); }

static void keep(void)                       /* the shell remembered, once it is silent: a write stops the sound */
{
    uint32_t now = plat_ms();
    if (!snail_asleep()) {
        ui.quiet_t = now;
        return;
    }
    if (ui.saved || now - ui.quiet_t < 500u)
        return;
    set.seed = snail_seed();
    plat_store_save(OBJ_SETTINGS, &set, sizeof set);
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
    plat_lights(ui.want ? 1u << B_REC : 0u, 0u, 1u << B_REC | (snail_playing() ? LED_PLAY_GREEN : 1u << B_PLAY), keys, 1);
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
static void draw(const view_t *v, float dt)
{
    uint32_t b, t0 = plat_ticks24(), t = 0u;
    look_frame(v, dt);
    for (b = 0; b < 4u; b++) {
        lcd_sync();                          /* (cv_begin without its fill: every pixel is drawn) */
        cv_w = 240u;
        cv_h = 60u;
        cv_oy = cv_y0 = 0;
        cv_y1 = 60;
        t0 = plat_ticks24();
        look_band(cv_px, b * 60u, 60u, ui.pairs);
        t += plat_ticks24() - t0;
        if (b == 3u)
            draw_words(27u);
        cv_blit(0, b * 60u);
    }
    /* how long the picture takes with the sound playing: too long over the first frames, and it is drawn two pixels at
     * a time from then on (settled in the dark at power-on, so nobody sees it change; looked at again only to help) */
    if (v->vol > 0.02f && !ui.pairs) {
        ui.slow += t > 30000u * PLAT_TICKS_PER_US ? 1u : 0u;
        ui.timed++;
        if (ui.timed >= 8u) {
            if (ui.slow >= 5u)
                ui.pairs = 1;
            ui.slow = ui.timed = 0u;
        }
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
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    float dt;
    view_t v;
    input();
    keep();
    if (ann_on() && ann_where())
        ann_say(snail_playing() ? "SNAILS PLAYING" : "SNAILS STOPPED", snail_name(), ANN_NOW);
    ann_tick(now);
    if (now - ui.last < 33u)
        return;
    dt = (float)(now - ui.last) * 0.001f;
    ui.last = now;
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
    else if (!strcmp(what, "changed")) {     /* 1: another shell since this was last asked */
        static uint32_t seen;
        *got = snail_seed() != seen;
        seen = snail_seed();
    } else return 0;
    return 1;
}
#endif
