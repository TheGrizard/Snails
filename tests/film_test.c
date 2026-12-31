/* SPDX-License-Identifier: MPL-2.0 */
/* The pictures, one into another, for a long time: built to stop at the first byte read or written out of place. And the story: that it comes, once, and goes back to the beginning */
#include <stdio.h>
#include "../app/dsp/snail.h"
#include "../app/dsp/look.c"
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)
int main(void)
{
    static uint16_t px[LOOK_W * 30];
    static int32_t lr[512];
    unsigned seed, seen[NWORLD] = {0}, ways[6] = {0}, cuts = 0, pics = 0, kinds = 0, dives = 0, hung = 0;
    view_t v;
    for (seed = 1; seed <= 6; seed++) {
        double acc = 0;
        unsigned f, was = 0;
        snail_sound((int)(seed % NSOUND));
        look_story(60, seed * 25, seed * 20);
        snail_init(seed * 7919u); look_pick(seed == 6 ? -1 : LOOK_FILM); look_init(); snail_play(1);
        for (f = 0; f < 23 * 60 * 6; f++) {
            uint32_t y;
            acc += 172.265625 / 23;
            while (acc >= 1) { snail_render(lr, 256, 1.0f); acc -= 1; }
            snail_dread(look_dread());
            if (seed == 6 && f % (23 * 24) == 23 * 23) { look_leave(); look_deeper(); snail_new(f * 31u + 7u); }
            if (seed == 5 && f % (23 * 40) == 23 * 39) { snail_sound((int)((f / 7) % NSOUND)); snail_melt(f * 17u + 3u); }
            snail_view(&v);
            look_frame(&v, 1.0f / 23);
            for (y = 0; y < LOOK_W; y += 30) look_band(px, y, 30);
            seen[K.world]++;
            if ((F.phase == F_HOLD && was != F_HOLD) || (F.phase == F_DARK && was != F_DARK)) { ways[F.by]++; cuts++; }
            if (F.phase == F_DIVE && was != F_DIVE) dives++;
            if (F.phase == F_OUT && was != F_OUT && F.by == BY_BACK) { film_hang(); hung += F.small > 0.0f; }
            if (F.by == BY_WALK && F.t < 0.01f && F.phase == F_LIVE) ways[BY_WALK]++;
            if (f % (23 * 50) == 23 * 49) { if (seed & 1) look_want((int)(f / 3 % NWORLD)); look_next(); }
            was = F.phase;
            pics += F.pic >= 0;
            if (MAZY(K.world)) kinds |= 1u << OLD((int32_t)K.mx, (int32_t)K.my);
        }
    }
    {                                                /* switched on, it is a book, and shut; and it opens */
        uint32_t f, shut = 0;
        F.on = 0u;
        look_init(); look_pick(LOOK_FILM); snail_sound(SOUND_BOOK); snail_init(77u); look_want(W_BOOK); snail_play(1);
        for (f = 0; f < 25 * 12; f++) {
            for (seed = 0; seed < 7; seed++) snail_render(lr, 256, 1.0f);
            snail_view(&v);
            look_frame(&v, 0.04f);
            if (K.world == W_BOOK && M.book.shut > 0.0f) shut++;
        }
        CHECK(shut > 25 * 5 && shut < 25 * 10 && K.world == W_BOOK && M.book.shut <= 0.0f, "it doesn't begin with a book, shut, that opens (%u)", shut);
    }
    {                                                /* and so it is where a picture was chosen, and kept: the book first, and then on to that, which stays; and AUTO's picture with a sound of its own */
        static const uint8_t KEPT[5] = {W_LIDS, W_SAND, W_MAZE, W_WATCH, W_BOOK};
        uint32_t f, k, y;
        for (k = 0; k < 6; k++) {
            uint32_t shut = 0, open_ = 0, there = 0;
            const uint32_t w = k < 5 ? KEPT[k] : W_BOOK;
            F.on = 0u;
            look_init(); look_pick(k < 5 ? (int)w : LOOK_FILM); look_cover(); snail_sound(SOUND_EDEN); snail_init(177u + k); snail_play(1);
            for (f = 0; f < 25 * 16; f++) {
                for (seed = 0; seed < 7; seed++) snail_render(lr, 256, 1.0f);
                snail_view(&v);
                look_frame(&v, 0.04f);
                for (y = 0; y < LOOK_W; y += 30) look_band(px, y, 30);
                if (K.world == W_BOOK) { if (M.book.shut > 0.0f) shut++; else open_++; }
                there = K.world == w ? there + 1u : 0u;
                if (!f) CHECK(K.world == W_BOOK && M.book.shut > 0.0f, "switched on with picture %u kept, it isn't the book, shut", w);
            }
            CHECK(shut > 25 * 5 && shut < 25 * 10 && open_ > 20 && there > 25 * 3, "picture %u kept: shut %u, open %u, there %u", w, shut, open_, there);
        }
    }
    printf("the film: %u cuts in half an hour (melted %u, in the dark %u, through a window %u, seen to be a picture %u; and walked on %u; turned over like a page %u; into a picture %u times, and %u came to hang on a wall); a picture on the maze's wall for %.0f s\n", cuts, ways[0], ways[1], ways[2], ways[3], ways[4], ways[5], dives, hung, pics / 23.0);
    for (seed = 0; seed < NWORLD; seed++) if (!seen[seed]) printf("(picture %u never came)\n", seed);
    CHECK(cuts > 20 && ways[0] && ways[1] && ways[2] && ways[5], "the film doesn't cut");
    CHECK(kinds, "nowhere");
    /* it comes: everything goes dark, once; and from another shell it begins again, with nothing behind */
    {
        uint32_t base, f, over = 0, at = 0;
        double acc = 0;
        look_story(100, 215, 150);
        snail_sound(SOUND_DRONE); snail_init(3); look_pick(W_RAIN); look_init(); snail_play(1);
        for (f = 0; f < 10 * 60 * 12 && !over; f++) {
            acc += 172.265625 / 10;
            while (acc >= 1) { snail_render(lr, 256, 1.0f); acc -= 1; }
            snail_view(&v);
            look_frame(&v, 0.1f);
            if (look_over()) { over = 1; at = f; }
        }
        CHECK(over && K.lit < 0.12f, "it never came, or not in the dark (%.2f)", (double)K.lit);
        CHECK(!look_over() && look_near(&base) == 0 && base == 0, "it comes twice");
        printf("the one a turn behind came after %.1f minutes, in the dark\n", at / 600.0);
        snail_new(4);
        for (f = 0; f < 300; f++) {
            acc += 172.265625 / 10;
            while (acc >= 1) { snail_render(lr, 256, 1.0f); acc -= 1; }
            snail_view(&v);
            look_frame(&v, 0.1f);
        }
        CHECK(K.lit > 0.5f, "it stays dark");
        look_story(0, LOOK_SAME, 0);
        look_deeper();
        look_frame(&v, 0.1f);
        CHECK(look_near(&base) == 0 && base == 0 && look_dread() <= 0.0f, "SHADOW at 0, and something is there");
    }
    printf(fails ? "FAILED\n" : "ok\n");
    return fails != 0;
}
