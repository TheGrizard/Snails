/* SPDX-License-Identifier: MPL-2.0 */
/* BOOK (part of look.c). (The owner's: "a book with pages turning but blank pages and then have an image of one of the other shells and you can zoom into it in auto mode to switch".)
 *
 * An old book lies open under a lamp, and nobody is there. With each breath a page of it turns; now and then several, as if there were a draught; now and then one gets half way up, thinks better of
 * it, and lies down again. There is nothing on them. Then there is something under one: it shows through; the page lifts, and it is a small print of somewhere else (plates.h). Where PICTURE is
 * AUTO that is where we are going, and we go in. What we came from is a print here too, and gets turned over like the rest. On some, if one looks along the paper, a shell has been pressed into it.
 *
 * The book that lies still is drawn once (into fb, a byte a dot: the table, the cover, the paper each have some of the 256); the leaves are drawn over it as they go (leaf.h). */
#define B_ M.book
#define BL 106.0f                                    /* a page: so wide, */
#define BH 88.0f                                     /* half as high as that */
#define BY_ 118.0f                                   /* its middle */
#define PLX 175.0f                                   /* a print's middle, and half how large it is */
#define PLY 112.0f
#define PLH 38.0f
static void book_paint(void)
{
    int32_t x, y;
    for (y = 0; y < W; y++)
        for (x = 0; x < W; x++) {
            const float dx = (float)x + 0.5f - 120.0f, ax = fm_fabsf(dx), fy = (float)y + 0.5f - BY_, ay = fm_fabsf(fy), g = (float)speck((uint32_t)x, (uint32_t)y) * (1.0f / 15.0f) - 0.5f;
            const float lx = ((float)x - 84.0f) * (1.0f / 240.0f), ly = ((float)y - 62.0f) * (1.0f / 240.0f), pool = 1.0f - 0.62f * (lx * lx + ly * ly);
            const float top = BH - page_dip(ax);
            float v;
            uint32_t base, wide;
            if (ax < BL && ay < top) {
                v = page_tone(ax, dx < 0.0f) + lamp_on((float)x, (float)y, fm_minf(BL - ax, top - ay)) + 0.022f * g + 0.03f * (anoise((float)x * 0.021f + 3.0f, (float)y * 0.021f, 79u) - 0.5f);
                if (ax < 0.8f)
                    v -= 0.25f;
                base = 128u;
                wide = 127u;
            } else if (ax < BL + 6.0f && fy > -top + 0.5f * fm_maxf(0.0f, ax - BL) && fy < top + 5.0f - 0.4f * fm_maxf(0.0f, ax - BL)) {              /* the rest of the pages, under these */
                const int32_t k = ax < BL ? (int32_t)(fy - top) : (int32_t)(ax - BL);
                v = (k & 1 ? 0.62f : 0.44f) - 0.035f * (float)k + 0.05f * g - (dx < 0.0f ? 0.06f : 0.0f);
                base = 128u;
                wide = 127u;
            } else if (ax < BL + 11.0f && ay < BH + 8.0f && !(ax > BL + 9.0f && ay > BH + 6.0f)) {
                const float in = fm_minf(BL + 11.0f - ax, BH + 8.0f - ay);
                v = 0.46f + 0.20f * g + (in < 1.5f ? 0.28f : in > 5.0f ? -0.22f : 0.0f) - (ax < 5.0f ? 0.18f : 0.0f);
                v *= pool;
                base = 96u;
                wide = 31u;
            } else {                                 /* a table; it is dark there */
                const float gx = fm_maxf(0.0f, fm_fabsf(dx - 5.0f) - (BL + 9.0f)), gy = fm_maxf(0.0f, fm_fabsf(fy - 6.0f) - (BH + 6.0f)), near_ = fm_clampf(fm_sqrtf(gx * gx + gy * gy) * (1.0f / 15.0f), 0.0f, 1.0f);
                const float a = anoise((float)x * 0.013f, (float)y * 0.17f, 77u), b = anoise((float)x * 0.05f + 9.0f, (float)y * 0.7f, 78u);
                v = (0.42f + 0.34f * a + 0.16f * b + 0.10f * g - (y % 60 == 7 ? 0.25f : 0.0f)) * (0.25f + 0.75f * near_) * (1.35f * pool - 0.25f);
                base = 0u;
                wide = 95u;
            }
            fb[y * W + x] = (uint8_t)(base + (uint32_t)(int32_t)(fm_clampf(v, 0.0f, 1.0f) * (float)wide));
        }
    for (y = 0; y < 64; y++)                         /* and what is pressed into some of the pages: only its light side and its dark one */
        for (x = 0; x < 64; x++) {
            float h[2];
            int32_t k;
            for (k = 0; k < 2; k++) {
                const float px = ((float)x - 31.5f + (k ? 0.9f : -0.9f)) * (1.0f / 30.0f), py = ((float)y - 31.5f + (k ? 0.9f : -0.9f)) * (1.0f / 30.0f), r = fm_sqrtf(px * px + py * py) + 1e-4f;
                const float th = rush_round(fm_fabsf(px), fm_fabsf(py)), a = px >= 0.0f ? (py >= 0.0f ? th : 1.0f - th) : (py >= 0.0f ? 0.5f - th : 0.5f + th), rim = 0.62f + 0.34f * a;
                float n = fm_logf(r / rim) * (1.0f / 0.62f) - a + 9.0f;
                n -= fm_floorf(n);
                h[k] = r < rim ? 4.0f * n * (1.0f - n) * fm_minf(1.0f, r * 5.0f) : 0.0f;
            }
            B_.pressed[y][x] = (int8_t)(int32_t)(fm_clampf(h[1] - h[0], -1.0f, 1.0f) * 26.0f);
        }
}
static void book_born(void)
{
    uint32_t i;
    for (i = 0; i < NLEAF; i++)
        B_.leaf[i].on = 0u;
    B_.right = still.ok && still.world != W_BOOK ? P_STILL : P_BLANK;             /* (what we came from) */
    B_.behind = P_BLANK;
    B_.through = 0.0f;
    B_.zoom = 1.0f;
    B_.want = B_.fast = B_.due = B_.shown = 0u;
    B_.since = B_.rest = 0.0f;
    B_.turns = 0u;
    B_.till = 4u + (rnd() >> 9) % 4u;
    B_.warm = 0.55f + 0.45f * both();
    B_.hue = (rnd() >> 9) % 5u;
    B_.up = 0u;
    B_.was = K.tide;
    B_.gap = 0.0f;
    book_paint();
}
static void book_plate(uint32_t w)                   /* the next page is to have that on it */
{
    B_.plate = w < NPLATE ? w : 0u;
    if (B_.behind == P_PLATE)
        B_.behind = P_BLANK;
}
static int book_busy(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NLEAF; i++)
        n += B_.leaf[i].on != 0u;
    return (int)n;
}
/* a page goes: 1 over, 2 only half way and back again, 3 the other way: one that had been turned comes back */
static void book_turn(uint32_t how, float secs)
{
    uint32_t i;
    for (i = 0; i < NLEAF && B_.leaf[i].on; i++)
        ;
    if (i == NLEAF)
        return;
    B_.leaf[i].on = how;
    B_.leaf[i].t = 0.0f;
    B_.leaf[i].len = secs;
    B_.leaf[i].p = how == 3u ? 1.0f : 0.0f;
    B_.leaf[i].nth = B_.turns++;
    B_.leaf[i].faint = 0u;
    B_.leaf[i].front = how == 3u ? P_BLANK : B_.right;
    if (how == 1u) {
        B_.right = P_BLANK;
        if (B_.through > 0.0f || (B_.want && B_.fast && B_.plate == B_.want - 1u && B_.leaf[i].front != P_PLATE)) {
            B_.leaf[i].faint = B_.through > 0.0f && B_.leaf[i].front == P_BLANK;
            B_.right = P_PLATE;
            B_.shown = 1u;
            B_.rest = 0.0f;
        } else if (B_.till == 2u)
            B_.right = P_SHELL;
        B_.through = 0.0f;
        B_.till = B_.till ? B_.till - 1u : 0u;
    } else if (how == 2u)
        B_.right = P_BLANK;
    else
        B_.behind = P_BLANK;
    snail_leaf(how, secs);
    B_.since = 0.0f;
}
static int book_ready(void) { return B_.right == P_PLATE && !book_busy() && B_.rest > (B_.fast ? 0.35f : 1.5f); }
static void book_want(uint32_t w, uint32_t fast)     /* AUTO: this is where we are to go */
{
    B_.want = w + 1u;
    B_.fast = fast;
}
static OWN_FN void book(const view_t *v, float dt)
{
    const float pace = fm_clampf(v->pace, 0.7f, 1.5f);
    uint32_t i;
    int out = 0;
    if (K.tide > B_.was + 1e-4f && K.tide > 0.5f)
        B_.up = 1u;
    if (B_.up && K.tide < B_.was - 1e-4f) {          /* (as we begin to breathe out) */
        B_.up = 0u;
        out = 1;
    }
    B_.was = K.tide;
    B_.since += dt * pace;
    B_.warm += dt * 0.0013f;
    if (B_.right == P_PLATE && !book_busy())
        B_.rest += dt;
    for (i = 0; i < NLEAF; i++) {
        float x;
        if (!B_.leaf[i].on)
            continue;
        B_.leaf[i].t += dt;
        x = B_.leaf[i].t / B_.leaf[i].len;
        if (B_.leaf[i].on == 1u)
            B_.leaf[i].p = 0.35f * fm_minf(x, 1.0f) + 0.65f * soft_(x);
        else if (B_.leaf[i].on == 3u)
            B_.leaf[i].p = 1.0f - (0.35f * fm_minf(x, 1.0f) + 0.65f * soft_(x));
        else                                         /* up; it hangs there, and trembles a little; and down */
            B_.leaf[i].p = (0.33f + 0.012f * sine(B_.leaf[i].t * 1.1f) * soft_(x * 2.0f)) * soft_(x * 2.6f) * (1.0f - soft_(x * 2.9f - 1.9f));
        if (x >= 1.0f) {
            if (B_.leaf[i].on == 1u)
                B_.behind = (uint8_t)B_.leaf[i].front;
            else
                B_.right = (uint8_t)B_.leaf[i].front;
            B_.leaf[i].on = 0u;
        }
    }
    if (F.hold || F.phase == F_DIVE)
        return;
    if (B_.due) {                                    /* (several, one after another) */
        B_.gap -= dt * pace;
        if (B_.gap <= 0.0f) {
            B_.due--;
            B_.gap = span_(0.45f, 0.75f);
            book_turn(1u, span_(1.9f, 2.4f));
        }
        return;
    }
    if (B_.want) {                                   /* we are to go: it shows through; and then the page lifts */
        if (B_.right == P_PLATE && B_.shown && B_.plate == B_.want - 1u)
            return;
        if (book_busy())
            return;
        if (B_.right == P_PLATE) {
            book_turn(1u, B_.fast ? 1.0f : 2.4f);
            return;
        }
        book_plate(B_.want - 1u);
        if (B_.fast) {
            book_turn(1u, 1.15f);
            return;
        }
        B_.through += dt * 0.55f;
        if (B_.through >= 1.0f)
            book_turn(1u, span_(2.6f, 3.0f) / pace);
        return;
    }
    if (B_.right == P_PLATE && B_.rest < 9.0f)
        return;                                      /* (it may be looked at) */
    if (!B_.till && B_.right != P_PLATE && !book_busy()) {        /* something under this one */
        if (B_.through <= 0.0f) {
            uint32_t w;
            do
                w = (rnd() >> 9) % NPLATE;
            while (w == B_.plate);
            book_plate(w);
        }
        B_.through = fm_minf(1.0f, B_.through + dt * 0.25f);
        if (B_.through < 1.0f)
            return;
        if (out || B_.since > 12.0f) {
            B_.till = 5u + (rnd() >> 9) % 5u;
            book_turn(1u, span_(2.8f, 3.4f) / pace);
        }
        return;
    }
    if ((out && B_.since > 2.2f) || B_.since > 11.0f) {
        const float q = unit();
        if (B_.right == P_BLANK && B_.turns > 2u && q < 0.13f)
            book_turn(2u, span_(4.4f, 5.6f));
        else if (B_.right == P_BLANK && B_.turns > 3u && q < 0.13f + 0.30f * fm_clampf(F.p - 0.15f, 0.0f, 0.6f))          /* (it isn't us who is reading) */
            book_turn(3u, span_(3.2f, 4.0f));
        else if (q > 0.86f && B_.turns > 1u && B_.till > 4u && B_.right != P_PLATE) {
            B_.due = 2u + (rnd() >> 9) % 2u;
            B_.gap = 0.0f;
        } else
            book_turn(1u, span_(2.7f, 3.5f) / pace);
    }
}
static void book_ink(void)                           /* the 256: a table, a cover, paper */
{
    static const float COVER[5][3] = {{0.52f, 0.12f, 0.10f}, {0.10f, 0.32f, 0.27f}, {0.16f, 0.20f, 0.46f}, {0.42f, 0.27f, 0.10f}, {0.34f, 0.12f, 0.36f}};
    const float lit = K.lit * (0.95f + 0.05f * K.tide), warm = 0.5f + 0.5f * sine(B_.warm) * 0.8f + 0.1f, *c = COVER[B_.hue];
    uint32_t i;
    paper_on(warm, lit);
    for (i = 0; i < 128u; i++) {
        const float t = i < 96u ? (float)i * (1.0f / 95.0f) : (float)(i - 96u) * (1.0f / 31.0f);
        B_.lut[i] = (uint16_t)swap(i < 96u ? rgb_((0.02f + (0.20f + 0.12f * warm) * t) * lit, (0.02f + 0.20f * t) * lit, (0.035f + (0.27f - 0.12f * warm) * t) * lit) : rgb_((0.03f + c[0] * t) * lit, (0.02f + c[1] * t) * lit, (0.03f + c[2] * t) * lit));
    }
    for (; i < 256u; i++)
        B_.lut[i] = (uint16_t)swap(mix565(F.paper[(i - 128u) >> 1], F.paper[i == 255u ? 63u : (i - 127u) >> 1], 16u));
}
static OWN_FN void book_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const float z = B_.zoom, iz = 1.0f / z, mx = z > 1.001f ? F.sx : PLX, my = z > 1.001f ? F.sy : PLY;
    int32_t x, y, i, n;
    leaf_t l;
    if (z > 1.001f) {                                /* going in */
        for (y = 0; y < rows; y++) {
            const float fy = fm_clampf(((float)(y0 + y) + 0.5f - my) * iz + PLY - 0.5f, 0.0f, 238.9f);
            const int32_t iy = (int32_t)fy, du = (int32_t)(iz * 65536.0f);
            const uint32_t f = (uint32_t)(int32_t)((fy - (float)iy) * 32.0f);
            const uint8_t *a = fb + iy * W;
            int32_t u = (int32_t)(((0.5f - mx) * iz + PLX - 0.5f) * 65536.0f);
            for (x = 0; x < W; x++, u += du) {
                const int32_t k = clamp_(u >> 16, 0, W - 2);
                const uint32_t g = (uint32_t)(u >> 11) & 31u;
                px[y * W + x] = (uint16_t)swap(mix565(mix565(swap(B_.lut[a[k]]), swap(B_.lut[a[k + 1]]), g), mix565(swap(B_.lut[a[k + W]]), swap(B_.lut[a[k + W + 1]]), g), f));
            }
        }
    } else {
        const uint8_t *p = fb + y0 * W;
        for (i = 0; i < rows * W; i += 4, p += 4, px += 4) {
            px[0] = B_.lut[p[0]];
            px[1] = B_.lut[p[1]];
            px[2] = B_.lut[p[2]];
            px[3] = B_.lut[p[3]];
        }
        px -= rows * W;
        for (n = 0; n < 2; n++) {                    /* what is on the page on the right; and what shows through, on either */
            const uint32_t here = n ? B_.right : B_.behind == P_SHELL ? (uint32_t)P_BLANK : B_.behind, see = n ? B_.right == P_BLANK && B_.through > 0.0f : here != P_BLANK, kind = n && see ? (uint32_t)P_PLATE : here;
            const int32_t left = (int32_t)(n ? PLX - PLH : 240.0f - PLX - PLH), top = (int32_t)(PLY - PLH), a = top > y0 ? top : y0, b = top + 76 < y0 + rows ? top + 76 : y0 + rows;
            const uint32_t much = n ? (uint32_t)(int32_t)(3.99f * soft_(B_.through)) : 2u;
            if (kind == P_BLANK || (kind == P_STILL && (!still.ok || still.cap)) || (see && !much))
                continue;
            for (y = a; y < b; y++) {
                uint16_t *o = px + (y - y0) * W + left;
                const uint8_t *q = fb + y * W + left;
                const float v_ = ((float)(y - top) + 0.5f) * (1.0f / 76.0f);
                if (kind == P_SHELL) {
                    for (x = 0; x < 64; x++)
                        if (y - top >= 6 && y - top < 70)
                            o[x + 6] = B_.lut[clamp_((int32_t)q[x + 6] + B_.pressed[y - top - 6][x], 128, 255)];
                    continue;
                }
                for (x = 0; x < 76; x++) {
                    const uint32_t c = print_dot(kind, ((float)(n && !see ? x : see && n ? x : 75 - x) + 0.5f) * (1.0f / 76.0f), v_);
                    o[x] = (uint16_t)swap(see ? mix565(swap(o[x]), c, much) : mix565(0u, mix565(0u, c, (uint32_t)clamp_(((int32_t)q[x] - 128) * 37 / 127, 5, 32)), (uint32_t)(int32_t)(32.0f * fm_minf(1.0f, K.lit))));
                }
            }
        }
    }
    if (z > 1.001f)
        return;
    l.hx = 120.0f;
    l.cy = BY_;
    l.len = BL;
    l.tall = BH;
    l.u0 = (PLX - PLH - 120.0f) / BL;
    l.v0 = (PLY - PLH - BY_ + BH) / (2.0f * BH);
    l.iu = BL / (2.0f * PLH);
    l.iv = BH / PLH;
    l.plain = 0;
    for (n = 0; n < 2; n++)                          /* those still on the right, the last to lift first; then those that are over, the first first */
        for (i = 0; i < (int32_t)NLEAF; i++) {
            int32_t k, best = -1;
            for (k = 0; k < (int32_t)NLEAF; k++) {
                const int32_t over = B_.leaf[k].p >= 0.5f;
                uint32_t rank = 0u;
                int32_t j;
                if (!B_.leaf[k].on || over != n)
                    continue;
                for (j = 0; j < (int32_t)NLEAF; j++)
                    if (j != k && B_.leaf[j].on && (B_.leaf[j].p >= 0.5f) == n && (n ? B_.leaf[j].p > B_.leaf[k].p || (B_.leaf[j].p == B_.leaf[k].p && j < k) : B_.leaf[j].p < B_.leaf[k].p || (B_.leaf[j].p == B_.leaf[k].p && j < k)))
                        rank++;
                if (rank == (uint32_t)i)
                    best = k;
            }
            if (best < 0)
                break;
            l.p = B_.leaf[best].p;
            l.front = B_.leaf[best].front == P_SHELL || (B_.leaf[best].front == P_STILL && (!still.ok || still.cap)) ? (uint32_t)P_BLANK : B_.leaf[best].front;
            l.faint = 0u;
            if (B_.leaf[best].faint && l.p < 0.16f) {
                l.faint = (uint32_t)(int32_t)(3.99f * (1.0f - l.p * 6.25f));
                l.front = l.faint ? (uint32_t)P_PLATE : (uint32_t)P_BLANK;
            }
            leaf_over(px, y0, rows, &l);
        }
}
#undef B_
