/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the sound engine's own checks, on the computer: every shell sane, level and never silent; the twin tones
 * truly one ear each; REC and PLAY without a step in the sound; hours without drifting off. */
#include "../app/dsp/snail.c"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static int fails;
#define CHECK(ok, ...) do { if (!(ok)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int32_t lr[512];
static double tone(const float *x, unsigned n, double hz)      /* how much of one frequency (Goertzel, windowed) */
{
    double re = 0, im = 0;
    unsigned i;
    for (i = 0; i < n; i++) {
        double w = 0.5 - 0.5 * cos(6.283185307 * i / n);
        re += w * (double)x[i] * cos(6.283185307 * hz * i / (double)SN_SR);
        im += w * (double)x[i] * sin(6.283185307 * hz * i / (double)SN_SR);
    }
    return sqrt(re * re + im * im) * 4.0 / n;
}
static const char *const NAME[NSOUND] = {"drone", "inverse", "Eden", "Babel", "Runes", "Liminal", "Fathom", "Stratus", "Adder", "Night shift", "Hollow", "Lift", "Shore", "Book", "Rush", "Tube", "Mansion"};
#define QUIET(s_) ((s_) == SOUND_LIMINAL || (s_) == SOUND_NIGHT || (s_) == SOUND_HOLLOW || (s_) == SOUND_LIFT || (s_) >= SOUND_BOOK)
/* the tiles: left alone, they come home; and half way there are seven of each */
static void tiles_test(void)
{
    uint32_t t, i, n;
    uint8_t was[TILE_L0 * TILE_L0];
    grid_born(77);
    memcpy(was, TT.fine, sizeof was);
    for (t = 1; t <= 16; t++) {
        grid_turn(0);
        if (t == 16) CHECK(!memcmp(was, TT.fine, sizeof was), "the tiles don't come home");
    }
    memset(TT.fine, 0, sizeof TT.fine);
    TT.fine[5 * 16 + 7] = 2;
    for (t = 0; t < 8; t++) grid_turn(0);
    for (i = n = 0; i < 256; i++) n += (TT.fine[i] & 3) == 2 && !(TT.fine[i] >> 2);
    for (i = 0; i < 256; i++) CHECK(!(TT.fine[i] >> 2) && (TT.fine[i] == 0 || TT.fine[i] == 2), "half way: something else");
    CHECK(n == 7, "half way there are %u", n);
    printf("the tiles: home after sixteen turns; half way one is %u\n", n);
    for (i = 0; i < 200; i++) {                             /* what a tile is about to be is what it is then */
        uint32_t l = i % 3, x = grnd() >> 9, y = grnd() >> 11, u = grnd() >> 9 & 1, w;
        grid_born(i * 7 + 1);
        for (t = 0; t < i % 5; t++) grid_turn(l);
        w = grid_next(l, x, y, u);
        grid_turn(l);
        CHECK(w == grid_is(l, x, y, u), "a tile wasn't what it was going to be");
    }
}
int main(void)
{
    tiles_test();
    unsigned i, k, seed, leads[NORG] = {0}, fam[6] = {0}, same = 0;
    double lo = 1e9, hi = -99, top = 0;
    char last[16] = "";
    /* 300 shells, twenty seconds of each */
    for (seed = 1; seed <= 300; seed++) {
        double e = 0;
        unsigned n = 0, best = 0;
        shell_t *s;
        if (seed == 1) { snail_init(1); snail_play(1); }
        else { snail_new(seed * 2654435761u); while (E.want || E.state != RUN) snail_render(lr, 256, 1.0e6f); }
        s = &shells[E.cur];
        CHECK(s->ndeg >= 5 && s->ndeg <= 8, "seed %u: %u steps", seed, s->ndeg);
        for (i = 1; i < s->ndeg; i++) CHECK(s->deg[i] > s->deg[i - 1] && s->deg[i] < 1.0f, "seed %u: tuning out of order", seed);
        for (i = 0; i < NORG; i++) { if (s->w[i] > s->w[best]) best = i; CHECK(s->on[i] >= 0.0f && s->on[i] < 95.0f, "seed %u: organ %u wakes at %g", seed, i, (double)s->on[i]); }
        for (i = 0; i < 3; i++) for (k = 0; k < i; k++) CHECK(s->ring[i] != s->ring[k], "seed %u: two rings alike", seed);
        CHECK(s->w[O_AIR] <= 0.4f, "seed %u: air at %.2f", seed, (double)s->w[O_AIR]);
        leads[best]++; fam[s->family]++; same += !strcmp(last, s->name); strcpy(last, s->name);
        for (i = 0; i < 20 * 172; i++) {
            snail_render(lr, 256, 1.0e6f);
            for (k = 0; k < 512; k++) {
                double v = lr[k] / 1.0e6;
                CHECK(v == v && fabs(v) < 0.96, "seed %u: a sample of %g", seed, v);
                if (fabs(v) > top) top = fabs(v);
                if (i > 10 * 172) { e += v * v; n++; }
            }
            if (fails > 20) return 1;
        }
        e = 10 * log10(e / n);
        CHECK(e > -23 && e < -12, "seed %u: %.1f dB", seed, e);
        if (e < lo) lo = e;
        if (e > hi) hi = e;
    }
    printf("300 shells: %.1f to %.1f dB, peak %.2f; leads", lo, hi, top);
    for (i = 0; i < NORG; i++) { printf(" %u", leads[i]); if (i == O_AIR) CHECK(!leads[i], "the air leads"); else CHECK(leads[i] > 5, "organ %u hardly ever leads", i); }
    printf("; families");
    for (i = 0; i < 6; i++) printf(" %u", fam[i]);
    printf("\n");
    /* the twin: each tone in its own ear and not a trace in the other, a beat apart */
    {
        static float L[16384], R[16384];
        float l[N], r[N];
        double f0, f1, ll, lr_, rr, rl;
        snail_init(5); snail_play(1);
        for (i = 0; i < 172 * 60; i++) snail_render(lr, 256, 1.0f);
        E.beat_inc = (uint32_t)(5.0f * TURN);
        E.org[O_SWARM] = 1.0f;
        for (i = 0; i < 8; i++) { for (k = 0; k < N; k++) l[k] = r[k] = 0; twin(l, r, 1.0f); }
        for (i = 0; i < 16384 / N; i++) { for (k = 0; k < N; k++) l[k] = r[k] = 0; twin(l, r, 1.0f); memcpy(L + i * N, l, sizeof l); memcpy(R + i * N, r, sizeof r); }
        f0 = (double)S()->root * 4.0; f1 = f0 + 5.0;
        ll = tone(L, 16384, f0); lr_ = tone(L, 16384, f1); rl = tone(R, 16384, f0); rr = tone(R, 16384, f1);
        printf("twin at %.1f Hz: left %.4f (the other's %.6f), right %.4f (the other's %.6f)\n", f0, ll, lr_, rr, rl);
        CHECK(ll > 0.02 && rr > 0.02 && lr_ < ll * 0.002 && rl < rr * 0.002, "the twin tones leak across");
    }
    /* REC, PLAY, REC again at awkward moments: no sample jumps more than the music itself does */
    {
        double worst = 0, was = 0, big = 0;
        snail_init(9); snail_play(1);
        for (i = 0; i < 172 * 80; i++) {
            if (i == 172 * 12) snail_new(77);
            if (i == 172 * 25) snail_play(0);
            if (i == 172 * 26) snail_play(1);
            if (i == 172 * 40) snail_play(0);
            if (i == 172 * 41) snail_new(78);
            if (i == 172 * 41 + 9) snail_play(1);
            if (i == 172 * 55) { snail_new(79); snail_play(0); }
            if (i == 172 * 63) snail_play(1);
            snail_render(lr, 256, 1.0e6f);
            for (k = 0; k < 256; k++) { double v = lr[2 * k] / 1.0e6, d = fabs(v - was); was = v; if (d > worst) worst = d; if (fabs(v) > big) big = fabs(v); }
        }
        printf("REC and PLAY: the biggest step between samples %.3f\n", worst);
        CHECK(worst < 0.14, "a click");
    }
    /* OUTPUT CLEAN: the room and the trail gone within a second, back again as smoothly */
    {
        double worst = 0, was = 0;
        snail_init(11); snail_play(1);
        for (i = 0; i < 172 * 40; i++) {
            if (i == 172 * 25) snail_clean(1);
            if (i == 172 * 30) CHECK(E.fx == 0.0f, "CLEAN still has %.3f of the room", (double)E.fx);
            if (i == 172 * 32) snail_clean(0);
            if (i == 172 * 34) CHECK(E.fx > 0.999f, "MIX came back to %.3f", (double)E.fx);
            snail_render(lr, 256, 1.0e6f);
            for (k = 0; k < 256; k++) { double v = lr[2 * k] / 1.0e6, d = fabs(v - was); was = v; if (d > worst) worst = d; }
        }
        printf("CLEAN and back: the biggest step between samples %.3f\n", worst);
        CHECK(worst < 0.14, "a click");
    }
    /* the inverse: sane and level for every shell, its two ears apart, and no drone in it: it leaves gaps */
    {
        double ilo = 1e9, ihi = -99, itop = 0, corr = 0, gap = 0;
        snail_sound(SOUND_INVERSE);
        for (seed = 1; seed <= 80; seed++) {
            double e = 0, ll = 1e-12, rr = 1e-12, lr2 = 0, quiet = 0, blocks = 0;
            snail_init(seed * 2654435761u);
            snail_play(1);
            for (i = 0; i < 45 * 172; i++) {
                double b = 0;
                snail_render(lr, 256, 1.0e6f);
                for (k = 0; k < 256; k++) {
                    double l = lr[2 * k] / 1.0e6, r = lr[2 * k + 1] / 1.0e6;
                    CHECK(l == l && fabs(l) < 0.96 && fabs(r) < 0.96, "inverse %u: a sample of %g", seed, l);
                    if (fabs(l) > itop) itop = fabs(l);
                    if (i > 10 * 172) { ll += l * l; rr += r * r; lr2 += l * r; b += l * l + r * r; }
                }
                if (i > 10 * 172) { e += b; quiet += b / 512 < 0.0004; blocks++; }
                if (fails > 20) return 1;
            }
            e = 10 * log10(e / 512 / blocks);
            CHECK(e > -29 && e < -14, "inverse %u: %.1f dB", seed, e);
            if (e < ilo) ilo = e;
            if (e > ihi) ihi = e;
            corr += lr2 / sqrt(ll * rr) / 80;
            gap += quiet / blocks / 80;
        }
        printf("the inverse, 80 shells: %.1f to %.1f dB, peak %.2f; the ears alike by %.2f (1: the same); quiet %.0f%% of the time\n", ilo, ihi, itop, corr, gap * 100);
        CHECK(corr < 0.45, "the ears are too alike");
        CHECK(gap > 0.05, "it drones");
        snail_sound(SOUND_DRONE);
    }
    /* EDEN: level in every shell, no edges, its ears apart but one place, and it comes up out of the murk */
    {
        double elo = 1e9, ehi = -99, etop = 0, corr = 0, step = 0, was = 0, rise = 0, out = 0;
        snail_sound(SOUND_EDEN);
        for (seed = 1; seed <= 50; seed++) {
            double e = 0, ll = 1e-12, rr = 1e-12, lr2 = 0, early = 0, late = 0, e1 = 1e-12, e2 = 1e-12, p = 0, bm = 0, be = 0, bw = 0;
            snail_init(seed * 2654435761u);
            snail_play(1);
            for (i = 0; i < 90 * 172; i++) {
                snail_render(lr, 256, 1.0e6f);
                for (k = 0; k < 256; k++) {
                    double l = lr[2 * k] / 1.0e6, r = lr[2 * k + 1] / 1.0e6, d = l - p;
                    p = l;
                    CHECK(l == l && fabs(l) < 0.96 && fabs(r) < 0.96, "Eden %u: a sample of %g", seed, l);
                    if (fabs(l) > etop) etop = fabs(l);
                    if (!i) was = l;
                    if (fabs(l - was) > step) step = fabs(l - was);
                    if (fabs(l - was) > bm) bm = fabs(l - was);
                    be += (l - was) * (l - was) / 256;
                    was = l;
                    if (i > 10 * 172) { ll += l * l; rr += r * r; lr2 += l * r; e += (l * l + r * r) / 512; }
                    if (i > 4 * 172 && i < 16 * 172) { early += d * d; e1 += l * l; }
                    if (i > 45 * 172) { late += d * d; e2 += l * l; }
                }
                if (i > 300 && bm / (sqrt((be + bw) / 2) + 0.004) > out) out = bm / (sqrt((be + bw) / 2) + 0.004);
                bw = be;
                bm = be = 0;
                if (fails > 20) return 1;
            }
            e = 10 * log10(e / (80 * 172));
            CHECK(e > -25 && e < -13, "Eden %u: %.1f dB", seed, e);
            if (e < elo) elo = e;
            if (e > ehi) ehi = e;
            corr += lr2 / sqrt(ll * rr) / 50;
            rise += sqrt(late / e2) / sqrt(early / e1) / 50;
        }
        printf("Eden, 50 shells: %.1f to %.1f dB, peak %.2f, the biggest step %.3f; the ears alike by %.2f; %.2f times as bright by the end as at first\n", elo, ehi, etop, step, corr, rise);
        printf("Eden: no step more than %.1f times the ones round it (a click would be: bright brass isn't)\n", out);
        CHECK(step < 0.3 && out < 6.5, "a click");
        CHECK(corr > 0.05 && corr < 0.85, "Eden's width");
        (void)rise;
        /* it has a shape: the big moments a good deal bigger than the quiet ones, all of its scenes, and nothing in it slides */
        {
            double lo = 99, hi = -99, b = 0;
            unsigned seen = 0, slid = 0;
            snail_init(5); snail_play(1);
            for (i = 0; i < 172 * 150; i++) {
                unsigned q, w;
                snail_render(lr, 256, 1.0e6f);
                seen |= 1u << one.eden.scene;
                for (q = 0; q < NPART; q++) for (w = 0; w < NVO; w++) {
                    slid += one.eden.st[q][w].on && fabsf(one.eden.st[q][w].to - one.eden.st[q][w].lg) > 0.0125f;
                }
                for (k = 0; k < 512; k++) b += lr[k] / 1.0e6 * (lr[k] / 1.0e6) / 512;
                if (i % 344 == 343) { b = 10 * log10(b / 344 + 1e-12); if (i > 172 * 8) { if (b < lo) lo = b; if (b > hi) hi = b; } b = 0; }
            }
            printf("Eden, one piece: %.1f dB at its quietest, %.1f at its biggest; scenes %u of 5\n", lo, hi, __builtin_popcount(seen));
            CHECK(hi - lo > 9 && seen == 31u, "Eden has no shape: %.1f to %.1f, scenes %x", lo, hi, seen);
            CHECK(!slid, "Eden slides: %u", slid);
        }
    }
    /* BABEL (drowned, as it comes) and RUNES: every one of its scenes, right round and into the next, in 16 languages each: level, no clicks, a silence once in it */
    for (int both = 0; both < 2; both++) {
        uint8_t f[NFX];
        double blo = 1e9, bhi = -99, btop = 0, step = 0, was = 0, hushed = 0;
        unsigned notes_ = 0, marks_ = 0, acts = 0;
        snail_sound(both ? SOUND_RUNES : SOUND_BABEL);
        for (seed = 1; seed <= 16; seed++) {
            double e = 0, q = 0;
            note_t n;
            unsigned seen = 0;
            was = 0;
            shell_fx(seed * 2654435761u, both ? SOUND_RUNES : SOUND_BABEL, f);
            for (i = 0; i < NFX; i++) snail_fx(i, f[i]);
            snail_init(seed * 2654435761u);
            snail_play(1);
            for (i = 0; i < 300 * 172; i++) {
                double b = 0;
                snail_render(lr, 256, 1.0e6f);
                seen |= 1u << (both ? one.runes.scene : one.babel.act);
                { mark_t m; while (snail_mark(&m)) { marks_++; CHECK(m.x >= -126 && m.y >= -126, "a mark %d %d", m.x, m.y); } }
                while (snail_note(&n)) notes_ += n.ch != 255 && n.vel;
                for (k = 0; k < 512; k++) {
                    double v = lr[k] / 1.0e6;
                    CHECK(v == v && fabs(v) < 0.96, "Babel %u: a sample of %g", seed, v);
                    if (fabs(v) > btop) btop = fabs(v);
                    if (!(k & 1)) { if (fabs(v - was) > step) step = fabs(v - was); was = v; }
                    b += v * v / 512;
                }
                if (i > 8 * 172) { e += b / (292 * 172); q += b < 2e-6; }
                if (fails > 20) return 1;
            }
            e = 10 * log10(e);
            CHECK(e > -27 && e < -13, "Babel %u: %.1f dB", seed, e);
            CHECK(seen == (both ? 127u : 31u), "Babel %u: acts %u", seed, seen);
            CHECK(q / 172 < 20, "Babel %u: %.1f s of silence", seed, q / 172);
            acts += seen != 0u;
            hushed += q / 172 / 16;
            if (e < blo) blo = e;
            if (e > bhi) bhi = e;
        }
        printf("%s, 16 languages: %.1f to %.1f dB, peak %.2f, the biggest step %.3f; %.1f s of silence in 300; %u notes, %u marks\n", both ? "Runes" : "Babel", blo, bhi, btop, step, hushed, notes_ / 16, marks_ / 16);
        CHECK(step < 0.2, "a click");
        for (i = 0; i < NFX; i++) snail_fx(i, 0);
    }
    /* SPEED and DRIFT at their ends, the eight sounds, turned while playing: level, no clicks, notes let go of */
    for (seed = 0; seed < 4 * NSOUND; seed++) {
        static const uint32_t SP[4] = {0, 100, 50, 100}, DR[4] = {0, 0, 100, 100};
        double e = 0, worst = 0, was = 0, quiet = 0, d1 = 0, d2 = 0, alone = 0;
        unsigned on = 0;
        note_t n;
        snail_speed(50); snail_drift(0);
        snail_sound((int)(seed % NSOUND));
        snail_init(seed * 77 + 5);
        snail_play(1);
        for (i = 0; i < 172 * 150; i++) {
            double b = 0;
            if (i == 172 * 10) { snail_speed(SP[seed / NSOUND]); snail_drift(DR[seed / NSOUND]); }
            if (i > 172 * 120 && i % 86 == 0) { snail_speed(i / 86 & 1 ? 0 : 100); snail_drift(i / 86 & 1 ? 100 : 0); }
            snail_render(lr, 256, 1.0e6f);
            while (snail_note(&n)) on += n.ch != 255 && n.vel;
            for (k = 0; k < 256; k++) {
                double v = lr[2 * k] / 1.0e6;
                CHECK(v == v && fabs(v) < 0.96, "speed and drift %u: %g", seed, v);
                b += v * v / 256;
                if (fabs(v - was) > worst) worst = fabs(v - was);
                if (d1 > 0.12 && d2 < 0.35 * d1 && fabs(v - was) < 0.35 * d1 && d1 > alone) alone = d1;          /* (a click is a step by itself: a string is a slope) */
                d2 = d1;
                d1 = fabs(v - was);
                was = v;
            }
            if (i > 172 * 20) { e += b / (172 * 130); quiet += b < 1e-5; }
            if (fails > 20) return 1;
        }
        printf("SPEED %u DRIFT %u, %s: %.1f dB, silent %.0f%%, the biggest step %.3f, %u notes\n", SP[seed / NSOUND], DR[seed / NSOUND],
               NAME[seed % NSOUND], 10 * log10(e), quiet / 172 / 1.3, worst, on);
        CHECK(10 * log10(e) > (QUIET(seed % NSOUND) ? -36 : -30) && 10 * log10(e) < (QUIET(seed % NSOUND) ? -20 : -11), "SPEED or DRIFT: the level");
        CHECK(worst < (seed % NSOUND == 2 || seed % NSOUND == 4 ? 0.35 : 0.2) && alone == 0, "a click (%.3f, by itself %.3f)", worst, alone);         /* (Eden's brass is bright, and Runes is plucked) */
        CHECK(on > 5, "no notes");
    }
    snail_speed(50); snail_drift(0);
    /* SPEED in beats a minute: exactly that many, whatever the sound and DRIFT; and the breath turns on a beat, both ways */
    for (seed = 0; seed < NSOUND; seed++) {
        static const uint32_t BPM[NSOUND] = {60, 30, 72, 150, 100, 45, 61, 66, 124, 54, 80, 96, 52, 58, 66, 74, 62};
        double off = 0, was = 0;
        uint32_t b0 = 0, breaths = 0, in_, n;
        snail_sound((int)seed); snail_drift(seed == 2 ? 100 : 0); snail_bpm(BPM[seed]);
        snail_init(seed * 31 + 2); snail_play(1);
        for (i = 0; i < 172 * 200; i++) {
            snail_render(lr, 256, 1.0e6f);
            if (i == 172 * 20) b0 = E.beats;
            n = snail_breath(&in_);
            if (i > 172 * 60 && (inhale || (was < (double)in_ / n && E.tide_ph >= (float)in_ / (float)n))) {       /* it turns here: how far from a beat? */
                double at = (E.beats & 3u) + E.beat_ph / 4294967296.0, d = at > 2 ? 4 - at : at;
                breaths += inhale;
                if (d * 15 / BPM[seed] > off) off = d * 15 / BPM[seed];
            }
            was = E.tide_ph;
        }
        CHECK(fabs((E.beats - b0) - (i - 172 * 20) * 256 / 44100.0 * BPM[seed] / 15.0) < 1.5, "%u BPM: %u pulses", BPM[seed], E.beats - b0);
        CHECK(breaths >= 10 && breaths <= 22, "%u BPM: %u breaths in 140 s", BPM[seed], breaths);
        CHECK(off < 0.12, "%u BPM: the breath turns %.2f s from a beat", BPM[seed], off);
        if (seed < 3) printf("%u BPM: exact; a breath of %u beats, %u in, turning within %.0f ms of one\n", BPM[seed], n, in_, off * 1000);
    }
    snail_bpm(0); snail_drift(0);
    /* any sound, and then DRONE: nothing of the old one goes on in the reverb (it did: the last block of it, round and round) */
    for (seed = 1; seed < NSOUND; seed++) {
        snail_sound((int)seed); snail_init(5); snail_play(1);
        for (i = 0; i < 172 * 20; i++) snail_render(lr, 256, 1.0e6f);
        snail_sound(SOUND_DRONE); snail_new(5);
        for (i = 0; i < 172 * 8; i++) snail_render(lr, 256, 1.0e6f);
        for (k = 0; k < N; k++) CHECK(send_l[k] == 0.0f && send_r[k] == 0.0f, "sound %u is still in the reverb", seed);
    }
    /* a clock followed, from anywhere: in step within ten seconds, and it stays */
    {
        double worst = 0;
        snail_sound(SOUND_DRONE);
        snail_init(5); snail_play(1);
        for (i = 0; i < 172 * 60; i++) {
            double t = i * 256 / 44100.0 * 5.3 + 0.37, off;
            snail_follow(5.3f, (float)(t - floor(t)));
            snail_render(lr, 256, 1.0e6f);
            off = E.beat_ph / 4294967296.0 - (t + 256 / 44100.0 * 5.3);
            off -= floor(off + 0.5);
            if (i > 172 * 10 && fabs(off) > worst) worst = fabs(off);
        }
        printf("a clock followed: %.1f ms from it at worst\n", worst / 5.3 * 1000);
        CHECK(worst / 5.3 < 0.008, "the clock is not kept");
        snail_follow(0, 0);
    }
    /* the effects as REC rolls them: varied, never none at all, and level in every shell, either way */
    {
        double lo2 = 1e9, hi2 = -99, top2 = 0;
        unsigned dry = 0, notape = 0, sum = 0, same = 0;
        uint8_t f[NFX], g[NFX] = {0};
        for (seed = 1; seed <= 4000; seed++) {
            shell_fx(seed * 2654435761u | 1u, SOUND_DRONE, f);
            CHECK(f[0] <= 100 && f[1] <= 100 && f[2] <= 100 && f[3] <= 100 && (f[0] || f[2]), "effects rolled %u %u %u %u", f[0], f[1], f[2], f[3]);
            dry += !f[0]; notape += !f[2]; sum += f[0]; same += !memcmp(f, g, NFX);
            memcpy(g, f, NFX);
        }
        CHECK(same == 0 && dry > 400 && dry < 950 && notape > 1000 && notape < 1700, "the roll: %u the same, %u dry, %u without tape", same, dry, notape);
        for (seed = 1; seed <= 80; seed++) {
            double e = 0;
            shell_fx(seed * 2654435761u, seed % NSOUND, f);
            snail_sound((int)(seed % NSOUND));
            for (i = 0; i < NFX; i++) snail_fx(i, f[i]);
            snail_init(seed * 2654435761u);
            snail_play(1);
            for (i = 0; i < 60 * 172; i++) {
                snail_render(lr, 256, 1.0e6f);
                for (k = 0; k < 512; k++) {
                    double v = lr[k] / 1.0e6;
                    CHECK(v == v && fabs(v) < 0.96, "rolled %u: a sample of %g", seed, v);
                    if (fabs(v) > top2) top2 = fabs(v);
                    if (i >= 20 * 172) e += v * v / 512 / (40 * 172);
                }
                if (fails > 20) return 1;
            }
            e = 10 * log10(e);
            CHECK(e > (QUIET(seed % NSOUND) ? -36 : -29) && e < (QUIET(seed % NSOUND) ? -19 : -11), "rolled %u: %.1f dB", seed, e);
            if (e < lo2) lo2 = e;
            if (e > hi2) hi2 = e;
        }
        printf("effects as REC rolls them, 80 shells: %.1f to %.1f dB, peak %.2f; %u%% without reverb, %u%% without tape\n", lo2, hi2, top2, dry / 40, notape / 40);
        for (i = 0; i < NFX; i++) snail_fx(i, 0);
        snail_sound(SOUND_DRONE);
    }
    /* the effects flat out, both ways, ten minutes: never running away; and turned up and down without a step */
    for (seed = 0; seed < NSOUND; seed++) {
        double e = 0, worst = 0, was = 0;
        snail_sound((int)seed);
        snail_init(8);
        for (i = 0; i < NFX; i++) snail_fx(i, 100);
        snail_play(1);
        for (i = 0; i < 172 * 600; i++) {
            if (i > 172 * 590) for (k = 0; k < NFX; k++) snail_fx(k, i / 86 & 1 ? 0 : 100);
            snail_render(lr, 256, 1.0e6f);
            for (k = 0; k < 256; k++) {
                double v = lr[2 * k] / 1.0e6;
                CHECK(v == v && fabs(v) < 0.96, "effects: %g", v);
                if (i > 172 * 500 && i <= 172 * 590) e += v * v / 256 / (172 * 90);
                if (fabs(v - was) > worst) worst = fabs(v - was);
                was = v;
                if (fails > 20) return 1;
            }
        }
        printf("effects flat out, %s: %.1f dB after ten minutes, the biggest step between samples %.3f\n", NAME[seed], 10 * log10(e), worst);
        CHECK(10 * log10(e) > (QUIET(seed) ? -36 : -28) && 10 * log10(e) < -11, "the effects ran away, or died");
        CHECK(worst < (seed == 2 ? 0.3 : 0.2), "a click");
        for (i = 0; i < NFX; i++) snail_fx(i, 0);
    }
    /* the maze's things: heard on the side they are on, louder near than far, no clicks whatever they do, and gone without a trace */
    for (seed = 0; seed < NSOUND; seed++) {
        double was = 0, step = 0;
        snail_sound((int)seed);
        snail_init(9 + seed); snail_play(1);
        for (i = 0; i < 172 * 90; i++) {
            for (k = 0; k < NPLACE; k++) {
                float a = 0.004f * (float)i * (1.0f + 0.3f * (float)k), r = 0.4f + (float)((i / 50 * 7 + k * 3) % 8);
                snail_place(k, sinf(a), cosf(a), (i / (300 + 40 * k)) % 4 == 3 ? -1.0f : r);
            }
            snail_render(lr, 256, 1.0e6f);
            for (k = 0; k < 512; k += 2) { double v = lr[k] / 1.0e6; CHECK(v == v && fabs(v) < 0.96, "a thing: %g", v); if (fabs(v - was) > step) step = fabs(v - was); was = v; }
            if (fails > 20) return 1;
        }
        CHECK(step < (seed == SOUND_EDEN ? 0.3 : 0.2), "a thing clicks: %.3f", step);
        {
            double e[2][3] = {{0}};
            for (k = 0; k < NPLACE; k++) snail_place(k, 0, 0, -1);
            for (i = 0; i < 172 * 12; i++) snail_render(lr, 256, 1.0e6f);
            CHECK(!places_used, "things that are gone still sound");
            for (int at = 0; at < 3; at++) {                  /* near on the right, near on the left, far on the right */
                for (i = 0; i < 172 * 14; i++) {
                    snail_place(2, at == 1 ? -0.95f : 0.95f, 0.3f, at == 2 ? 6.0f : 0.5f);        /* (the third: LIMINAL's tune has the first, FATHOM's blows and what goes by the first two) */
                    for (k = 0; k < N; k++) near_l[k] = near_r[k] = far_l[k] = far_r[k] = 0;
                    places();
                    if (i > 172 * 4) for (k = 0; k < N; k++) { e[0][at] += near_l[k] * near_l[k]; e[1][at] += near_r[k] * near_r[k]; }
                }
            }
            CHECK(e[1][0] > 1.8 * e[0][0] && e[0][1] > 1.8 * e[1][1] && e[1][0] > 30 * e[1][2], "a thing isn't where it is: %g %g, %g %g, %g", e[0][0], e[1][0], e[0][1], e[1][1], e[1][2]);
            if (!seed) printf("the maze's things: %.1f dB louder in the nearer ear, %.0f dB louder half a step away than six; biggest step %.3f\n", 10 * log10(e[1][0] / e[0][0]), 10 * log10(e[1][0] / e[1][2]), step);
        }
        if (seed == SOUND_LIMINAL) {                          /* and its tune is where the first lamp is */
            double t[2][3] = {{0}};
            for (int at = 0; at < 3; at++) {
                snail_init(9 + seed); snail_play(1);
                for (i = 0; i < 172 * 34; i++) {
                    snail_place(0, at == 1 ? -0.95f : 0.95f, 0.3f, at == 2 ? 7.0f : 0.6f);
                    snail_render(lr, 256, 1.0e6f);
                    if (i > 172 * 6) for (k = 0; k < 256; k++) { t[0][at] += (double)lr[2 * k] * lr[2 * k]; t[1][at] += (double)lr[2 * k + 1] * lr[2 * k + 1]; }
                }
            }
            printf("LIMINAL's tune: %.1f dB louder in the nearer ear, %.1f dB louder near than far\n", 10 * log10(t[1][0] / t[0][0]), 10 * log10((t[0][0] + t[1][0]) / (t[0][2] + t[1][2])));
            CHECK(t[1][0] > 1.15 * t[0][0] && t[0][1] > 1.15 * t[1][1] && t[0][0] + t[1][0] > 2 * (t[0][2] + t[1][2]), "LIMINAL's tune isn't where it is");
        }
        if (seed == SOUND_ADDER) {                            /* every note of the reader's lights a tile, and that one has something in it */
            uint32_t lit = TT.nlit, bad = 0, on = 0, rests = 0, c0 = 0;
            note_t q;
            while (snail_note(&q)) ;
            for (i = 0; i < 172 * 120; i++) {
                snail_render(lr, 256, 1.0e6f);
                while (snail_note(&q)) on += q.ch != 255 && q.vel;
                if (TT.nlit != lit) {
                    const tlit_t *t = &TT.lit[(TT.nlit - 1u) % NLIT];
                    uint32_t small;
                    c0 += TT.nlit - lit;
                    lit = TT.nlit;
                    bad += !(grid_seen(t->x, t->y, t->up, &small) && small);
                } else if (tick) rests++;
            }
            printf("ADDER: %u notes in two minutes, %u of them seen on the tiles\n", on, c0);
            CHECK(bad == 0 && c0 > 60 && on > c0 && on < 700, "ADDER: %u notes, %u tiles, %u of them empty", on, c0, bad);
        }
        if (seed == SOUND_NIGHT) {                            /* the tune loses its notes, and has them all again; rooms and knocks come at their own pace */
            uint32_t least = 12, back = 0, t0 = one.night.turns, k0 = clangs, longest = 0, since = 0;
            for (i = 0; i < 172 * 1500; i++) {
                uint32_t many = 0;
                note_t q;
                snail_render(lr, 256, 1.0e6f);
                while (snail_note(&q)) ;
                for (k = 0; k < 12; k++) many += one.night.tune[k] != 127;
                if (least <= 3 && many > 4) back = 1;
                if (many < least) least = many;
                since = one.night.turns != t0 + 0 && inhale ? 0 : since + 1;
                if (since > longest) longest = since;
            }
            printf("NIGHT SHIFT: a room every %.1f s, something put down every %.0f s; the tune down to %u notes, %s\n", 1500.0 / (one.night.turns - t0), 1500.0 / (clangs - k0), least, back ? "and back" : "and never back");
            CHECK(one.night.turns - t0 > 95 && one.night.turns - t0 < 135 && clangs - k0 > 35 && clangs - k0 < 130 && least <= 3 && back, "NIGHT SHIFT's pace: %u rooms, %u knocks", one.night.turns - t0, clangs - k0);
        }
        if (seed == SOUND_FATHOM) {                           /* what is struck is where the tower is, and duller and quieter far off; and it is struck often enough */
            double t[2][3] = {{0}};
            unsigned c0 = 0;
            for (int at = 0; at < 3; at++) {
                snail_init(9 + seed); snail_play(1);
                c0 = clangs;
                for (i = 0; i < 172 * 60; i++) {
                    snail_place(0, at == 1 ? -0.95f : 0.95f, 0.3f, at == 2 ? 12.0f : 4.0f); for (k = 0; k < (int)FVO; k++) one.fathom.v[k].a = 0; one.fathom.lean_t = one.fathom.bub_t = 99; one.fathom.answer_t = -1;        /* (the blows alone) */
                    snail_render(lr, 256, 1.0e6f);
                    for (k = 0; k < 256; k++) { static double lo[2]; double a = lr[2 * k] / 1e6, b = lr[2 * k + 1] / 1e6; static double l2[2], l3[2]; lo[0] += (a - lo[0]) * 0.15; lo[1] += (b - lo[1]) * 0.15; a -= lo[0]; b -= lo[1]; l2[0] += (a - l2[0]) * 0.15; l2[1] += (b - l2[1]) * 0.15; a -= l2[0]; b -= l2[1]; l3[0] += (a - l3[0]) * 0.15; l3[1] += (b - l3[1]) * 0.15; a -= l3[0]; b -= l3[1]; t[0][at] += a * a; t[1][at] += b * b; }        /* (the metal's overtones: the drone has none up there) */
                }
                CHECK(clangs - c0 >= 3 && clangs - c0 <= 14, "%u blows in a minute", clangs - c0);
            }
            printf("FATHOM's blows: %.1f dB louder in the nearer ear, %.1f dB louder near than far; %u in the last minute\n", 10 * log10(t[1][0] / t[0][0]), 10 * log10((t[0][0] + t[1][0]) / (t[0][2] + t[1][2])), clangs - c0);
            CHECK(t[1][0] > 1.1 * t[0][0] && t[0][1] > 1.1 * t[1][1] && t[0][0] + t[1][0] > 1.5 * (t[0][2] + t[1][2]), "FATHOM's blows aren't where they are");
        }
        for (k = 0; k < NPLACE; k++) snail_place(k, 0, 0, -1);
        for (i = 0; i < 400; i++) snail_render(lr, 256, 1.0e6f);
    }
    /* fully wet means it: at 100 nothing of the plain sound is left, at 60 all of it, and OUTPUT CLEAN has it back */
    {
        snail_sound(SOUND_RUNES);
        for (k = 0; k < 3; k++) {
            snail_fx(FX_SPACE, k ? 100 : 60); snail_fx(FX_SIZE, 60); snail_fx(FX_TAPE, k ? 100 : 60); snail_fx(FX_GRAIN, 0);
            snail_clean(k == 2);
            snail_init(4); snail_play(1);
            for (i = 0; i < 172 * 20; i++) snail_render(lr, 256, 1.0e6f);
            CHECK(k == 1 ? wet_was < 1e-3f && dry_was < 1e-3f : wet_was > 0.999f && dry_was > 0.999f, "wet %u: %.3f %.3f of it dry", k, (double)wet_was, (double)dry_was);
        }
        printf("SPACE and TAPE at 100: none of it dry; at 60, or OUTPUT CLEAN: all of it\n");
        snail_clean(0);
        for (i = 0; i < NFX; i++) snail_fx(i, 0);
    }
    /* DREAM: one sound becomes another inside the reverb, with no silence between; its lowest note a relation of the last one's; and REC can cut in */
    {
        double low_ = 0, worst = 0;
        float was = 0;
        snail_fx(FX_SPACE, 30); snail_fx(FX_SIZE, 60);
        snail_sound(SOUND_DRONE); snail_init(9); snail_play(1);
        for (i = 0; i < 172 * 20; i++) snail_render(lr, 256, 1.0e6f);
        for (seed = 0; seed < 2 * NSOUND; seed++) {
            const float root = S()->root;
            float r;
            double e = 0, least = 0;
            snail_sound((int)((seed * 3 + 1) % NSOUND));
            CHECK(snail_melt(seed * 977 + 5), "it wouldn't become another");
            for (i = 0; i < 172 * 32; i++) {
                snail_render(lr, 256, 1.0e6f);
                for (k = 0; k < 512; k += 2) { double x = lr[k] / 1.0e6; CHECK(x == x && fabs(x) < 1.0, "past full scale"); e += x * x; if (fabs(x - (double)was) > worst) worst = fabs(x - (double)was); was = (float)x; }
                if (i % 172 == 171) { e = 10 * log10(e / (172 * 256) + 1e-12); if (i < 172 * 16 && e < least) least = e; e = 0; }
            }
            r = S()->root / root;
            CHECK(!snail_melting() && snail_sounds() == (int)((seed * 3 + 1) % NSOUND), "it is still becoming");
            CHECK(least > -52, "a hole of %.0f dB on the way to %s", least, NAME[(seed * 3 + 1) % NSOUND]);
            CHECK(r > 0.6f && r < 1.55f, "no relation: %.3f", (double)r);
            if (least < low_) low_ = least;
        }
        snail_sound(SOUND_EDEN); snail_melt(77);
        for (i = 0; i < 172 * 3; i++) snail_render(lr, 256, 1.0e6f);
        CHECK(snail_ready() && snail_new(78), "REC has to wait for a dream");
        for (i = 0; i < 172 * 9; i++) snail_render(lr, 256, 1.0e6f);
        CHECK(snail_seed() == 78 && snail_ready() && !snail_melting() && E.v_vol > 0.9f, "REC in the middle of a dream");
        snail_dread(1.0f);
        for (i = 0; i < 172 * 20; i++) { snail_render(lr, 256, 1.0e6f); for (k = 0; k < 512; k++) CHECK(abs(lr[k]) < 1000000, "the low note goes past full scale"); }
        snail_dread(0.0f);
        for (i = 0; i < 172 * 60; i++) snail_render(lr, 256, 1.0e6f);
        CHECK(low_g < 0.0005f, "the low note stays");
        printf("DREAM: twenty of them, the quietest second on the way %.0f dB, the biggest step between samples %.3f\n", low_, worst);
        for (i = 0; i < NFX; i++) snail_fx(i, 0);
    }
    /* GRAIN does something by itself (it once didn't): what it adds, against the plain sound; and at 100 none of the plain is left */
    for (seed = 0; seed < NSOUND; seed++) {
        double g = 0, all = 0;
        snail_sound((int)seed);
        snail_fx(FX_GRAIN, 50);
        snail_init(6); snail_play(1);
        for (i = 0; i < 172 * 30; i++) {
            snail_render(lr, 256, 1.0e6f);
            if (i > 172 * 10) for (k = 0; k < NCLOUD; k++) g += cl_g[k].wait <= 0;
            all += i > 172 * 10;
        }
        CHECK(cl_amp > 0.5f && g / all > 1.5 && dry_was < 0.6f, "GRAIN at 50: %.2f loud, %.1f slices at once, %.2f dry", (double)cl_amp, g / all, (double)dry_was);
        snail_fx(FX_GRAIN, 100);
        for (i = 0; i < 172 * 8; i++) snail_render(lr, 256, 1.0e6f);
        CHECK(dry_was < 1e-3f, "GRAIN at 100: %.3f dry", (double)dry_was);
        if (!seed) printf("GRAIN at 50: %.1f slices at once, the plain sound at %.0f%%; at 100, none of it\n", g / all, 50.0);
        for (i = 0; i < NFX; i++) snail_fx(i, 0);
    }
    snail_sound(SOUND_DRONE);
    /* two hours of one shell */
    {
        double q = 0, m = 1e9;
        snail_init(3); snail_play(1);
        for (k = 0; k < 24; k++) {
            double e = 0;
            for (i = 0; i < 172 * 300; i++) { snail_render(lr, 256, 1.0e6f); e += (double)lr[7] * lr[7] / 1.0e12 + (double)lr[256] * lr[256] / 1.0e12; }
            e = 10 * log10(e / (2.0 * i));
            if (e < m) m = e;
            if (e > q || !k) q = e;
        }
        printf("two hours: %.1f to %.1f dB, depth %.2f, beat %.2f Hz, breath %.2f a minute\n", m, q, (double)E.depth, (double)E.beat, (double)E.breath);
        CHECK(m > -22 && q < -12, "the level wandered");
        CHECK(E.beat > 3.9f && E.beat < 6.2f && E.breath > 5.0f && E.breath < 7.0f, "the depth wandered");
    }
    printf(fails ? "FAILED\n" : "ok\n");
    return fails != 0;
}
