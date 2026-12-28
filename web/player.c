/* SPDX-License-Identifier: MPL-2.0 */
/* Snails in a web page: the same sound and picture as the FM-1's, compiled for the browser (web/build.sh). */
#include "../app/dsp/snail.h"
#include "../app/dsp/look.h"
#define EX(n) __attribute__((export_name(#n)))
void *memset(void *d, int v, unsigned long n) { char *p = d; while (n--) *p++ = (char)v; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { char *p = d; const char *q = s; while (n--) *p++ = *q++; return d; }
static int32_t lr[512];
static float out[512];
static uint16_t px[LOOK_W * LOOK_W];
static uint32_t rgba[LOOK_W * LOOK_W];
static view_t v;
EX(start) void start(uint32_t seed) { snail_init(seed); look_init(); }   /* pick, sound and fx first */
EX(play) void play(int on) { snail_play(on); }
EX(grow) int grow(uint32_t seed) { return snail_new(seed); }
EX(pick) void pick(int w) { look_pick(w); }
EX(sound) void sound(int m) { snail_sound(m); }
EX(fx) void fx(uint32_t k, uint32_t n) { snail_fx(k, n); }
EX(speed) void speed(uint32_t n) { snail_speed(n); }
EX(bpm) void bpm(uint32_t n) { snail_bpm(n); }
EX(drift) void drift(uint32_t n) { snail_drift(n); }
EX(own) uint32_t own(uint32_t seed) { return shell_sound(seed); }
EX(roll) uint32_t roll(uint32_t seed, uint32_t sound) { uint8_t f[NFX]; shell_fx(seed, sound, f); return f[0] | (uint32_t)f[1] << 8 | (uint32_t)f[2] << 16 | (uint32_t)f[3] << 24; }
EX(seed) uint32_t seed_now(void) { return snail_seed(); }
EX(world) uint32_t world(uint32_t seed) { return look_world(seed); }
EX(name) const char *name(void) { return snail_name(); }
EX(render) float *render(void)                    /* 256 frames, left and right in turn */
{
    uint32_t i;
    snail_render(lr, 256, 8388608.0f);
    for (i = 0; i < 512; i++) out[i] = (float)lr[i] * (1.0f / 8388608.0f);
    return out;
}
EX(draw) uint32_t *draw(float dt)
{
    uint32_t i;
    snail_view(&v);
    look_frame(&v, dt);
    look_band(px, 0, LOOK_W);
    for (i = 0; i < LOOK_W * LOOK_W; i++) {
        uint32_t c = ((uint32_t)px[i] >> 8 | (uint32_t)px[i] << 8) & 0xFFFFu, r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
        rgba[i] = 0xFF000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
    }
    return rgba;
}
EX(beat) float beat(void) { return v.beat; }
EX(breath) float breath(void) { return v.breath; }
EX(depth) float depth(void) { return v.depth; }
EX(vol) float vol(void) { return v.vol; }
