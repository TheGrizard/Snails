/* SPDX-License-Identifier: MPL-2.0 */
/* VOID (part of look.c): the heart of the shell. Bare walls, no light but one weak torch, and nothing in it. (The owner's: the dark that never ends, "a presence lurking", "a tunnel in the dark",
 * as he remembered it out of House of Leaves; nothing here is the book's.) It is a passage; it is a hall so large that there is only floor; it is a hole one goes through on hands and
 * knees; and it is a stair, down and round, that is much too long. It becomes one out of the other while we are in it. HOLLOW is what is heard there, and leads.
 *   On the stair there is one door to each turn. It is always the same door. Nearly
 *
 * Drawn without looking for anything: how far off the walls are goes only by the column, how far the floor and what is overhead only by the row, so each is worked out once and every dot takes the
 * nearer of the two. The light is the same: so much across, times so much down, times what the nearer one gives back */
#define V_ M.hole
#define TREAD 0.42f
#define VFOC 178.0f
#define NMOTE 30u
enum { V_PASSAGE, V_HALL, V_STAIR, V_HOLE };
static COLD_FN void void_born(void)
{
    uint32_t i, j, k;
    uint8_t *t;
    for (i = 0; i < sizeof V_; i++)
        ((uint8_t *)&V_)[i] = 0u;
    t = V_.tex;
    for (i = 0; i < 64u * 64u; i++)
        t[i] = (uint8_t)(rnd() >> 24);
    for (k = 0; k < 3u; k++)                         /* (plaster, or stone: it isn't clear) */
        for (i = 0; i < 64u; i++)
            for (j = 0; j < 64u; j++)
                t[i << 6 | j] = (uint8_t)((t[i << 6 | j] * 2u + t[i << 6 | ((j + 1u) & 63u)] + t[((i + 1u) & 63u) << 6 | j]) >> 2);
    V_.s = 40.0f * unit();
    V_.bx = V_.by = 120.0f;
    V_.turn_t = span_(3.0f, 9.0f);
    V_.left = span_(14.0f, 30.0f);
    V_.first = 1u;
    V_.dim = 1.0f;
    V_.heard = 0xFFFFFFFFu;
    V_.odd = rnd();
    V_.way = unit() < 0.5f ? -1.0f : 1.0f;
    V_.room = (rnd() >> 9) % 5u;
    V_.room = V_.room > V_HOLE ? (uint32_t)V_STAIR : V_.room;
    V_.bend_to = 0.15f * both();
    for (i = 0; i < NMOTE; i++) {
        V_.mote[i][0] = 1.1f * both();
        V_.mote[i][1] = 0.9f * both();
        V_.mote[i][2] = 0.5f + 3.5f * unit();
    }
}
static OWN_FN void void_(const view_t *v, float dt)
{
    static const float WIDE[4] = {0.75f, 13.0f, 0.86f, 0.44f}, HIGH[4] = {0.95f, 11.0f, 1.25f, 0.30f}, EYE_[4] = {1.50f, 1.60f, 1.60f, 0.40f}, STEP[4] = {0.70f, 0.72f, TREAD, 0.34f}, LAST[4] = {32.0f, 44.0f, 80.0f, 27.0f};
    const float slow_ = dt * (1.0f / 5.0f);
    float walked, w, k_, yaw, sway, bob, pitch, a, top, near_;
    int32_t x, y, i, lb = 0, rb = W, px_;
    uint32_t n;
    mark_t q;
    if (V_.first) {                                  /* it isn't always the same part of it. ("The House of Leaves always starts at the same part of the tunnel") */
        const float vary = 0.35f * sine((float)(V_.odd >> 8 & 255u) * (1.0f / 256.0f));
        V_.first = 0u;
        if (v->room < 4u && !foreseen())
            V_.room = v->room;
        V_.lw = fm_log2f(WIDE[V_.room]) + vary;
        V_.h = HIGH[V_.room] * (1.0f + 0.5f * vary);
        V_.e = EYE_[V_.room];
        V_.len = STEP[V_.room];
        V_.slope = V_.room == V_STAIR ? 0.62f : 0.0f;
        V_.bend = V_.room == V_STAIR ? 0.30f * V_.way : V_.room == V_HALL ? 0.0f : V_.bend_to;
    }
    if (v->room < 4u && !(foreseen() && F.phase != F_LIVE)) {
        if (V_.room != v->room && v->room == V_STAIR)
            V_.way = -V_.way;
        V_.room = v->room;
        walked = V_.last > 0.0f && v->step >= V_.last && v->step - V_.last < 2.0f ? v->step - V_.last : 0.0f;
        V_.last = v->step + 1e-3f;
        V_.foot += walked;
    } else {                                         /* (with another sound it finds its own way) */
        V_.left -= dt * fm_clampf(v->pace, 0.6f, 1.6f);
        if (V_.left <= 0.0f) {
            V_.room = V_.room == V_PASSAGE ? (rnd() >> 9) % 3u + 1u : V_.room == V_STAIR ? V_HALL : unit() < 0.5f ? V_STAIR : V_PASSAGE;
            V_.left = LAST[V_.room] * span_(0.8f, 1.3f);
            V_.way = unit() < 0.5f ? -1.0f : 1.0f;
        }
        walked = dt * 0.95f * fm_clampf(v->pace, 0.6f, 1.5f);
        V_.foot += walked;
        V_.last = 0.0f;
    }
    V_.foot -= V_.foot > 4096.0f ? 4096.0f : 0.0f;
    V_.len += (STEP[V_.room] - V_.len) * fm_minf(1.0f, slow_ * 2.0f);
    V_.s += walked * V_.len;
    /* it becomes what it is becoming */
    V_.lw += (fm_log2f(WIDE[V_.room]) - V_.lw) * fm_minf(1.0f, slow_);
    V_.h += (HIGH[V_.room] - V_.h) * fm_minf(1.0f, slow_ * (HIGH[V_.room] > V_.h ? 0.35f : 1.2f));
    V_.e += (EYE_[V_.room] - V_.e) * fm_minf(1.0f, slow_ * 1.3f);
    V_.slope += ((V_.room == V_STAIR ? 0.62f : 0.0f) - V_.slope) * fm_minf(1.0f, slow_ * 0.8f);
    V_.turn_t -= dt;
    if (V_.turn_t <= 0.0f) {
        V_.turn_t = span_(6.0f, 13.0f);
        V_.bend_to = unit() < 0.35f ? 0.0f : 0.15f * both();
    }
    a = V_.room == V_STAIR ? 0.30f * V_.way : V_.room == V_HALL ? 0.0f : V_.bend_to;
    V_.bend += (a - V_.bend) * fm_minf(1.0f, slow_ * 0.9f);
    w = fm_exp2f(V_.lw);
    k_ = V_.bend;
    /* the eyes, and the hand with the torch in it: neither is ever quite still */
    V_.t += dt;
    bob = 0.018f * sine(V_.foot) * V_.e;
    sway = 0.010f * sine(V_.foot * 0.5f);
    yaw = k_ * fm_minf(1.5f, 0.6f + w) + 0.05f * sine(V_.t * 0.021f) + sway;
    pitch = -0.10f - 0.62f * V_.slope + 0.03f * sine(V_.t * 0.027f) + (V_.e < 1.0f ? 0.08f : 0.0f);
    ease(&V_.bx, 120.0f + 34.0f * sine(V_.t * 0.043f) + 20.0f * sine(V_.t * 0.071f + 0.3f) + 90.0f * (k_ > 0.0f ? fm_minf(k_, 0.3f) : fm_maxf(k_, -0.3f)), dt * 1.1f);
    ease(&V_.by, 122.0f + 17.0f * sine(V_.t * 0.037f + 0.2f) + (w > 3.0f ? 34.0f : 0.0f) + 42.0f * V_.slope + 6.0f * sine(V_.foot), dt * 1.1f);
    while (snail_mark(&q)) {                         /* (a note: we look that way) */
        V_.bx += (float)q.x * 0.035f;
        V_.by -= (float)q.y * 0.02f;
    }
    /* something is there: the light doesn't go out, but it thinks about it */
    if (V_.heard == 0xFFFFFFFFu)
        V_.heard = v->clang;
    if (v->clang != V_.heard)
        V_.fear = 11.0f;
    V_.heard = v->clang;
    V_.fear = fm_maxf(0.0f, V_.fear - dt);
    ease(&V_.dim, (V_.fear > 0.0f ? 0.42f : 1.0f) * (1.0f - 0.32f * F.p) * (0.96f + 0.04f * sine(V_.t * 0.31f) * sine(V_.t * 0.53f)), dt * (V_.fear > 0.0f ? 0.6f : 0.35f));
    /* how far it is to the floor, and to what is overhead, along each row */
    for (y = 0; y < W; y++) {
        const float up_ = (119.5f - (float)y) * (1.0f / VFOC) + pitch, d = up_ + V_.slope;       /* (it goes down as the stair does) */
        V_.rz[y] = d > 1e-3f ? fm_minf((V_.h - bob) / d, 60.0f) : 60.0f;
        V_.rk[y] = 0u;
        V_.up[y] = up_;
    }
    a = V_.s * (1.0f / TREAD);
    a -= fm_floorf(a);                               /* (so far over the tread we are on) */
    top = WF;
    for (i = 0; i < 44; i++) {                       /* a tread at a time; from the near ones up the screen */
        const float z1 = ((float)i + 1.0f - a) * TREAD, deep = -(V_.e + bob) - V_.slope * TREAD * ((float)i - a + 0.5f);
        const int32_t to = clamp_((int32_t)(119.5f - VFOC * (deep / z1 - pitch)), 0, W);
        for (y = (int32_t)top - 1; y >= to; y--) {
            const float up_ = V_.up[y];
            const float z = up_ < -1e-4f ? fm_minf(deep / up_, 60.0f) : 60.0f;
            if (z < V_.rz[y]) {
                const float in = (z1 - z) * (1.0f / TREAD);          /* 0 its far edge */
                V_.rz[y] = z;
                V_.rk[y] = (uint8_t)(1 + (int32_t)(254.0f * fm_clampf(in, 0.0f, 1.0f)));
            }
        }
        top = fm_minf(top, (float)to);
        if (to <= 0)
            break;
    }
    /* and to the walls, along each column: from near to far, each hides what is behind it */
    for (x = 0; x < W; x++) {
        V_.cz[x] = 60.0f;
        V_.door[x] = 0u;
    }
    near_ = 0.12f;
    for (i = 0; i < 60 && lb < rb; i++) {
        const float z = near_, z2 = near_ * 1.10f + 0.01f, m = 0.5f * k_ * z2 * z2 - yaw * z2, o = 0.5f * k_ * z * z - yaw * z;
        const float l0 = 120.0f + VFOC * (o - w) / z, l1 = 120.0f + VFOC * (m - w) / z2, r0 = 120.0f + VFOC * (o + w) / z, r1 = 120.0f + VFOC * (m + w) / z2;
        int32_t to = clamp_((int32_t)l1, 0, W);
        for (px_ = lb; px_ < to && px_ < rb; px_++) {
            const float f = l1 - l0 > 0.01f ? fm_clampf(((float)px_ + 0.5f - l0) / (l1 - l0), 0.0f, 1.0f) : 1.0f;
            V_.cz[px_] = 1.0f / ((1.0f - f) / z + f / z2);
        }
        lb = to > lb ? to : lb;
        to = clamp_((int32_t)r1, 0, W);
        for (px_ = rb - 1; px_ >= to && px_ >= lb; px_--) {
            const float f = r0 - r1 > 0.01f ? fm_clampf((r0 - (float)px_ - 0.5f) / (r0 - r1), 0.0f, 1.0f) : 1.0f;
            V_.cz[px_] = 1.0f / ((1.0f - f) / z + f / z2);
        }
        rb = to < rb ? to : rb;
        near_ = z2;
        if (z2 > 16.0f)
            break;
    }
    V_.wide = w;
    /* the light: across and down; and what each gives back, so far off */
    {
        const float strong = K.lit * V_.dim * 1.62f, s1 = 1.0f / (2.0f * 62.0f * 62.0f), s2 = 1.0f / (2.0f * 33.0f * 33.0f);
        for (x = 0; x < W; x++) {
            const float dx = (float)x + 0.5f - V_.bx, dy = (float)x + 0.5f - V_.by, z = V_.cz[x], c = fm_minf(1.0f, 1.25f * w / fm_maxf(z, 0.2f));
            V_.gx[0][x] = (uint16_t)(int32_t)(255.0f * fm_expf(-dx * dx * s1));
            V_.gx[1][x] = (uint16_t)(int32_t)(255.0f * fm_expf(-dx * dx * s2));
            V_.gy[0][x] = (uint16_t)(int32_t)(255.0f * fm_expf(-dy * dy * s1));
            V_.gy[1][x] = (uint16_t)(int32_t)(255.0f * fm_expf(-dy * dy * s2));
            V_.ca[x] = (uint16_t)(int32_t)(255.0f * strong * (0.35f + 0.65f * c) * fm_minf(1.0f, 0.45f + 0.5f * z) / (1.0f + 0.075f * z * z));
            V_.cu[x] = (int32_t)((V_.s + z) * 32.0f * 256.0f);
            if (z < 9.0f && (V_.room == V_STAIR || V_.slope > 0.25f) && (k_ > 0.0f) == (x < 120)) {           /* the door is in the outer wall, once in every turn */
                const float turn_ = (V_.s + z) * (1.0f / 11.0f), at = (turn_ - fm_floorf(turn_)) * 11.0f - 5.5f;
                const uint32_t h_ = (((uint32_t)(int32_t)turn_ * 2654435769u ^ V_.odd) * 1274126177u) >> 25;
                if (fm_fabsf(at) < 0.46f && (int32_t)turn_ % 7 != 6) {          /* (and once in seven there isn't) */
                    V_.door[x] = (uint8_t)(1 + (int32_t)((at + 0.46f) * (253.0f / 0.92f)));
                    V_.kind = h_ & 7u;
                }
            }
        }
        for (y = 0; y < W; y++) {
            const float z = V_.rz[y], c = fm_minf(1.0f, 1.3f * (V_.rk[y] ? V_.e : fm_minf(V_.h, 3.0f)) / fm_maxf(z, 0.2f)), e = (float)V_.rk[y] * (1.0f / 255.0f), edge_ = V_.slope * (1.0f / 0.62f) * fm_clampf(1.35f - 0.16f * z, 0.0f, 1.0f);
            float l = (0.34f + 0.72f * c) / (1.0f + 0.060f * z * z);
            if (V_.rk[y])                            /* a stair: its edge has the light, and further in it is worn, and then dark under the one above */
                l *= 1.0f + edge_ * (e < 0.12f ? 0.55f : e > 0.55f ? -1.35f * (e - 0.55f) : -0.05f);
            V_.ra[y] = (uint16_t)(int32_t)(235.0f * strong * fm_maxf(l, 0.0f));
            V_.ru[y] = (int32_t)((V_.s + z) * 32.0f * 256.0f);
        }
    }
    for (n = 0; n < NMOTE; n++) {                    /* dust */
        float *m = V_.mote[n];
        m[2] -= walked * V_.len * 0.9f;
        m[0] += dt * 0.030f * sine(V_.t * 0.05f + (float)n * 0.37f);
        m[1] += dt * 0.022f * sine(V_.t * 0.04f + (float)n * 0.61f) - dt * 0.004f;
        if (m[2] < 0.35f || fm_fabsf(m[1]) > 1.2f) {
            m[0] = 1.1f * both();
            m[1] = 0.9f * both();
            m[2] = 3.2f + unit();
        }
    }
    for (n = 0; n < 64u; n++) {                      /* a tired yellow in the middle of it, and at its edge hardly a colour */
        const float t = (float)n * (1.0f / 63.0f);
        V_.lut[n] = (uint16_t)swap((uint32_t)(int32_t)((3.0f + 244.0f * t) * (31.0f / 255.0f) + 0.2f) << 11 | (uint32_t)(int32_t)((3.0f + 214.0f * t * (0.94f + 0.06f * t)) * (63.0f / 255.0f) + 0.2f) << 5 | (uint32_t)(int32_t)((5.0f + 168.0f * t * (0.86f + 0.14f * t)) * (31.0f / 255.0f) + 0.2f));
    }
    V_.grain = rnd();
}
static OWN_FN void void_band(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t x, y;
    uint32_t g = V_.grain ^ (uint32_t)y0 * 2654435761u, n;
    for (y = y0; y < y0 + rows; y++) {
        const float zr = V_.rz[y], up_ = V_.up[y];
        const uint32_t ga = V_.gy[0][y], gb = V_.gy[1][y], ra = V_.ra[y];
        const uint8_t *t = V_.tex + (((uint32_t)V_.ru[y] >> 8 & 63u) << 6);
        const int32_t du = (int32_t)(zr * (32.0f * 256.0f / VFOC));
        int32_t u = -120 * du;
        for (x = 0; x < W; x++, u += du) {
            const uint32_t s = (((V_.gx[0][x] * ga >> 8) * 150u + (V_.gx[1][x] * gb >> 8) * 118u) >> 8) + 19u;       /* the torch, there: the most of it in the middle, and a little everywhere */
            uint32_t l;
            g = g * 1664525u + 1013904223u;
            if (zr <= V_.cz[x])
                l = s * ra * (204u + (t[(uint32_t)u >> 8 & 63u] * 3u >> 3)) >> 16;
            else {
                const float z = V_.cz[x];
                const int32_t v = (int32_t)(up_ * z * 32.0f);
                l = s * V_.ca[x] * (204u + (V_.tex[((uint32_t)v & 63u) << 6 | ((uint32_t)V_.cu[x] >> 8 & 63u)] * 3u >> 3)) >> 16;
                if (V_.door[x]) {
                    const float h = up_ * z + V_.e + V_.slope * z, d = (float)(V_.door[x] - 1u) * (1.0f / 253.0f), tall = V_.kind == 3u ? 1.55f : 1.95f;
                    if (h < tall && h > 0.0f) {
                        const float in = fm_minf(fm_minf(d, 1.0f - d) * 0.92f, tall - h);
                        if (in < 0.07f)
                            l = l * 5u >> 2;         /* its frame */
                        else if (V_.kind == 6u || (V_.kind == 1u && d < 0.34f))
                            l = l >> 3;              /* it is open, or a little open, and it is darker in there */
                        else {
                            const float pan = fm_minf(fm_minf(fm_fabsf(d - 0.5f) * 2.0f, 1.0f), 1.0f);
                            l = l * 20u >> 5;
                            if (V_.kind != 5u && (fm_fabsf(pan - 0.55f) < 0.05f || fm_fabsf(h - 0.95f) < 0.03f) && h > 0.25f && h < tall - 0.2f)
                                l = l * 21u >> 5;    /* (panels; not always) */
                            if (V_.kind != 2u && fm_fabsf(h - 0.92f) < 0.035f && fm_fabsf(d - (V_.kind == 4u ? 0.14f : 0.86f)) < 0.045f)
                                l = l * 5u + 14u;    /* a handle, on one side. Or the other. Or none */
                        }
                    }
                }
            }
            l += g >> 30;
            px[x] = V_.lut[(l > 251u ? 63u : l >> 2)];
        }
        px += W;
    }
    px -= rows * W;
    for (n = 0; n < NMOTE; n++) {
        const float *m = V_.mote[n], iz = 1.0f / m[2], sx = 120.0f + VFOC * m[0] * iz * 0.8f, sy = 120.0f - VFOC * m[1] * iz * 0.7f;
        const int32_t ix = (int32_t)sx, iy = (int32_t)sy;
        uint32_t a;
        if (ix < 1 || ix >= W - 1 || iy < y0 || iy >= y0 + rows || V_.cz[ix] < m[2])
            continue;
        a = (uint32_t)(int32_t)((float)(V_.gx[0][ix] * V_.gy[0][iy] >> 8) * K.lit * V_.dim * fm_clampf(1.3f - 0.30f * m[2], 0.0f, 1.0f) * fm_clampf((m[2] - 0.35f) * 2.5f, 0.0f, 1.0f) * (1.0f / 13.0f));
        px[(iy - y0) * W + ix] = (uint16_t)swap(mix565(swap(px[(iy - y0) * W + ix]), 0xEF1Au, a > 20u ? 20u : a));
    }
}
/* is the door to be seen, and where */
static int void_door(float *cx, float *cy)
{
    int32_t x, n = 0, at = 0;
    float z = 0.0f;
    for (x = 0; x < W; x++)
        if (V_.door[x]) {
            n++;
            at += x;
            z = V_.cz[x];
        }
    if (n < 7)
        return 0;
    *cx = (float)at / (float)n;
    *cy = fm_clampf(119.5f - VFOC * ((0.95f - V_.e - V_.slope * z) / z - V_.up[119]), 30.0f, 210.0f);
    return 1;
}
#undef V_
