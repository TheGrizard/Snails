/* SPDX-License-Identifier: MPL-2.0 */
/* RUSH: the way from one place to another, very fast (part of look.c). (The owner's: "there's a scene in 2001 ... like a bright kaleidoscopic rush". It was two planes that met in a line; then, seeing it on
 * his FM-1, "I think rush could be more of a spiral in keeping with the snail theme".) So it is a shell, from the inside: a tube wound round and round, each whorl a little over twice the one within it. One
 * comes up it. A shell is the same at every size, so to go on up it for ever is only to turn it, and there is always another whorl in the middle.
 *
 * It is written on, at the small end, by what is sounding: a note is a streak along the tube, where its pitch is across it, as bright as it is loud. So one is flying up what has been heard. The light comes
 * from one side, and makes it round. And there are lights in it, a handful to every note, that run along the whorls, out of the middle and by.
 * Fast, and still nothing in it blinks: what goes by any one place on the screen takes most of a second to come and go.
 *
 * One dot in four is worked out and the others are between them. For each it has to be known how far round it is and how many whorls out: that is kept, for a quarter of the screen (the rest is that, turned
 * over). In 4096ths of a turn: out + round - way, whole, is which whorl; what is left over, how far across it */
#define R_ M.rush
#define RSPARK 64
#define RD 128                                       /* so many rows of it, sixteen to a turn, the newest innermost */
#define RL 64                                        /* and so many places across the tube */
#define RQ 69                                        /* a quarter of the screen, every other dot, from the middle, which is not quite in the middle */
#define RGROW 0.76f                                  /* a whorl is e to this times the last */
#define RFIRST 2.70f                                 /* how many whorls out the newest row is: nine dots or so from the middle */
static float rush_round(float x, float y)            /* how far round, in turns, 0..1/4 */
{
    const float t = x > y ? y / x : x / fm_maxf(y, 1e-6f), q = t * t, a = t * (0.15915494f + q * (-0.05259677f + q * (0.02828446f + q * (-0.01230688f + q * 0.00246449f))));
    return x > y ? a : 0.25f - a;
}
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
        R_.shade[i] = 0.74f + 0.26f * sine(R_.gone * 0.125f + 0.35f * sine(a * 2.0f + R_.gone * 0.009f) + 0.22f * sine(a * 5.0f));      /* light and shade, that come down it: one a second */
    }
    for (i = 0; i < n; i++) {
        const float at = (fm_log2f(fm_maxf(hz[i], 20.0f)) - 4.6f) * 13.0f, w = 1.0f + 1.0f * fm_minf(1.0f, amp[i] * 3.0f), l = fm_minf(1.0f, 2.0f * fm_sqrtf(fm_maxf(amp[i], 0.0f)));
        k = (int32_t)at;
        for (j = -4; j <= 5; j++) {
            const float d = ((float)(k + j) - at) / w, q = l * fm_maxf(0.0f, 1.0f - d * d * 0.20f) * (d * d < 1.0f ? 1.0f : 0.45f);
            float *p = &put[(k + j) & (RL - 1)];
            *p = fm_maxf(*p, q);
        }
    }
    for (j = 0; j < 2; j++) {                        /* (nothing finer than the screen can show: it would crawl) */
        float was = put[0];
        for (i = 0; i < RL; i++) {
            const float is = put[i];
            put[i] = 0.25f * was + 0.5f * is + 0.25f * put[i + 1u < RL ? i + 1u : i];
            was = is;
        }
    }
    o = R_.tex[R_.head++ & (RD - 1u)];
    for (i = 0; i < RL; i++) {
        R_.soft[i] += (put[i] - R_.soft[i]) * 0.22f;
        R_.soft2[i] += (R_.soft[i] - R_.soft2[i]) * 0.30f;
        o[i] = (uint8_t)(int32_t)(127.0f * fm_minf(1.0f, R_.soft2[i] * R_.shade[i] * 1.25f));
    }
}
static void rush_spark(rspark_t *q, float u, float z)
{
    q->u = u;                                        /* how far across the tube, 0..1 */
    q->z = z;                                        /* how many whorls out */
    q->far_ = rnd() >> 24;                           /* its colour */
    q->v = span_(0.75f, 1.35f);
    q->l = span_(0.6f, 1.0f);
}
static void rush_born(void)
{
    uint32_t i, j;
    for (i = 0; i < RL; i++) {
        R_.own[i] = unit() * unit();
        R_.soft[i] = R_.soft2[i] = 0.05f;
    }
    R_.gone = 100.0f * unit();
    R_.hue = unit();
    R_.way = 0.0f;
    R_.speed = 0.35f;
    R_.cx = 120 + 2 * (int32_t)(8.0f * both());
    R_.cy = 120 + 2 * (int32_t)(8.0f * both());
    R_.left = unit() < 0.5f;                         /* (a shell in ten thousand is wound the other way. Here, every second one) */
    R_.head = 0u;
    for (i = 0; i < RD; i++) {
        R_.gone += 1.0f;
        rush_row();
    }
    R_.head = (uint32_t)(int32_t)(16.0f * (8.0f + 1.0f - RFIRST)) + 1u;            /* (the row to be written next) */
    for (j = 0; j < RQ; j++)
        for (i = 0; i < RQ; i++) {
            const float x = 2.0f * (float)i, y = 2.0f * (float)j, r = fm_maxf(fm_sqrtf(x * x + y * y), 1.0f), q = 0.5f * fm_logf(r * r) * (1.0f / RGROW);
            R_.round_[j][i] = (uint16_t)(int32_t)(4096.0f * rush_round(x, y) + 0.5f);
            R_.out[j][i] = (uint16_t)(int32_t)(4096.0f * q + 0.5f);
        }
    for (i = 0; i < 64u; i++) {                      /* so many eighths of a whorl out: how much of what is written can be told there, and the light in the middle */
        const float r = fm_expf(RGROW * 0.125f * (float)i);
        R_.fine[i] = (uint8_t)(int32_t)(255.0f * smooth_(fm_clampf((r - 16.0f) * (1.0f / 60.0f), 0.0f, 1.0f)) * (1.0f - 0.62f * smooth_(fm_clampf((r - 60.0f) * (1.0f / 80.0f), 0.0f, 1.0f))));
        R_.dim[i] = (uint8_t)(int32_t)(255.0f * smooth_(fm_clampf((r - 1.0f) * (1.0f / 9.0f), 0.0f, 1.0f)));
        R_.glow[i] = (uint8_t)(int32_t)(100.0f * fm_expf(-r * (1.0f / 7.0f)));
    }
    for (j = 0; j < 32u; j++)                        /* the tube is round, and the light is over to the left: how light it is, so far across, so far round */
        for (i = 0; i < 64u; i++) {
            const float t = ((float)i + 0.5f) * (1.0f / 64.0f), dome = fm_sqrtf(fm_maxf(0.0f, 1.0f - (2.0f * t - 1.0f) * (2.0f * t - 1.0f))), lean = (2.0f * t - 1.0f) * cosine((float)j * (1.0f / 32.0f) - 0.62f);
            const float edge = fm_minf(1.0f, fm_minf(t, 1.0f - t) * 8.0f + 0.12f);
            R_.lit[j][i] = (uint8_t)(int32_t)(255.0f * fm_clampf((0.20f + 0.52f * dome + 0.34f * lean) * (0.25f + 0.75f * smooth_(edge)), 0.06f, 1.0f));
        }
    for (i = 0; i < RSPARK; i++)
        rush_spark(&R_.spark[i], span_(0.12f, 0.88f), span_(1.6f, 6.6f));
    R_.next = 0u;
}
/* where the lights are in this frame, and their trails, which lie along the whorls: once, not for every band */
static void rush_lights(void)
{
    uint32_t i, k;
    for (k = 0; k < RSPARK; k++) {
        const rspark_t *o = &R_.spark[k];
        for (i = 0; i < 6u; i++) {
            const float z = o->z - 0.030f * (float)i;
            float r, a = o->u + R_.way - z, l;
            R_.wide[k][i] = 0u;                      /* (not to be seen) */
            if (z < 1.2f)
                continue;
            r = fm_expf(RGROW * z);
            a -= fm_floorf(a);
            a = R_.left ? 0.5f - a : a;
            R_.at[k][i][0] = (int16_t)(int32_t)(8.0f * fm_clampf((float)R_.cx + r * cosine(a), -400.0f, 700.0f));
            R_.at[k][i][1] = (int16_t)(int32_t)(8.0f * fm_clampf((float)R_.cy + r * sine(a), -400.0f, 700.0f));
            /* (a whole wide one going by at the edge of the screen would be a flash; the many of them, too many) */
            l = o->l * fm_minf(1.0f, K.lit * 1.12f) * (1.0f - 0.66f * smooth_(fm_clampf((r - 50.0f) * (1.0f / 60.0f), 0.0f, 1.0f))) * fm_minf(1.0f, (z - 1.2f) * 2.0f);
            R_.wide[k][i] = (uint8_t)(int32_t)(64.0f * fm_minf(3.0f, 0.8f + 0.030f * r) * (1.08f - 0.14f * (float)i));
            R_.much[k][i] = (uint8_t)(int32_t)(255.0f * l * (1.0f - (float)i * (1.0f / 5.0f)));
        }
    }
}
static OWN_FN void rush(const view_t *v, float dt)
{
    /* colours: a wall of them, that slides along */
    static const uint8_t RCOL[8][3] = {{255, 60, 40}, {255, 150, 30}, {250, 90, 170}, {130, 60, 255}, {40, 100, 255}, {30, 210, 230}, {40, 220, 120}, {230, 50, 110}};
    const float pace = fm_clampf(v->pace, 0.6f, 1.7f), l = fm_minf(1.0f, K.lit * 1.12f);
    uint32_t h, a, k;
    mark_t q;
    ease(&R_.speed, 1.0f, dt * 0.25f);               /* (it gathers) */
    dt = fm_minf(dt * pace * R_.speed, 0.12f);
    R_.way += dt * 0.42f;                            /* whorls a second */
    while (16.0f * (R_.way + 9.0f - RFIRST) + 1.0f > (float)R_.head) {
        R_.gone += 1.0f;
        rush_row();
    }
    if (R_.way >= 8.0f) {                            /* (round again: as many turns as are kept) */
        R_.way -= 8.0f;
        R_.head -= RD;
    }
    while (snail_mark(&q))                           /* a note: a handful of lights, one behind another, out of the middle */
        for (k = 0; k < 4u; k++) {
            rspark_t *o = &R_.spark[R_.next++ % RSPARK];
            if (o->z < 3.4f || o->z > 6.7f)          /* (never one that is on its way past) */
                rush_spark(o, fm_clampf(0.5f + (float)q.x * 0.0032f + 0.08f * both(), 0.1f, 0.9f), 1.7f - 0.22f * (float)k);
        }
    for (k = 0; k < RSPARK; k++) {
        rspark_t *o = &R_.spark[k];
        o->z += dt * (0.42f + 0.74f * o->v);
        if (o->z > 7.0f)
            rush_spark(o, span_(0.12f, 0.88f), span_(-1.5f, 1.8f));
    }
    R_.hue += dt * 0.016f;
    R_.hue -= fm_floorf(R_.hue);
    rush_lights();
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
/* a light in it, and its trail: a line, thin far in and wide near by, its edges soft; from at[0] to at[1], this much of it lit at each end */
static void rush_line(uint16_t *px, int32_t y0, int32_t rows, float at[2][2], float w, float la, float lb, uint32_t col)
{
    float dx, dy, m0, m1, mid, slope, len, wide;
    int32_t i, m, a, b;
    dx = at[1][0] - at[0][0];
    dy = at[1][1] - at[0][1];
    if ((at[0][1] < (float)y0 - 5.0f && at[1][1] < (float)y0 - 5.0f) || (at[0][1] > (float)(y0 + rows) + 5.0f && at[1][1] > (float)(y0 + rows) + 5.0f) || (at[0][0] < -5.0f && at[1][0] < -5.0f) || (at[0][0] > 245.0f && at[1][0] > 245.0f))
        return;
    i = fm_fabsf(dy) > fm_fabsf(dx);                 /* along whichever it goes further */
    m0 = at[0][i];
    m1 = at[1][i];
    len = m1 - m0;
    if (fm_fabsf(len) < 0.3f)
        return;
    slope = (at[1][!i] - at[0][!i]) / len;
    wide = 0.5f * w * fm_sqrtf(1.0f + slope * slope);
    /* (each dot along it once: where one piece ends the next begins) */
    a = (int32_t)(fm_clampf(fm_minf(m0, m1) + 0.5f, i ? (float)y0 : 0.0f, i ? (float)(y0 + rows) : WF));
    b = (int32_t)(fm_clampf(fm_maxf(m0, m1) + 0.5f, i ? (float)y0 : 0.0f, i ? (float)(y0 + rows) : WF));
    for (m = a; m < b; m++) {
        const float lit = (la + (lb - la) * fm_clampf(((float)m - m0) / len, 0.0f, 1.0f)) * 32.0f;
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
static void rush_light(uint16_t *px, int32_t y0, int32_t rows, uint32_t k)
{
    const uint32_t col = mix565(R_.lut[(R_.spark[k].far_ & 63u) << 5 | 26u], 0xFFFFu, 17u);
    uint32_t i;
    for (i = 1; i < 6u && R_.wide[k][i]; i++) {
        const int16_t *a = R_.at[k][i - 1u], *b = R_.at[k][i];
        float at[2][2];
        if ((a[1] < 8 * y0 - 40 && b[1] < 8 * y0 - 40) || (a[1] > 8 * (y0 + rows) + 40 && b[1] > 8 * (y0 + rows) + 40))
            continue;
        at[0][0] = 0.125f * (float)a[0];
        at[0][1] = 0.125f * (float)a[1];
        at[1][0] = 0.125f * (float)b[0];
        at[1][1] = 0.125f * (float)b[1];
        rush_line(px, y0, rows, at, (float)R_.wide[k][i] * (1.0f / 64.0f), (float)R_.much[k][i - 1u] * (1.0f / 255.0f), (float)R_.much[k][i] * (1.0f / 255.0f), col);
    }
}
/* every other dot of a row */
static void rush_row_of(uint16_t *o, int32_t y)
{
    const int32_t dy = (y - R_.cy) / 2, way = (int32_t)(R_.way * 4096.0f);
    const uint16_t *rq = R_.round_[dy < 0 ? -dy : dy], *oq = R_.out[dy < 0 ? -dy : dy];
    int32_t x, dx = -R_.cx / 2;
    for (x = 0; x < W; x += 2, dx++) {
        const uint32_t k = (uint32_t)(dx < 0 ? -dx : dx);
        int32_t a = rq[k], w, n;
        uint32_t t, out = oq[k], in, fr, d, b, c;
        const uint8_t *p, *q;
        if ((dx < 0) != (int)R_.left)
            a = 2048 - a;
        if (dy < 0)
            a = -a;
        a &= 4095;
        w = (int32_t)out + a - way;
        n = w >> 12;
        t = (uint32_t)w & 4095u;                     /* across the tube */
        d = (uint32_t)(a - n * 4096);                /* and along it: sixteen rows to a turn */
        fr = d & 255u;
        d >>= 8;
        p = R_.tex[d & (RD - 1u)];
        q = R_.tex[(d + 1u) & (RD - 1u)];
        in = t >> 6;
        c = in < RL - 1u ? in + 1u : in;
        b = t & 63u;
        b = ((p[in] * (64u - b) + p[c] * b) * (256u - fr) + (q[in] * (64u - b) + q[c] * b) * fr) >> 14;            /* 0..127 */
        out >>= 9;
        out = out > 63u ? 63u : out;
        b = (44u * (256u - R_.fine[out]) + b * R_.fine[out]) >> 8;
        b = 14u + b;
        b = (b * R_.lit[(R_.left ? (2048u - (uint32_t)a) & 4095u : (uint32_t)a) >> 7][in] >> 7) * R_.dim[out] >> 8;
        b += R_.glow[out];
        o[x] = R_.lut[((((d << 8 | fr) * 11u + t * 13u) >> 12) & 63u) << 5 | (b > 127u ? 31u : b >> 2)];
    }
}
#define MEAN(a_, b_) (((a_) & (b_)) + ((((a_) ^ (b_)) & 0xF7DEu) >> 1))
static OWN_FN void rush_band(uint16_t *px, int32_t y0, int32_t rows)
{
    uint16_t last[W] __attribute__((aligned(4)));
    int32_t x, y;
    uint32_t i;
    for (y = 0; y <= rows; y += 2) {                 /* (and the row after the last, for what is between) */
        uint16_t *o = y < rows ? px + y * W : last;
        rush_row_of(o, y0 + y);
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
        rush_light(px, y0, rows, i);
    for (i = 0; i < (uint32_t)(rows * W) / 2u; i++) {
        uint32_t *o = (uint32_t *)(void *)px + i;
        *o = (*o >> 8 & 0x00FF00FFu) | (*o & 0x00FF00FFu) << 8;
    }
}
#undef MEAN
#undef R_
