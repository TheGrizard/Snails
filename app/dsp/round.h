/* SPDX-License-Identifier: MPL-2.0 */
/* What stands about in MANSION (part of look.c). (It was made of boxes, as the empty office's chairs are; the owner's: "looks a bit too Minecraft".) So it is turned, stuffed and beaten now: every
 * piece is a ball, or two balls and what is stretched over them, thick at the one end and thin at the other: a thigh, an antler, the arm of a chair. Each is lit where it faces the light, dot by
 * dot, and its edge is as soft as a dot is. No boxes but what a joiner made as one */
enum { R_STEEL, R_DARK, R_FUR, R_OAK, R_BONE, R_BRASS, R_LEATHER, R_FOX, R_CREAM, R_PLUME, NROUND_OF };
typedef struct { int8_t x0, y0, h0; uint8_t r0; int8_t x1, y1, h1; uint8_t r1; uint8_t of, flat; } round_t;       /* half hundredths of a block for the thicknesses, hundredths for the rest; y is the way it faces */
#define PAIR(x0, y0, h0, r0, x1, y1, h1, r1, of) {x0, y0, h0, r0, x1, y1, h1, r1, of, 0}, {-(x0), y0, h0, r0, -(x1), y1, h1, r1, of, 0}
#define ONE(x0, y0, h0, r0, x1, y1, h1, r1, of) {x0, y0, h0, r0, x1, y1, h1, r1, of, 0}
#define DISC(x0, y0, h0, r0, of) {x0, y0, h0, r0, x0, y0, h0, r0, of, 1}
static const round_t ARMOUR[] = {
    PAIR(4, 1, -44, 6, 5, 7, -45, 5, R_STEEL), PAIR(4, 0, -42, 5, 5, 0, -28, 7, R_STEEL), PAIR(5, 1, -27, 9, 5, 1, -26, 9, R_STEEL), PAIR(5, 0, -25, 8, 4, 0, -13, 11, R_STEEL),
    ONE(-3, 0, -11, 13, 3, 0, -11, 13, R_STEEL), ONE(-1, 1, -6, 13, 1, 1, 8, 18, R_STEEL), ONE(-7, 0, 12, 10, 7, 0, 12, 10, R_STEEL), PAIR(12, 0, 12, 10, 12, 0, 10, 10, R_STEEL),
    PAIR(13, 0, 8, 6, 14, 1, -2, 6, R_STEEL), ONE(-14, 1, -2, 6, -11, 7, -9, 5, R_STEEL), ONE(14, 1, -2, 6, 13, 7, 2, 5, R_STEEL), ONE(-10, 8, -10, 7, -9, 9, -11, 6, R_STEEL), ONE(13, 8, 3, 7, 13, 8, 2, 7, R_STEEL),
    ONE(14, 9, -46, 2, 14, 9, 43, 2, R_OAK), ONE(14, 9, 34, 3, 20, 11, 37, 5, R_STEEL), ONE(14, 9, 43, 3, 14, 9, 49, 1, R_STEEL),
    ONE(0, 0, 14, 7, 0, 0, 18, 7, R_STEEL), ONE(0, 0, 21, 11, 0, 0, 26, 11, R_STEEL), ONE(0, 3, 20, 7, 0, 6, 21, 3, R_STEEL), ONE(-4, 5, 24, 2, 4, 5, 24, 2, R_DARK), ONE(0, 0, 32, 3, 0, -8, 27, 6, R_PLUME), ONE(0, -8, 27, 6, 0, -10, 19, 4, R_PLUME),
};
static const round_t STAG[] = {
    ONE(0, -26, 3, 10, 0, -26, 16, 17, R_OAK), ONE(0, -23, 7, 15, 0, -14, 15, 12, R_FUR), ONE(0, -14, 16, 10, 0, -4, 10, 6, R_FUR), ONE(0, -4, 10, 5, 0, -2, 9, 4, R_DARK),
    PAIR(4, -14, 20, 2, 10, -15, 23, 4, R_FUR), PAIR(4, -9, 16, 2, 4, -9, 16, 2, R_DARK),
    PAIR(3, -14, 21, 3, 8, -17, 29, 2, R_BONE), PAIR(8, -17, 29, 2, 9, -13, 39, 1, R_BONE), PAIR(5, -15, 24, 2, 5, -9, 31, 1, R_BONE), PAIR(8, -17, 29, 2, 15, -14, 34, 1, R_BONE), PAIR(9, -15, 34, 2, 14, -11, 41, 1, R_BONE),
};
static const round_t CLOCK_[] = {
    ONE(-8, 0, 29, 10, 8, 0, 29, 10, R_OAK), PAIR(9, 0, 36, 3, 9, 0, 37, 3, R_BRASS), ONE(0, 0, 36, 3, 0, 0, 40, 2, R_BRASS), PAIR(10, 6, 9, 3, 10, 6, 28, 3, R_OAK),
    DISC(0, 8, 19, 16, R_BRASS), DISC(0, 8, 19, 14, R_CREAM), ONE(0, 8, 19, 1, 0, 8, 24, 1, R_DARK), ONE(0, 8, 19, 1, 4, 8, 20, 1, R_DARK), DISC(0, 6, -16, 7, R_BRASS), ONE(0, 6, 2, 1, 0, 6, -14, 1, R_BRASS),
    PAIR(9, 5, -48, 5, 9, 5, -47, 5, R_OAK),
};
static const round_t BEAR[] = {
    PAIR(6, 5, -45, 7, 6, 10, -46, 6, R_FUR), PAIR(5, 0, -42, 10, 6, 1, -26, 14, R_FUR), ONE(0, 0, -20, 22, 0, 0, -4, 21, R_FUR), ONE(0, 0, -4, 21, 0, 0, 9, 17, R_FUR),
    PAIR(10, 1, 6, 9, 14, 8, -2, 7, R_FUR), PAIR(14, 8, -2, 7, 11, 15, 6, 6, R_FUR), PAIR(11, 15, 6, 6, 11, 17, 8, 5, R_FUR), PAIR(10, 18, 10, 1, 10, 20, 9, 1, R_BONE), PAIR(12, 18, 10, 1, 12, 20, 9, 1, R_BONE),
    ONE(0, 1, 19, 14, 0, 2, 20, 14, R_FUR), PAIR(6, 0, 26, 5, 6, 0, 26, 5, R_FUR), ONE(0, 6, 17, 8, 0, 12, 16, 5, R_FUR), ONE(0, 14, 17, 3, 0, 14, 17, 3, R_DARK), PAIR(3, 7, 21, 2, 3, 7, 21, 2, R_DARK), ONE(0, 9, 13, 3, 0, 11, 13, 2, R_DARK),
};
static const round_t CHAIR[] = {
    PAIR(10, -10, -34, 4, 10, -13, -49, 2, R_OAK), PAIR(6, -10, -20, 11, 5, -12, 14, 11, R_LEATHER), ONE(0, -10, -20, 12, 0, -12, 17, 12, R_LEATHER), PAIR(9, -7, -4, 7, 9, -9, 11, 7, R_LEATHER),
    ONE(-7, 0, -31, 10, 7, 0, -31, 10, R_LEATHER), ONE(-6, 2, -23, 10, 6, 2, -23, 10, R_LEATHER), ONE(-6, 7, -23, 9, 6, 7, -23, 9, R_LEATHER), PAIR(12, -8, -15, 7, 12, 9, -16, 8, R_LEATHER), PAIR(12, 10, -17, 7, 12, 9, -32, 6, R_LEATHER),
    PAIR(12, 13, -16, 2, 12, 13, -16, 2, R_BRASS), PAIR(10, 9, -36, 4, 11, 11, -49, 2, R_OAK), PAIR(3, -5, 4, 1, 3, -5, 4, 1, R_DARK), ONE(0, -5, -3, 1, 0, -5, -3, 1, R_DARK),
};
static const round_t FOX[] = {
    PAIR(3, -11, -15, 4, 3, -11, -27, 2, R_DARK), ONE(0, -12, -13, 10, 0, -1, -12, 9, R_FOX), ONE(0, -1, -12, 9, 0, 7, -10, 10, R_FOX), PAIR(3, 7, -15, 4, 3, 8, -27, 2, R_DARK), ONE(0, 10, -11, 7, 0, 9, -8, 6, R_CREAM),
    ONE(0, -15, -13, 4, 0, -21, -20, 8, R_FOX), ONE(0, -21, -20, 8, 0, -22, -26, 4, R_CREAM), ONE(0, 9, -6, 8, 0, 12, -1, 9, R_FOX), ONE(0, 14, -2, 6, 0, 21, -4, 2, R_FOX), ONE(0, 22, -4, 2, 0, 22, -4, 2, R_DARK),
    PAIR(4, 11, 2, 4, 5, 10, 8, 1, R_FOX), PAIR(3, 16, 0, 1, 3, 16, 0, 1, R_DARK), ONE(0, 15, -4, 4, 0, 19, -5, 2, R_CREAM),
};
#undef PAIR
#undef ONE
#undef DISC
static const struct { const round_t *p; uint32_t n; } ROUND[8] = {
#define OF_(a_) {a_, sizeof a_ / sizeof a_[0]}
    OF_(ARMOUR), OF_(STAG), OF_(CLOCK_), OF_(BEAR), OF_(CHAIR), OF_(ARMOUR), OF_(STAG), OF_(FOX),
#undef OF_
};
static OWN_FN void round_draw(uint16_t *px, int32_t y0, int32_t rows, const odd_t *t, const uint16_t *flat)
{
    /* what each is made of: its colour; how much light it has where it faces away; how much more where it faces the light; and how it shines */
    static const uint8_t OF[NROUND_OF][6] = {{205, 212, 225, 44, 150, 235}, {34, 28, 26, 90, 120, 200}, {150, 98, 58, 62, 200, 0}, {158, 100, 60, 60, 190, 50}, {236, 214, 170, 80, 190, 30}, {240, 190, 96, 56, 160, 220}, {176, 46, 38, 56, 190, 70}, {236, 124, 52, 66, 200, 0}, {250, 236, 206, 90, 180, 0}, {200, 34, 38, 60, 200, 0}};
    const round_t *p = ROUND[t->kind & 7u].p;
    const uint32_t n = ROUND[t->kind & 7u].n;
    const float dx = round_(t->x - K.mx), dy = round_(t->y - K.my);
    const int32_t top = most16(t->rgb);
    float z_[32], fx, fy, l;
    uint8_t order[32];
    uint32_t i, j, m = 0u;
    if ((t->kind & 7u) == 1u || (t->kind & 7u) == 6u) {          /* (what hangs on the wall looks straight out from it; the clock too) */
        fx = t->turn & 1u ? -1.0f : 1.0f;
        fy = 0.0f;
    } else if ((t->kind & 7u) == 2u) {
        fx = 0.0f;
        fy = t->turn & 2u ? -1.0f : 1.0f;
    } else {                                         /* into the room, from its corner; nobody quite straight */
        fx = t->turn & 1u ? -1.0f : 1.0f;
        fy = (t->turn & 2u ? -1.0f : 1.0f) * (0.75f + 0.5f * t->hue);
    }
    l = 1.0f / fm_sqrtf(fx * fx + fy * fy);
    fx *= l;
    fy *= l;
    for (i = 0; i < n && i < 32u; i++) {             /* the furthest first */
        const float x = 0.005f * (float)(p[i].x0 + p[i].x1), y = 0.005f * (float)(p[i].y0 + p[i].y1), wx = dx + fy * x + fx * y, wy = dy - fx * x + fy * y;
        const float z = wx * K.cs + wy * K.sn - 0.002f * (float)(p[i].r0 > p[i].r1 ? p[i].r0 : p[i].r1) - (p[i].flat ? 0.0004f * (float)i : 0.0f);
        z_[i] = z;
        for (j = m++; j && z_[order[j - 1u]] < z; j--)
            order[j] = order[j - 1u];
        order[j] = (uint8_t)i;
    }
    for (j = 0; j < m; j++) {
        const round_t *q = &p[order[j]];
        float s[2][3], ir[2], bax, bay, il, squash = 1.0f, fade, xa, xb, ya, yb, near_ = 9.0f;
        uint16_t shade_[17];
        int32_t x, y, ia, ib, ja, jb, st, c;
        for (i = 0; i < 2u; i++) {
            const float x_ = 0.01f * (float)(i ? q->x1 : q->x0), y_ = 0.01f * (float)(i ? q->y1 : q->y0), h = 0.01f * (float)(i ? q->h1 : q->h0), wx = dx + fy * x_ + fx * y_, wy = dy - fx * x_ + fy * y_, z = wx * K.cs + wy * K.sn, w = K.foc / fm_maxf(z, 0.10f);
            near_ = fm_minf(near_, z);
            s[i][0] = 120.0f + (wy * K.cs - wx * K.sn) * w;
            s[i][1] = 120.0f - h * w;
            s[i][2] = fm_maxf(0.005f * (float)(i ? q->r1 : q->r0) * w, 0.30f);
            ir[i] = 1.0f / s[i][2];
        }
        if (near_ < 0.12f)
            continue;
        fade = fm_minf(1.0f, (near_ - 0.12f) * 3.2f);                    /* (right up against us it goes, not all at once) */
        if (q->flat) {                               /* a dial: seen from the side it is thin, and from behind not at all */
            const float wx = dx + 0.01f * (float)q->y0 * fx, wy = dy + 0.01f * (float)q->y0 * fy, a = -(wx * fx + wy * fy) / fm_sqrtf(wx * wx + wy * wy + 1e-4f);
            if (a < 0.12f)
                continue;
            squash = 1.0f / a;
        } else if ((t->kind & 7u) == 2u && q->y0 >= 5 && -(dx * fx + dy * fy) < 0.10f)
            continue;                                /* (and what is on it) */
        xa = fm_minf(s[0][0] - s[0][2], s[1][0] - s[1][2]) - 1.0f;
        xb = fm_maxf(s[0][0] + s[0][2], s[1][0] + s[1][2]) + 1.0f;
        ya = fm_minf(s[0][1] - s[0][2], s[1][1] - s[1][2]) - 1.0f;
        yb = fm_maxf(s[0][1] + s[0][2], s[1][1] + s[1][2]) + 1.0f;
        if (xb < 0.0f || xa > WF || yb < (float)y0 || ya > (float)(y0 + rows))
            continue;
        ia = (int32_t)fm_clampf(xa, 0.0f, WF);
        ib = (int32_t)fm_clampf(xb + 1.0f, 0.0f, WF);
        ja = (int32_t)fm_clampf(ya, (float)y0, (float)(y0 + rows));
        jb = (int32_t)fm_clampf(yb + 1.0f, (float)y0, (float)(y0 + rows));
        st = s[0][2] > 13.0f || s[1][2] > 13.0f ? 2 : 1;                 /* (large: every other dot across, and what is between is between) */
        {                                            /* its colours, from the dark side of it to where it shines, in this light */
            const uint8_t *o = OF[q->of];
            const int32_t mid = clamp_((int32_t)(0.5f * (s[0][0] + s[1][0])), 0, W - 1), my = clamp_((int32_t)(0.5f * (s[0][1] + s[1][1])), 0, W - 1), up_ = my >= 120 ? my - 120 : 119 - my;
            const int16_t *g = M.maze.air[up_ >> 3][mid >> 3];
            for (i = 0; i <= 16u; i++) {
                const int32_t hi = i > 12u ? (int32_t)(i - 12u) * (int32_t)o[5] >> 2 : 0;
                int32_t v = o[3] + ((int32_t)i * o[4] >> 4), c3[3];
                if (q->flat)
                    v = 200;
                v = v * flat[top >> 4] >> 8;
                for (c = 0; c < 3; c++) {
                    c3[c] = ((t->rgb[c] * v >> 8) * (o[c] + ((255 - o[c]) * hi >> 9) + (hi >> 1)) + g[c] * 110) * (GAIN / 4) / 64 - BLACK;
                    c3[c] = c3[c] < 0 ? 0 : c3[c];
                }
                c3[0] = c3[0] >> 15 > 31 ? 31 : c3[0] >> 15;
                c3[1] = c3[1] >> 14 > 63 ? 63 : c3[1] >> 14;
                c3[2] = c3[2] >> 15 > 31 ? 31 : c3[2] >> 15;
                shade_[i] = (uint16_t)(c3[0] << 11 | c3[1] << 5 | c3[2]);
            }
        }
        bax = (s[1][0] - s[0][0]) * squash;
        bay = s[1][1] - s[0][1];
        il = 1.0f / (bax * bax + bay * bay + 0.01f);
        for (y = ja; y < jb; y++) {
            const float py = (float)y + 0.5f - s[0][1];
            uint16_t *o = px + (y - y0) * W;
            for (x = ia; x < ib; x += st) {
                const float px_ = ((float)x + 0.5f * (float)st - s[0][0]) * squash, h = fm_clampf((px_ * bax + py * bay) * il, 0.0f, 1.0f), r_ = ir[0] + (ir[1] - ir[0]) * h, r = s[0][2] + (s[1][2] - s[0][2]) * h, nx = (px_ - h * bax) * r_, ny = (py - h * bay) * r_, e = 1.0f - nx * nx - ny * ny, in = 0.5f + 0.5f * r * e;
                float v;
                uint32_t a, k, w;
                if (in <= 0.03f || M.maze.z[x] < near_)
                    continue;
                if (M.maze.col[x].doors && over(x, y, near_))
                    continue;
                v = (0.62f * fm_maxf(e, 0.0f) * (1.4f - 0.4f * e) - 0.40f * nx - 0.68f * ny) * 9.5f + 6.5f;            /* (the light: from over our left shoulder) */
                v = fm_clampf(v, 0.0f, 15.99f);
                k = (uint32_t)(int32_t)v;
                w = mix565(shade_[k], shade_[k + 1u], (uint32_t)(int32_t)((v - (float)k) * 32.0f));
                a = (uint32_t)(int32_t)(32.0f * t->lit * fade * fm_minf(1.0f, in));
                o[x] = (uint16_t)(a > 31u ? w : mix565(o[x], w, a));
                if (st == 2 && x + 1 < W)
                    o[x + 1] = (uint16_t)(a > 31u ? w : mix565(o[x + 1], w, a));
            }
        }
    }
}
