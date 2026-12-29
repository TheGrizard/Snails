/* SPDX-License-Identifier: MPL-2.0 */
/* RUSH: the way from one place to another, very fast (part of look.c). (The owner's: "there's a scene in 2001 ... like a bright kaleidoscopic rush". Theirs was done with a camera and a slit in a
 * sheet of metal; none of it is here. What this has of it is only the shape: two planes that meet in a line a long way ahead.) The planes are written on, at the far end, by what is sounding: a note is a
 * streak, where its pitch is, as bright as it is loud. So one is flying down what has been heard. It is never quite straight: the streaks wind, and the line rolls over.
 * Fast, and still nothing in it blinks: what goes by any one place on the screen takes most of a second to come and go.
 * (The first one, on his FM-1: "looks dreadful it's really slow and jerky", at 25 frames: it was the picture that was slow. A long streak that points at you doesn't seem to move. So it goes two and
 * a half times as fast; bands of light and shade come down it; and there are lights on it, a handful to every note, that come out of the distance and go by. One dot in four is worked out, and the
 * others are between them: a third of the work, and it is smoother. Close to the line it is too fine for the screen, and glittered: there it is only a glow) */
#define R_ M.rush
#define RSPARK 64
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
        R_.shade[i] = 0.66f + 0.34f * sine(R_.gone * 0.085f + 0.35f * sine(a * 2.0f + R_.gone * 0.009f) + 0.22f * sine(a * 5.0f));      /* light and shade, that come down it: about one and a half a second */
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
        R_.soft[i] += (put[i] - R_.soft[i]) * 0.17f;
        R_.soft2[i] += (R_.soft[i] - R_.soft2[i]) * 0.24f;
        o[i] = (uint8_t)(int32_t)(127.0f * fm_minf(1.0f, R_.soft2[i] * R_.shade[i] * 1.25f));
    }
}
static void rush_spark(rspark_t *q, float u, float z)
{
    q->u = u;
    q->z = z;
    q->far_ = unit() < 0.5f ? 0u : 1u;
    q->v = span_(1.0f, 1.5f);
    q->l = span_(0.6f, 1.0f);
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
        R_.fine[i] = (uint8_t)(int32_t)(255.0f * smooth_(fm_clampf((s - 24.0f) * (1.0f / 70.0f), 0.0f, 1.0f)));
        R_.deep[i] = (uint16_t)(int32_t)(z * 256.0f);
        R_.inv[i] = (uint16_t)(int32_t)(fm_minf(65000.0f, 26.0f * 256.0f * 16.0f / (s + 1.5f)));
        R_.dim[i] = (uint8_t)(int32_t)(255.0f * far_ * (0.62f + 0.38f * fm_minf(1.0f, s * (1.0f / 110.0f))));
        R_.glow[i] = (uint8_t)(int32_t)(52.0f * fm_expf(-s * s * (1.0f / 60.0f)) + 34.0f * fm_expf(-s * (1.0f / 26.0f)));
    }
    for (i = 0; i < 128u; i++)                       /* what colour, so far along the line: never twice round */
        R_.side[i] = (int8_t)(int32_t)(30.0f * (float)i / ((float)i + 26.0f));
    for (i = 0; i < RSPARK; i++)
        rush_spark(&R_.spark[i], 34.0f * both(), span_(3.0f, 100.0f));
    R_.next = 0u;
}
static OWN_FN void rush(const view_t *v, float dt)
{
    /* colours: a wall of them, that slides along */
    static const uint8_t RCOL[8][3] = {{255, 60, 40}, {255, 150, 30}, {250, 90, 170}, {130, 60, 255}, {40, 100, 255}, {30, 210, 230}, {40, 220, 120}, {230, 50, 110}};
    const float pace = fm_clampf(v->pace, 0.6f, 1.7f), l = fm_minf(1.0f, K.lit * 1.12f);
    uint32_t h, a, k;
    mark_t q;
    ease(&R_.speed, 1.0f, dt * 0.25f);               /* (it gathers) */
    R_.way += dt * pace * 16.0f * R_.speed;
    while (R_.way >= 1.0f) {
        R_.way -= 1.0f;
        R_.gone += 1.0f;
        rush_row();
    }
    while (snail_mark(&q))                           /* a note: a handful of lights, side by side, a long way off */
        for (k = 0; k < 4u; k++) {
            rspark_t *o = &R_.spark[R_.next++ % RSPARK];
            if (o->z > 16.0f || o->z < 1.0f)         /* (never one that is on its way past) */
                rush_spark(o, (float)q.x * 0.22f + 5.0f * both(), span_(40.0f, 58.0f));
        }
    for (k = 0; k < RSPARK; k++) {
        rspark_t *o = &R_.spark[k];
        o->z *= 1.0f - fm_minf(0.3f, dt * pace * 1.25f * R_.speed * o->v);        /* (as if one went faster and faster: then it goes evenly over the screen) */
        if (o->z < 0.75f)
            rush_spark(o, 30.0f * both(), span_(60.0f, 140.0f));
    }
    R_.roll += R_.roll_v * dt * pace * (0.4f + K.tide);
    R_.wind = 0.55f * sine(K.t * 0.011f) + 0.35f * sine(K.t * 0.0173f + 0.3f);
    R_.hue += dt * 0.016f * pace;
    R_.hue -= fm_floorf(R_.hue);
    for (h = 0; h < 64u; h++) {
        const float at = ((float)h * (1.0f / 64.0f) + R_.hue) * 8.0f;
        const uint32_t i = (uint32_t)(int32_t)at;
        const float f = smooth_(at - (float)i);
        float c[3];
        for (k = 0; k < 3u; k++)
            c[k] = (float)RCOL[i & 7u][k] + ((float)RCOL[(i + 1u) & 7u][k] - (float)RCOL[i & 7u][k]) * f;
        for (a = 0; a < 32u; a++) {                  /* dark, the colour, and nearly white */
            const float t = (float)a * (1.0f / 31.0f), b = fm_minf(1.0f, t * 1.55f) * l, w = fm_maxf(0.0f, t - 0.62f) * 2.0f * l;
            R_.lut[h << 5 | a] = (uint16_t)((uint32_t)(int32_t)((c[0] * b * (1.0f - w) + 255.0f * w) * (31.0f / 255.0f)) << 11 | (uint32_t)(int32_t)((c[1] * b * (1.0f - w) + 240.0f * w) * (63.0f / 255.0f)) << 5 | (uint32_t)(int32_t)((c[2] * b * (1.0f - w) + 225.0f * w) * (31.0f / 255.0f)));
        }
    }
}
/* a light on it, and its trail: a line, thin far off and wide near by, its edges soft */
static void rush_line(uint16_t *px, int32_t y0, int32_t rows, const rspark_t *o, float c, float s)
{
    float at[2][2], w, l, dx, dy, m0, m1, mid, slope, len, wide;
    const uint32_t steep_hue = ((uint32_t)(int32_t)(R_.side[(uint32_t)(int32_t)fm_minf(127.0f, fm_fabsf(o->u))] * (o->u < 0.0f ? -1.0f : 1.0f)) + (o->far_ ? 3u : 0u)) & 63u;
    const uint32_t col = mix565(R_.lut[steep_hue << 5 | 27u], 0xFFFFu, 12u);
    int32_t i, m, a, b;
    for (i = 0; i < 2; i++) {
        const float z = i ? o->z * 1.7f + 0.3f : o->z, sh = 400.0f / fm_maxf(z, 0.75f) - 6.5f, across = 0.5f * sh * (o->far_ ? -1.0f : 1.0f), along = (o->u - z * R_.wind * (o->far_ ? -1.0f : 1.0f)) * (sh + 1.5f) * (1.0f / 26.0f);
        if (sh < 1.0f)
            return;
        at[i][0] = 119.5f + c * across - s * along;
        at[i][1] = 119.5f + s * across + c * along;
    }
    w = 0.8f + 6.5f / (o->z + 1.6f);
    l = o->l * fm_minf(1.0f, (60.0f - o->z) * (1.0f / 24.0f)) * fm_minf(1.0f, K.lit * 1.12f);
    if (l <= 0.0f)
        return;
    dx = at[1][0] - at[0][0];
    dy = at[1][1] - at[0][1];
    if ((at[0][1] < (float)y0 - 4.0f && at[1][1] < (float)y0 - 4.0f) || (at[0][1] > (float)(y0 + rows) + 4.0f && at[1][1] > (float)(y0 + rows) + 4.0f) || (at[0][0] < -4.0f && at[1][0] < -4.0f) || (at[0][0] > 244.0f && at[1][0] > 244.0f))
        return;
    i = fm_fabsf(dy) > fm_fabsf(dx);                 /* along whichever it goes further */
    m0 = at[0][i];
    m1 = at[1][i];
    len = m1 - m0;
    if (fm_fabsf(len) < 0.6f)
        return;
    slope = (at[1][!i] - at[0][!i]) / len;
    wide = 0.5f * w * fm_sqrtf(1.0f + slope * slope);
    a = (int32_t)fm_clampf(fm_minf(m0, m1), i ? (float)y0 : 0.0f, i ? (float)(y0 + rows) : WF);
    b = (int32_t)fm_clampf(fm_maxf(m0, m1) + 1.0f, i ? (float)y0 : 0.0f, i ? (float)(y0 + rows) : WF);
    for (m = a; m < b; m++) {
        const float k = fm_clampf(((float)m - m0) / len, 0.0f, 1.0f), lit = l * (1.0f - k) * fm_minf(1.0f, 0.3f + k * 6.0f) * 32.0f;
        int32_t p, e;
        mid = at[0][!i] + ((float)m - m0) * slope;
        if (mid < -6.0f || mid > 246.0f)
            continue;
        p = (int32_t)(mid - wide + 8.0f) - 8;
        e = (int32_t)(mid + wide + 9.0f) - 8;
        for (; p <= e; p++) {
            const float in = fm_minf(1.0f, wide + 0.5f - fm_fabsf((float)p - mid));
            const int32_t x = i ? p : m, y = (i ? m : p) - y0;
            if (in > 0.0f && (uint32_t)x < W && (uint32_t)y < (uint32_t)rows)
                px[y * W + x] = (uint16_t)mix565(px[y * W + x], col, (uint32_t)(int32_t)(in * lit));
        }
    }
}
/* every other dot of a row */
static void rush_row_of(uint16_t *o, int32_t y, int32_t c, int32_t s, int32_t wind, uint32_t scroll)
{
    /* across: how far from the line; along: how far down it. 16.16 */
    int32_t across = -c * 120 + c / 2 + s * (y - 120) + s / 2, along = s * 120 - s / 2 + c * (y - 120) + c / 2, x;
    c *= 2;
    s *= 2;
    for (x = 0; x < W; x += 2, across += c, along -= s) {
        const uint32_t far_ = across < 0 ? 1u : 0u, i = (uint32_t)(far_ ? -across : across) >> 15;
        const int32_t z = (int32_t)R_.deep[i], bend = z * wind >> 8, turn = ((along >> 8) * (int32_t)(R_.inv[i] >> 2) >> 10) + (far_ ? -bend : bend), lat = turn + (far_ ? 9000 + (31 << 12) : 31 << 12), t_ = (turn < 0 ? -turn : turn) >> 8, h = R_.side[t_ > 127 ? 127 : t_];
        const uint32_t d = scroll + (uint32_t)z, fd = d & 255u, fl = (uint32_t)lat & 255u, la = (uint32_t)lat >> 8 & (RL - 1u), lb = (la + 1u) & (RL - 1u);
        const uint8_t *p = R_.tex[(d >> 8) & (RD - 1u)], *q = R_.tex[((d >> 8) + 1u) & (RD - 1u)];
        uint32_t a = p[la] * (256u - fl) + p[lb] * fl;
        a = (a * (256u - fd) + (q[la] * (256u - fl) + q[lb] * fl) * fd) >> 16;     /* 0..127 */
        a = (34u * (256u - R_.fine[i]) + a * R_.fine[i]) >> 8;
        a = (a * R_.dim[i] >> 8) + R_.glow[i];
        o[x] = R_.lut[(((uint32_t)(turn < 0 ? -h : h) + (far_ * 3u)) & 63u) << 5 | (a > 127u ? 31u : a >> 2)];
    }
}
#define MEAN(a_, b_) (((a_) & (b_)) + ((((a_) ^ (b_)) & 0xF7DEu) >> 1))
static OWN_FN void rush_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const float cf = cosine(R_.roll), sf = sine(R_.roll);
    const int32_t c = (int32_t)(cf * 65536.0f), s = (int32_t)(sf * 65536.0f), wind = (int32_t)(R_.wind * 256.0f);
    const uint32_t scroll = (R_.head << 8) + (uint32_t)(int32_t)(R_.way * 256.0f) - (63u << 8);
    uint16_t last[W] __attribute__((aligned(4)));
    int32_t x, y;
    uint32_t i;
    for (y = 0; y <= rows; y += 2) {                 /* (and the row after the last, for what is between) */
        uint16_t *o = y < rows ? px + y * W : last;
        rush_row_of(o, y0 + y, c, s, wind, scroll);
        for (x = 0; x < W - 2; x += 2)
            o[x + 1] = (uint16_t)MEAN(o[x], o[x + 2]);
        o[W - 1] = o[W - 2];
        if (y) {
            const uint32_t *a = (const uint32_t *)(const void *)(px + (y - 2) * W), *b = (const uint32_t *)(const void *)o;
            uint32_t *m = (uint32_t *)(void *)(px + (y - 1) * W);
            for (x = 0; x < W / 2; x++)
                m[x] = (a[x] & b[x]) + (((a[x] ^ b[x]) & 0xF7DEF7DEu) >> 1);
        }
    }
    for (i = 0; i < RSPARK; i++)
        if (R_.spark[i].z < 60.0f)
            rush_line(px, y0, rows, &R_.spark[i], cf, sf);
    for (i = 0; i < (uint32_t)(rows * W) / 2u; i++) {
        uint32_t *o = (uint32_t *)(void *)px + i;
        *o = (*o >> 8 & 0x00FF00FFu) | (*o & 0x00FF00FFu) << 8;
    }
}
#undef MEAN
#undef R_
