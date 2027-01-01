/* SPDX-License-Identifier: MPL-2.0 */
/* What runs through all the pictures (part of look.c). (The owner's: "I want an overriding narrative running through all visuals, the shadow entity lurking, the spiral shell to infinity ...
 * micro changes ... The entity follows you and you try to escape"; "an experimental mode where they blend and overlap ... like a non linear film"; "you could see the triangle picture on the wall
 * of the maze or turn a corner and you're in the wood"; "the shell needs to be subtle though".)
 *
 *   THE STILL   there is memory for one picture at a time. But of the one that is left, a small one is kept: 80 dots square, sixteen colours, its own. Laid over the next at the
 *               screen's size it is a ghost of it, out of focus, that melts; hung on a wall of the maze, or on a screen in one of the rooms that are watched, it is a picture
 *   THE FILM    (PICTURE: AUTO) one picture after another, never in any order: long looks, and short ones at something else and back again. A cut is a melting: into the still, and out of it into
 *               the next. Where two of them have something in common that is where it is made: round a corner of the maze is the wood.
 *               (The corner was once an edge that went by: "not good it was like a screen wipe". So from MAZE to MANSION there is no cut at all: the one is built on to the other, round a corner. To anywhere
 *               else the light goes as we turn, and it is dark, and we are there. REC doesn't wait for any of it)
 *               ("Or even turn the page as a screen wipe transition": so now and then it is a page, and is turned)
 *   THE STORY   a shell is one room over and over, each turn like the last. Something is a turn behind. It gets nearer the longer we stay; REC is the way out, a turn further in,
 *               and it is never quite as far behind again. If it comes, all goes dark, and begins again as it was. SHADOW (GLO, twice) says how much of this there is; at 0 none */
#define SW 80
typedef struct { uint8_t p[SW * SW / 2]; uint16_t pal[16]; uint8_t lum[16]; uint8_t world, ok; } still_t;
static LK_POOL still_t still __attribute__((aligned(4)));
/* and AHEAD: one of where we are going, for what has pictures hanging or printed in it. ("Sometimes the zooms and cuts don't line up very well so it spoils the smoothness of the narrative": the print in the
 * book was one of seventeen that never changed, and what was behind it was somewhere else of the same kind.) So before we come to the book, or the maze, we are for a moment where it leads to, unseen, and
 * this is what it looks like there; and when we go into the picture that place is made again just as it was (remade) */
static still_t ahead __attribute__((aligned(4)));
static still_t *taken = &still;                      /* which of them is being taken */
static LK_POOL uint16_t still_some[400];
static uint8_t still_cap;
enum { F_LIVE, F_TAKE, F_MELT, F_HOLD, F_OUT, F_DIM, F_DARK, F_DIVE, F_LEAF };
enum { BY_MELT, BY_DARK, BY_WINDOW, BY_BACK, BY_WALK, BY_PAGE };
static LK_POOL struct {
    /* the film */
    uint32_t round_, hold;               /* a hole that is round; and in the maze we stand still, until what we came out of hangs on its wall */
    float sx, sy, small, dive, near_z;
    uint32_t hung, seen;                 /* what hangs in the maze is where we go next, now; and how many frames old that was, in its picture */                /* where on the screen it hangs, and how large (of the screen) */
    float open, tint, since;             /* ... how light what we go into is, on its page; seconds, since this picture was made */
    uint32_t sharp, scout, alike, host;   /* that picture's edge is one; 1, 2 we are ahead, where we shall be going, unseen; alike: what is behind the still is just like it */
    struct { uint32_t own, paper, sea; } here, there, then, redo, hosts;       /* what a place is made from: this one, the one ahead, the one we only looked away from, and the next to be made, if it isn't new */
    uint32_t on, stay, quick, cover, now, want, era_d, phase, by, world, next, back, count, was[3], frames, turn_n;
    float left, t, g, hard, zoom, zoom_v, cx, cy, hole, linger;
    /* the story */
    float shade, near_, base, p, dark, wait, strong, to, x, y, vx, tall, tall_v, sway, tri;
    uint32_t deep, blob, over;
    /* the maze's: turning right and right again; a thing that is there again; a picture on a wall */
    uint32_t ring, leg, met, same_ok;
    float ring_t, pic_t, pic_lit, curl;
    int32_t pic, pic_x, pic_y, pic_d;
    uint8_t pu[LOOK_W], oldu[LOOK_W], oldw[LOOK_W];              /* (and what the old house's walls are, column by column) */
    uint32_t era, era_n;
    float strip[3], brisk;
    uint16_t paper[64];                  /* (a page's: leaf.h) */
    odd_t same;
    /* the rooms that are watched, while we are elsewhere */
    struct { wroom_t room[6]; uint32_t ok, turns, come, wait, tone; } kept;
} F;

static inline int unseen(void) { return F.scout || F.phase == F_HOLD || F.phase == F_DARK; }        /* (nobody is looking yet: what comes up slowly may come up at once) */
static inline int foreseen(void) { return F.scout || F.alike; }             /* (its picture is to be, or was, taken: so nothing here may go by what is heard) */
/* ------------------------------------------------------------- the still --- */
static uint32_t shade_of(uint32_t c) { return ((c >> 11) * 10u + (c >> 5 & 63u) * 10u + (c & 31u) * 4u) >> 5; }        /* how light a colour is, 0..33 */
static COLD_FN void still_colours(void)                      /* sixteen, out of four hundred dots: each time the one that is least like any there is; then each the middle of those nearest it */
{
    const uint16_t *s = still_some;
    int32_t c[16][3], sum[16][4];
    uint32_t i, k, n, pass;
    for (n = 0; n < 16u; n++) {
        uint32_t far_ = 0u, at = 0u;
        for (i = 0; i < 400u; i += n ? 1u : 400u) {
            uint32_t least = 0xFFFFFFFFu;
            for (k = 0; k < n; k++) {
                const int32_t r = (int32_t)(s[i] >> 11) * 2 - c[k][0], g = (int32_t)(s[i] >> 5 & 63u) - c[k][1], b = (int32_t)(s[i] & 31u) * 2 - c[k][2];
                const uint32_t d = (uint32_t)(r * r + 2 * g * g + b * b);
                least = d < least ? d : least;
            }
            if (least > far_) {
                far_ = least;
                at = i;
            }
        }
        c[n][0] = (int32_t)(s[at] >> 11) * 2;
        c[n][1] = (int32_t)(s[at] >> 5 & 63u);
        c[n][2] = (int32_t)(s[at] & 31u) * 2;
    }
    for (pass = 0; pass < 2u; pass++) {
        for (n = 0; n < 16u; n++)
            sum[n][0] = sum[n][1] = sum[n][2] = sum[n][3] = 0;
        for (i = 0; i < 400u; i++) {
            uint32_t least = 0xFFFFFFFFu, at = 0u;
            const int32_t r = (int32_t)(s[i] >> 11) * 2, g = (int32_t)(s[i] >> 5 & 63u), b = (int32_t)(s[i] & 31u) * 2;
            for (k = 0; k < 16u; k++) {
                const uint32_t d = (uint32_t)((r - c[k][0]) * (r - c[k][0]) + 2 * (g - c[k][1]) * (g - c[k][1]) + (b - c[k][2]) * (b - c[k][2]));
                if (d < least) {
                    least = d;
                    at = k;
                }
            }
            sum[at][0] += r;
            sum[at][1] += g;
            sum[at][2] += b;
            sum[at][3]++;
        }
        for (n = 0; n < 16u; n++)
            if (sum[n][3])
                for (k = 0; k < 3u; k++)
                    c[n][k] = sum[n][k] / sum[n][3];
    }
    for (n = 0; n < 16u; n++) {
        taken->pal[n] = (uint16_t)((uint32_t)(c[n][0] >> 1) << 11 | (uint32_t)c[n][1] << 5 | (uint32_t)(c[n][2] >> 1));
        taken->lum[n] = (uint8_t)shade_of(taken->pal[n]);
    }
}
/* a band of the picture, as it goes by: first some of its dots, to choose the colours by; then, the next time, all of it */
static OWN_FN void still_take(const uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t x, y;
    if (still_cap == 1u) {
        uint16_t *s = still_some;
        for (y = y0; y < y0 + rows; y++)
            if (y % 12 == 6)
                for (x = 0; x < 20; x++)
                    s[y / 12 * 20 + x] = (uint16_t)swap(px[(y - y0) * W + x * 12 + (y / 12 & 1 ? 3 : 8)]);
    } else if (still_cap == 2u) {
        for (y = y0; y < y0 + rows; y++)
            if (y % 3 == 1)
                for (x = 0; x < SW; x++) {
                    const uint16_t *q = px + (y - y0) * W + x * 3;
                    int32_t r = 0, g = 0, l = 0, i;
                    uint32_t k, least = 0xFFFFFFFFu, at = 0u;
                    uint8_t *o = &taken->p[(y / 3 * SW + x) >> 1];
                    for (i = 0; i < 9; i++) {        /* (the middle of nine dots: what is only grain is gone) */
                        const uint32_t a = swap(q[(i / 3 - 1) * W + i % 3]);
                        r += (int32_t)(a >> 11);
                        g += (int32_t)(a >> 5 & 63u);
                        l += (int32_t)(a & 31u);
                    }
                    for (k = 0; k < 16u; k++) {
                        const int32_t e = (r - 9 * (int32_t)(taken->pal[k] >> 11)) * 2, f = g - 9 * (int32_t)(taken->pal[k] >> 5 & 63u), h = (l - 9 * (int32_t)(taken->pal[k] & 31u)) * 2;
                        const uint32_t v = (uint32_t)(e * e + 2 * f * f + h * h);
                        if (v < least) {
                            least = v;
                            at = k;
                        }
                    }
                    *o = (uint8_t)(x & 1 ? (*o & 15u) | at << 4 : (*o & 0xF0u) | at);
                }
    }
}
static void still_on(void)                           /* between two frames */
{
    if (still_cap == 1u) {
        still_colours();
        still_cap = 2u;
    } else if (still_cap == 2u) {
        still_cap = 0u;
        taken->ok = 1u;
        taken->world = (uint8_t)K.world;
    }
}
static void still_begin(void)
{
    if (!still_cap) {
        taken = &still;
        still.ok = 0u;
        still_cap = 1u;
    }
}
static inline uint32_t at_of(const still_t *s, int32_t x, int32_t y)
{
    const uint32_t q = s->p[(uint32_t)(y * SW + x) >> 1];
    return x & 1 ? q >> 4 : q & 15u;
}
static inline uint32_t still_at(int32_t x, int32_t y) { return at_of(&still, x, y); }
static uint32_t still_dot(const still_t *s, float u, float v)          /* its colour at a place, 0..1 each way, between its dots */
{
    const float fx = fm_clampf(u * (float)SW - 0.5f, 0.0f, (float)SW - 1.01f), fy = fm_clampf(v * (float)SW - 0.5f, 0.0f, (float)SW - 1.01f);
    const int32_t x = (int32_t)fx, y = (int32_t)fy;
    const uint32_t a = (uint32_t)((fx - (float)x) * 32.0f), b = (uint32_t)((fy - (float)y) * 32.0f);
    return mix565(mix565(s->pal[at_of(s, x, y)], s->pal[at_of(s, x + 1, y)], a), mix565(s->pal[at_of(s, x, y + 1)], s->pal[at_of(s, x + 1, y + 1)], a), b);
}
static inline uint32_t rgb_(float r, float g, float b)
{
    r = r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r;
    g = g < 0.0f ? 0.0f : g > 1.0f ? 1.0f : g;
    b = b < 0.0f ? 0.0f : b > 1.0f ? 1.0f : b;
    return (uint32_t)(int32_t)(r * 31.0f + 0.4f) << 11 | (uint32_t)(int32_t)(g * 63.0f + 0.4f) << 5 | (uint32_t)(int32_t)(b * 31.0f + 0.4f);
}
/* Laid over a band. g: how much of it, 0..1; hard: all of it alike, or (0) only where it is light. About cx, cy it is zoom times as large. By a window the next is
 * seen through a hole; going back, it is the still that is in the hole, and gets small */
static float soft_(float t) { return smooth_(fm_clampf(t, 0.0f, 1.0f)); }
static OWN_FN void still_over(uint16_t *px, int32_t y0, int32_t rows)
{
    uint32_t t[16], i, spread[SW + 1], w[SW + 1];
    uint8_t hx[LOOK_W];                              /* across: how much of the still there is, 0..32 */
    const float big = 1.0f / (3.0f * F.zoom), away = soft_((F.zoom - 1.0f) * 0.6f), mx = F.by == BY_WINDOW ? F.cx + (120.0f - F.cx) * away : F.by == BY_BACK ? F.sx : F.cx, my = F.by == BY_WINDOW ? F.cy + (120.0f - F.cy) * away : F.by == BY_BACK ? F.sy : F.cy;
    const float r1 = F.hole * 1.12f + 2.0f, r0 = fm_maxf(0.0f, F.hole * 0.80f - 2.0f), ir = 32.0f / (r1 * r1 - r0 * r0 + 1.0f);           /* (round: all of the next within the one, none without the other) */
    const int32_t du = (int32_t)(big * 65536.0f), u0 = (int32_t)((F.cx * (1.0f / 3.0f) + (0.5f - mx) * big - 0.5f) * 65536.0f);
    const float rim = F.sharp ? 1.0f : 0.25f, more = fm_maxf(0.0f, F.zoom - 0.94f) * 20.0f;        /* (a picture's edge; and none left when it is as large as the screen) */
    const float lit = F.by == BY_WINDOW ? 1.0f - 0.78f * soft_((F.zoom - 1.6f) * 0.16f) : F.by == BY_BACK && F.phase == F_DIVE ? F.tint : 1.0f;           /* (going in, what is round the window is left in the dark) */
    uint16_t pal[16];
    int32_t x, y;
    const int32_t mi = (int32_t)(mx + 0.5f);
    for (i = 0; i < 16u; i++)
        pal[i] = lit > 0.999f ? still.pal[i] : (uint16_t)rgb_((float)(still.pal[i] >> 11) * (1.0f / 31.0f) * lit, (float)(still.pal[i] >> 5 & 63u) * (1.0f / 63.0f) * lit, (float)(still.pal[i] & 31u) * (1.0f / 31.0f) * lit);
    for (i = 0; i < 16u; i++)
        t[i] = (uint32_t)(int32_t)(255.0f * fm_clampf(F.g * (F.hard + (1.0f - F.hard) * fm_minf(1.0f, (float)still.lum[i] * (1.0f / 15.0f))), 0.0f, 1.0f));
    for (x = 0; x < W; x++) {
        const float q = (float)x + 0.5f;
        float a = 1.0f;
        if (F.by == BY_WINDOW)
            a = soft_((F.hole - fm_fabsf(q - mx)) * (5.0f / (F.hole + 8.0f)) + 0.5f);
        else if (F.by == BY_BACK)
            a = soft_((120.0f * F.zoom - fm_fabsf(q - mx)) * rim + more);
        hx[x] = (uint8_t)(int32_t)(32.0f * a + 0.5f);
    }
    for (y = y0; y < y0 + rows; y++, px += W) {
        const float fy = F.cy * (1.0f / 3.0f) + ((float)y + 0.5f - my) * big - 0.5f, q = (float)y + 0.5f;
        int32_t iy = (int32_t)fm_floorf(fy), jy, u = u0;
        const uint32_t f = (uint32_t)(int32_t)((fy - (float)iy) * 32.0f);
        uint32_t hy = 32u;
        if (F.by == BY_WINDOW)
            hy = (uint32_t)(int32_t)(32.0f * soft_((F.hole - fm_fabsf(q - my)) * (5.0f / (F.hole + 8.0f)) + 0.5f) + 0.5f);
        else if (F.by == BY_BACK)
            hy = (uint32_t)(int32_t)(32.0f * soft_((120.0f * F.zoom - fm_fabsf(q - my)) * rim + more) + 0.5f);
        if (!hy && F.by == BY_BACK)
            continue;
        jy = clamp_(iy + 1, 0, SW - 1);
        iy = clamp_(iy, 0, SW - 1);
        for (x = 0; x < SW; x++) {                   /* between two of its rows; then along it */
            const uint32_t a = still_at(x, iy), b = still_at(x, jy), p = (pal[a] | (uint32_t)pal[a] << 16) & 0x07E0F81Fu, r = (pal[b] | (uint32_t)pal[b] << 16) & 0x07E0F81Fu;
            spread[x] = (p + (((r - p) * f) >> 5)) & 0x07E0F81Fu;
            w[x] = (t[a] * (32u - f) + t[b] * f) >> 5;
        }
        spread[SW] = spread[SW - 1];
        w[SW] = w[SW - 1];
        for (x = 0; x < W; x++, u += du) {
            int32_t k = u >> 16;
            uint32_t p, c, e = (uint32_t)(u >> 11) & 31u, m, h = F.by == BY_WINDOW && F.round_ ? 1024u - 32u * (uint32_t)(int32_t)fm_clampf((r1 * r1 - (float)((2 * x + 1 - 2 * mi) * (2 * x + 1 - 2 * mi)) * 0.25f - (q - my) * (q - my)) * ir, 0.0f, 32.0f) : F.by == BY_WINDOW ? 1024u - (uint32_t)hx[x] * hy : (uint32_t)hx[x] * hy;
            if (!h)
                continue;
            if (k < 0 || k > SW - 1) {
                k = k < 0 ? 0 : SW - 1;
                e = 0u;
            }
            m = ((w[k] * (32u - e) + w[k + 1] * e) * h + 131072u) >> 18;          /* (all of it is all of it: a thirty-second part of the next showed through, and that was a small jump at every cut) */
            c = swap(px[x]);
            c = (c | c << 16) & 0x07E0F81Fu;
            if (m) {
                p = (spread[k] + (((spread[k + 1] - spread[k]) * e) >> 5)) & 0x07E0F81Fu;
                m = m > 31u ? 32u : m;
                c = (c + (((p - c) * m) >> 5)) & 0x07E0F81Fu;
            }
            px[x] = (uint16_t)swap((c | c >> 16) & 0xFFFFu);
        }
    }
}
/* ------------------------------------------------------------- somebody --- */
/* A shadow, on whatever there is: hardly there, no edge to it anywhere. Somebody, their feet at x, y, so tall; or (blob) only something, about x, y, so wide */
static void shadow_over(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t x, y;
    const float h = F.tall, ih = 1.0f / fm_maxf(h, 4.0f);
    if (F.strong < 0.015f || K.world == W_SHORE)          /* (there it is painted: shore_shade) */
        return;
    for (y = y0; y < y0 + rows; y++) {
        const float up_ = (F.y - (float)y) * ih;                 /* 0 at the feet, 1 at the top of the head */
        float cx, wide, soft, deep = K.world == W_BOOK ? 0.44f * F.strong : F.strong;
        int32_t a, b;
        if (F.blob) {
            const float d = 1.0f - up_ * up_ * 2.6f;
            if (d <= 0.0f)
                continue;
            cx = F.x + 0.10f * h * sine(F.sway + up_ * 0.7f);
            wide = 0.12f * h;
            soft = 0.38f * h * fm_sqrtf(d);
            deep *= d;
        } else {
            if (up_ < -0.06f || up_ > 1.10f)
                continue;
            cx = F.x + 0.035f * sine(F.sway + up_ * 0.35f) * h;
            wide = up_ > 0.86f ? 0.072f * fm_sqrtf(fm_maxf(0.0f, 1.0f - (up_ - 0.93f) * (up_ - 0.93f) * 190.0f)) : up_ > 0.80f ? 0.040f + (0.86f - up_) * 0.2f : up_ > 0.72f ? 0.052f + (0.80f - up_) * 1.05f : 0.136f - 0.075f * (0.72f - up_);
            wide *= h;
            soft = (0.040f + 0.05f * (1.0f - up_)) * h + 1.5f;
            deep *= soft_((1.06f - up_) * 9.0f) * soft_((up_ + 0.06f) * 3.5f);
        }
        a = clamp_((int32_t)(cx - wide - soft), 0, W);
        b = clamp_((int32_t)(cx + wide + soft) + 1, 0, W);
        for (x = a; x < b; x++) {
            const float e = fm_clampf((wide + soft - fm_fabsf((float)x + 0.5f - cx)) / (2.0f * soft) * 1.3f, 0.0f, 1.0f);
            const uint32_t m = (uint32_t)(int32_t)(32.0f * deep * e * e * (3.0f - 2.0f * e) + (float)((((uint32_t)x * 7u + (uint32_t)y * 13u) ^ ((uint32_t)x * (uint32_t)y)) & 15u) * (1.0f / 16.0f));
            uint16_t *p = &px[(y - y0) * W + x];
            uint32_t c;
            if (!m)
                continue;
            c = swap(*p);
            c = ((c | c << 16) & 0x07E0F81Fu) * (32u - (m > 29u ? 29u : m)) >> 5 & 0x07E0F81Fu;
            *p = (uint16_t)swap((c | c >> 16) & 0xFFFFu);
        }
    }
}
