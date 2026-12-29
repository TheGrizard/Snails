/* SPDX-License-Identifier: MPL-2.0 */
/* RUSH: the way from one place to another, very fast (part of look.c). (The owner's: "there's a scene in 2001 ... like a bright kaleidoscopic rush". Theirs was done with a camera and a slit in a
 * sheet of metal; none of it is here. What this has of it is only the shape: two planes that meet in a line a long way ahead.) The planes are written on, at the far end, by what is sounding: a note is a
 * streak, where its pitch is, as bright as it is loud. So one is flying down what has been heard. It is never quite straight: the streaks wind, and the line rolls over.
 * Fast, and still nothing in it blinks: what goes by any one place on the screen takes a second or more to come and go */
#define R_ M.rush
#define RD 64                                        /* so many rows of it, the newest farthest */
#define RL 128                                       /* and so many places across */
static void rush_row(void)
{
    float *amp = part_amp, *hz = part_hz, put[RL];
    uint8_t *o;
    uint32_t n = snail_partials(hz, amp, 96), i;
    int32_t k, j;
    for (i = 0; i < RL; i++) {                       /* there is always something: faint, wide, slowly otherwise */
        const float a = (float)i * (1.0f / (float)RL), z = R_.gone * 0.021f;
        const float s = sine(a * 3.0f + z) * sine(a * 5.0f - z * 1.3f + 0.2f) + 0.6f * sine(a * 11.0f + z * 0.7f) * sine(a * 2.0f - z * 0.6f);
        if (!(i & 1u) && (rnd() >> 9) % 17u == 0u) {         /* and lengths of light, that begin and end */
            R_.own[i] = unit();
            R_.own[i] *= R_.own[i] * R_.own[i] * 1.05f;
            R_.own[i + 1u] = unit() < 0.5f ? R_.own[i] : 0.0f;
        }
        put[i] = 0.05f + 0.20f * fm_maxf(0.0f, s) + R_.own[i];
    }
    for (i = 0; i < n; i++) {
        const float at = (fm_log2f(fm_maxf(hz[i], 20.0f)) - 4.0f) * 36.0f, w = 1.2f + 1.6f * fm_minf(1.0f, amp[i] * 3.0f), l = fm_minf(0.95f, 1.7f * fm_sqrtf(fm_maxf(amp[i], 0.0f)));
        k = (int32_t)at;
        for (j = -4; j <= 5; j++) {
            const float d = ((float)(k + j) - at) / w, q = l * fm_maxf(0.0f, 1.0f - d * d * 0.20f) * (d * d < 1.0f ? 1.0f : 0.45f);
            float *p = &put[(k + j) & (RL - 1)];
            *p = fm_maxf(*p, q);
        }
    }
    o = R_.tex[++R_.head & (RD - 1u)];
    for (i = 0; i < RL; i++) {
        R_.soft[i] += (put[i] - R_.soft[i]) * 0.40f;
        R_.soft2[i] += (R_.soft[i] - R_.soft2[i]) * 0.40f;
        o[i] = (uint8_t)(int32_t)(127.0f * fm_minf(1.0f, R_.soft2[i]));
    }
}
static void rush_born(void)
{
    uint32_t i;
    for (i = 0; i < RL; i++) {
        R_.own[i] = unit() * unit();
        R_.soft[i] = R_.soft2[i] = 0.05f;
    }
    R_.head = 0u;
    R_.gone = 100.0f * unit();
    R_.roll = unit() < 0.5f ? 0.0f : 0.25f;
    R_.roll += 0.04f * both();
    R_.roll_v = 0.006f * (unit() < 0.5f ? -1.0f : 1.0f);
    R_.wind = 0.0f;
    R_.hue = unit();
    R_.way = 0.0f;
    R_.speed = 0.35f;
    for (i = 0; i < RD; i++) {
        R_.gone += 1.0f;
        rush_row();
    }
    for (i = 0; i < 352u; i++) {                     /* how far down it, by how far to the side of the line: in half dots */
        const float s = 0.5f * (float)i, z = 400.0f / (s + 6.5f), far_ = fm_clampf((s - 3.0f) * (1.0f / 30.0f), 0.0f, 1.0f);
        R_.deep[i] = (uint16_t)(int32_t)(z * 256.0f);
        R_.inv[i] = (uint16_t)(int32_t)(fm_minf(65000.0f, 26.0f * 256.0f * 16.0f / (s + 1.5f)));
        R_.dim[i] = (uint8_t)(int32_t)(255.0f * far_ * (0.62f + 0.38f * fm_minf(1.0f, s * (1.0f / 110.0f))));
        R_.glow[i] = (uint8_t)(int32_t)(96.0f * fm_expf(-s * s * (1.0f / 5.0f)) + 30.0f * fm_expf(-s * (1.0f / 13.0f)));
    }
}
static OWN_FN void rush(const view_t *v, float dt)
{
    /* colours: a wall of them, that slides along */
    static const uint8_t RCOL[8][3] = {{255, 60, 40}, {255, 150, 30}, {250, 90, 170}, {130, 60, 255}, {40, 100, 255}, {30, 210, 230}, {40, 220, 120}, {230, 50, 110}};
    const float pace = fm_clampf(v->pace, 0.6f, 1.7f), l = fm_minf(1.0f, K.lit * 1.12f);
    uint32_t h, a, k;
    ease(&R_.speed, 1.0f, dt * 0.25f);               /* (it gathers) */
    R_.way += dt * pace * 6.5f * R_.speed;
    while (R_.way >= 1.0f) {
        R_.way -= 1.0f;
        R_.gone += 1.0f;
        rush_row();
    }
    R_.roll += R_.roll_v * dt * pace * (0.4f + K.tide);
    R_.wind = 0.55f * sine(K.t * 0.011f) + 0.35f * sine(K.t * 0.0173f + 0.3f);
    R_.hue += dt * 0.012f * pace;
    R_.hue -= fm_floorf(R_.hue);
    for (h = 0; h < 32u; h++) {
        const float at = ((float)h * (1.0f / 32.0f) + R_.hue) * 8.0f;
        const uint32_t i = (uint32_t)(int32_t)at;
        const float f = smooth_(at - (float)i);
        float c[3];
        for (k = 0; k < 3u; k++)
            c[k] = (float)RCOL[i & 7u][k] + ((float)RCOL[(i + 1u) & 7u][k] - (float)RCOL[i & 7u][k]) * f;
        for (a = 0; a < 64u; a++) {                  /* dark, the colour, and nearly white */
            const float t = (float)a * (1.0f / 63.0f), b = fm_minf(1.0f, t * 1.55f) * l, w = fm_maxf(0.0f, t - 0.62f) * 2.0f * l;
            R_.lut[h << 6 | a] = (uint16_t)swap((uint32_t)(int32_t)((c[0] * b * (1.0f - w) + 255.0f * w) * (31.0f / 255.0f)) << 11 | (uint32_t)(int32_t)((c[1] * b * (1.0f - w) + 240.0f * w) * (63.0f / 255.0f)) << 5 | (uint32_t)(int32_t)((c[2] * b * (1.0f - w) + 225.0f * w) * (31.0f / 255.0f)));
        }
    }
}
static OWN_FN void rush_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const int32_t c = (int32_t)(cosine(R_.roll) * 65536.0f), s = (int32_t)(sine(R_.roll) * 65536.0f), wind = (int32_t)(R_.wind * 256.0f);
    const uint32_t scroll = (R_.head << 8) + (uint32_t)(int32_t)(R_.way * 256.0f) - (63u << 8);
    int32_t x, y;
    for (y = y0; y < y0 + rows; y++, px += W) {
        /* across: how far from the line; along: how far down it. 16.16 */
        int32_t across = -c * 120 + c / 2 + s * (y - 120) + s / 2, along = s * 120 - s / 2 + c * (y - 120) + c / 2;
        for (x = 0; x < W; x++, across += c, along -= s) {
            const uint32_t far_ = across < 0 ? 1u : 0u, i = (uint32_t)(far_ ? -across : across) >> 15;
            const int32_t z = (int32_t)R_.deep[i], lat = ((along >> 8) * (int32_t)(R_.inv[i] >> 2) >> 10) + (far_ ? 9000 - z * wind / 256 : z * wind / 256) + (31 << 12);
            const uint32_t d = scroll + (uint32_t)z, fd = d & 255u, fl = (uint32_t)lat & 255u, la = (uint32_t)lat >> 8 & (RL - 1u), lb = (la + 1u) & (RL - 1u);
            const uint8_t *p = R_.tex[(d >> 8) & (RD - 1u)], *q = R_.tex[((d >> 8) + 1u) & (RD - 1u)];
            uint32_t a = p[la] * (256u - fl) + p[lb] * fl, b = q[la] * (256u - fl) + q[lb] * fl;
            a = (a * (256u - fd) + b * fd) >> 16;                                  /* 0..127 */
            a = ((a * R_.dim[i] >> 8) + R_.glow[i]) >> 1;
            px[x] = R_.lut[(((uint32_t)lat + ((((uint32_t)x * 5u ^ (uint32_t)y * 3u) & 3u) << 8)) >> 10 & 31u) << 6 | (a > 63u ? 63u : a)];
        }
    }
}
#undef R_
