/* SPDX-License-Identifier: MPL-2.0 */
/* A shell to a WAV on the computer: render SEED SECONDS OUT.wav [organ 0-7 | -1 all] [skip SECONDS first] [0 drone, 1 inverse, 2 Eden, 3 Babel, 4 Runes, 5 Liminal, 6 Fathom]
 * [SPACE SIZE TAPE GRAIN, 0..100 each] [SPEED, 50 as grown] [DRIFT] */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../dsp/snail.h"
#include <math.h>
static void le(FILE *f, unsigned v, int n) { while (n--) { fputc((int)(v & 255u), f); v >>= 8; } }
int main(int c, char **v)
{
    static const char *ON[NORG] = {"swarm", "thread", "well", "air", "step", "drops", "bloom", "trail"};
    unsigned seed = c > 1 ? (unsigned)strtoul(v[1], 0, 0) : 1u, i, k;
    float secs = c > 2 ? (float)atof(v[2]) : 30.0f, skip = c > 5 ? (float)atof(v[5]) : 0.0f;
    int solo = c > 4 ? atoi(v[4]) : -1;
    unsigned blocks = (unsigned)(secs * 44100.0f / 256.0f), sk = (unsigned)(skip * 44100.0f / 256.0f), n = blocks * 256u;
    int32_t lr[512];
    view_t w;
    FILE *f = c > 3 ? fopen(v[3], "wb") : 0;
    clock_t t0;
    double raw = 0.0;
    if (c > 6) snail_sound(atoi(v[6]));
    for (i = 0; i < NFX && (int)i + 7 < c; i++) snail_fx(i, (unsigned)atoi(v[7 + i]));
    if (c > 11) snail_speed((unsigned)atoi(v[11]));
    if (c > 12) snail_drift((unsigned)atoi(v[12]));
    snail_init(seed);
    snail_play(1);
    if (solo >= 0) for (i = 0; i < NORG; i++) sn_solo[i] = (int)i == solo;
    for (i = 0; i < sk; i++) snail_render(lr, 256, 8300000.0f);
    if (f) { fputs("RIFF", f); le(f, 36 + n * 4, 4); fputs("WAVEfmt ", f); le(f, 16, 4); le(f, 1, 2); le(f, 2, 2); le(f, 44100, 4);
             le(f, 44100 * 4, 4); le(f, 4, 2); le(f, 16, 2); fputs("data", f); le(f, n * 4, 4); }
    t0 = clock();
    for (i = 0; i < blocks; i++) {
        snail_render(lr, 256, 8300000.0f);
        for (k = 0; k < 512; k++) raw += pow((double)lr[k] / 8300000.0 / (double)(sn_lev > 0.01f ? sn_lev : 1.0f), 2.0) / 512.0 / blocks;
        if (f) for (k = 0; k < 512; k++) le(f, (unsigned)(lr[k] >> 8), 2);
    }
    snail_view(&w);
    fprintf(stderr, "%-12s fam %u root %.1f beat>%.2f breath>%.2f gold %u |", w.shell->name, w.shell->family, (double)w.shell->root,
            (double)w.shell->beat_to, (double)w.shell->breath_to, w.shell->gold);
    for (i = 0; i < NORG; i++) fprintf(stderr, " %s %.2f", ON[i], (double)w.shell->w[i]);
    fprintf(stderr, " | depth %.2f sync %.2f raw %.1f dB cpu %.2f%%\n", (double)w.depth, (double)w.sync, 10.0 * log10(raw + 1e-12),
            100.0 * (double)(clock() - t0) / CLOCKS_PER_SEC / (double)secs);
    if (f) fclose(f);
    return 0;
}
