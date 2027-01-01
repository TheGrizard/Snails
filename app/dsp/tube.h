/* SPDX-License-Identifier: MPL-2.0 */
/* TUBE (part of look.c): an underground station, in wax crayon on black paper. (The owner's: "a tube train drawn in crayon"; then "less obviously London in colours, maybe instead a muted train
 * and platform colours and instead of people have coloured footprints entering and leaving the trains building up and overlapping and fading"; and "snails in the maps or details on the pictures
 * and have them shift and change".) A train comes, its doors open, it goes. Nobody is ever seen: only where they have just trodden, every one of them in a colour of their own. Their prints lie
 * over one another, and wear away. It is all drawn again every frame, and with a new hand five times a second, so it trembles as a drawn film does (its lines do; the wax lies
 * still).
 *   What is on the wall over the line is only seen between trains; and while a train is in front of it something is changed. The map of the line curls, a little more each time, into a shell.
 *   One set of prints has no colour. They don't wear away, and they don't go to the train */
#define B_ M.tube
enum { C_PAPER, C_RED, C_ORANGE, C_YELLOW, C_LIME, C_GREEN, C_TEAL, C_SKY, C_BLUE, C_VIOLET, C_PINK, C_ROSE, C_BROWN, C_CREAM, C_GREY, C_WHITE, C_NAVY, C_BRICK, C_SAND, C_MINT, C_LILAC, C_MOSS, C_SLATE, C_PEACH, C_BODY, C_BAND, C_DOOR, C_GLASS, C_ROOF, C_INSIDE, C_FLOOR, C_TILE, NCRAYON };
static const uint8_t WAX[C_BODY][3] = {
    {13, 13, 19}, {226, 48, 44}, {242, 124, 34}, {246, 204, 52}, {168, 214, 62}, {46, 160, 84}, {36, 168, 168}, {92, 180, 234}, {48, 92, 214}, {130, 74, 206}, {240, 110, 178}, {224, 70, 120},
    {138, 84, 48}, {236, 222, 184}, {140, 142, 152}, {244, 242, 236}, {34, 46, 104}, {166, 66, 48}, {214, 176, 112}, {146, 222, 184}, {190, 158, 232}, {102, 122, 58}, {74, 82, 104}, {248, 178, 138}};
/* the train and the platform: quiet, four ways. Body, band, doors, glass, roof, inside, floor, tiles */
static const uint8_t QUIET_[4][8][3] = {
    {{168, 178, 161}, {99, 116, 105}, {134, 116, 98}, {40, 46, 48}, {84, 88, 90}, {220, 199, 151}, {62, 62, 70}, {112, 112, 104}},
    {{183, 168, 148}, {118, 99, 95}, {107, 116, 125}, {44, 42, 48}, {90, 86, 88}, {212, 192, 161}, {66, 62, 64}, {118, 110, 100}},
    {{156, 170, 183}, {95, 105, 127}, {147, 132, 116}, {38, 44, 54}, {82, 88, 96}, {204, 199, 168}, {58, 64, 72}, {104, 110, 114}},
    {{178, 170, 180}, {112, 103, 125}, {125, 132, 116}, {44, 42, 52}, {88, 86, 94}, {217, 192, 166}, {64, 62, 72}, {112, 108, 114}}};
enum { T_EMPTY, T_IN, T_OPEN, T_BUSY, T_SHUT, T_OUT };
enum { H_NONE, H_COME, H_WAIT, H_BOARD, H_ALIGHT, H_GO };
#define DOORS 130.0f                                 /* so far from one pair to the next */
#define EDGE 118.0f                                  /* of the platform */
#define DOWN(y_) (9.0f + ((y_) - 26.0f) * 0.746f)    /* (the wall and the train were drawn larger, once) */
static uint32_t tdice(uint32_t n) { return (rnd() >> 9) % n; }
static inline void wax(int32_t x, int32_t y, uint32_t c, int32_t ox, uint32_t light)       /* one dot of it: there is only wax where the paper stands up. light: how lightly, 0..7 */
{
    if ((uint32_t)x < LOOK_W && (uint32_t)y < LOOK_W) {
        const uint32_t v = B_.tooth[((uint32_t)y & 63u) << 6 | ((uint32_t)(x - ox) & 63u)];
        if (B_.even && (!light || v > light))
            fb[y * W + x] = (uint8_t)(c << 3 | 6u);
        else if (v > light)
            fb[y * W + x] = (uint8_t)(c << 3 | (v - light > 7u ? 7u : v - light));
    }
}
static float hand(int32_t i, float much) { return much * (float)B_.wob[((uint32_t)i + B_.hand * 17u) & 63u] * (1.0f / 64.0f); }
static void span_of(float xa, float xb, int32_t y, uint32_t c, int32_t ox, uint32_t light)
{
    int32_t a = clamp_((int32_t)(xa + 1000.5f) - 1000, 0, W), b = clamp_((int32_t)(xb + 1000.5f) - 1000, 0, W);
    const uint8_t *t;
    uint8_t *p;
    uint32_t u;
    if (y < 0 || y >= W || a >= b)
        return;
    t = B_.tooth + (((uint32_t)y & 63u) << 6);
    p = fb + y * W + a;
    u = (uint32_t)(a - ox);
    if (B_.even) {                                   /* the train: hardly any grain, and what there is goes with it. (The owner's: "there's a weird moving texture over the top please remove") */
        for (; a < b; a++, p++, u++) {
            const uint32_t v = t[u & 63u];
            if (!light || v > light)
                *p = (uint8_t)(c << 3 | ((v > 9u ? 9u : v) * (8u - B_.even) + 6u * B_.even + 4u > 63u ? 7u : ((v > 9u ? 9u : v) * (8u - B_.even) + 6u * B_.even + 4u) >> 3));
        }
        return;
    }
    for (; a < b; a++, p++, u++) {
        const uint32_t v = t[u & 63u];
        if (v > light)
            *p = (uint8_t)(c << 3 | (v - light > 7u ? 7u : v - light));
    }
}
static void block_(float x0, float y0, float x1, float y1, uint32_t c, float ox, uint32_t light)
{
    int32_t y, a = (int32_t)(DOWN(y0) + 1000.5f) - 1000, b = (int32_t)(DOWN(y1) + 1000.5f) - 1000;
    if (x1 < -2.0f || x0 > WF + 2.0f)
        return;
    for (y = a < 0 ? 0 : a; y < b && y < W; y++)
        span_of(x0 + hand(y - a + (int32_t)c, 1.2f), x1 + hand(y - a + 31, 1.2f), y, c, (int32_t)ox, light);
}
static void blob_(float cx, float cy, float rx, float ry, uint32_t c, float ox, uint32_t light)
{
    int32_t y;
    cy = DOWN(cy);
    {
    const int32_t a = (int32_t)(cy - ry), b = (int32_t)(cy + ry) + 1;
    for (y = a < 0 ? 0 : a; y <= b && y < W; y++) {
        const float d = ((float)y + 0.5f - cy) / ry, w = rx * fm_sqrtf(fm_maxf(0.0f, 1.0f - d * d));
        if (w > 0.3f)
            span_of(cx - w + hand(y * 3 + (int32_t)c, 0.9f), cx + w + hand(y * 3 + 40, 0.9f), y, c, (int32_t)ox, light);
    }
    }
}
static void line_(float ax, float ay, float bx, float by, float w, uint32_t c, float ox, uint32_t light)
{
    ay = DOWN(ay);
    by = DOWN(by);
    {
    const float dx = bx - ax, dy = by - ay, len = fm_maxf(fm_fabsf(dx), fm_fabsf(dy));
    const int32_t n = (int32_t)(len + 1.0f), r = (int32_t)(w + 0.5f);
    int32_t i, k;
    const float in = 1.0f / (float)n;
    for (i = 0; i <= n; i++) {
        const float t = (float)i * in, o = hand((int32_t)(t * len * 0.35f) + (int32_t)c * 5, 1.3f);
        const int32_t x = (int32_t)(ax + dx * t + (fm_fabsf(dy) > fm_fabsf(dx) ? o : 0.0f) + 1000.0f) - 1000, y = (int32_t)(ay + dy * t + (fm_fabsf(dy) > fm_fabsf(dx) ? 0.0f : o) + 1000.0f) - 1000;
        for (k = 0; k < r; k++)
            if (fm_fabsf(dy) > fm_fabsf(dx))
                wax(x + k - r / 2, y, c, (int32_t)ox, light);
            else
                wax(x, y + k - r / 2, c, (int32_t)ox, light);
    }
    }
}
/* a snail: its shell so large, looking left (-1) or right */
static void snail_(float x, float y, float r, float way, uint32_t c, uint32_t body, uint32_t light)
{
    float px = 0.0f, py = 0.0f;
    uint32_t i;
    line_(x - 1.5f * r * way, y + 1.3f * r, x + 1.5f * r * way, y + 1.3f * r, fm_maxf(1.0f, 0.36f * r), body, x, light);
    line_(x + 1.45f * r * way, y + 1.3f * r, x + 1.75f * r * way, y - 0.1f * r, fm_maxf(1.0f, 0.26f * r), body, x, light);
    line_(x + 1.6f * r * way, y + 0.2f * r, x + 2.05f * r * way, y - 0.5f * r, 1.0f, body, x, light);
    for (i = 0; i <= 26u; i++) {                     /* wound outwards */
        const float a = (float)i * (1.0f / 26.0f), t = 2.35f * a, q = r * (0.06f + 0.94f * a);
        const float nx = x - way * q * cosine(t), ny = y + 0.05f * r - 1.3f * q * sine(t);
        if (i)
            line_(px, py, nx, ny, fm_maxf(1.0f, r * 0.20f), c, x, light);
        px = nx;
        py = ny;
    }
}
/* ------------------------------------------------------------ the wall --- */
static void tube_map(float x, float y, float w, float h)
{
    static const int8_t LINES[6][6][2] = {{{-50, -20}, {-22, -20}, {-6, -4}, {20, -4}, {34, 10}, {50, 10}}, {{-46, 26}, {-20, 26}, {0, 6}, {0, -14}, {14, -28}, {40, -28}}, {{-40, -34}, {-40, 0}, {-24, 16}, {10, 16}, {26, 32}, {48, 32}},
        {{-28, -36}, {-10, -18}, {12, -18}, {30, 0}, {30, 18}, {12, 36}}, {{-50, 8}, {-30, 8}, {-14, 24}, {-14, 36}, {0, 36}, {24, 36}}, {{-12, -36}, {-12, 0}, {4, 16}, {22, 16}, {22, -10}, {46, -34}}};
    static const uint8_t OF[6] = {C_RED, C_BLUE, C_YELLOW, C_GREEN, C_PINK, C_BROWN};
    const float q = B_.curl, k = w * 0.0088f, j = h * 0.0112f;
    uint32_t l, i;
    block_(x - w * 0.5f, y - h * 0.5f, x + w * 0.5f, y + h * 0.5f, C_WHITE, x, 0u);
    for (l = 0; l < 6u; l++) {
        float px = 0.0f, py = 0.0f;
        for (i = 0; i <= 15u; i++) {
            const uint32_t s = i / 3u;
            const float f = (float)(i % 3u) * (1.0f / 3.0f), a = (float)i * (1.0f / 15.0f) + (float)l, r = 39.0f * fm_exp2f(-0.46f * (6.0f - a)), t = a * 0.42f + B_.turn;
            float lx = (float)LINES[l][s][0], ly = (float)LINES[l][s][1];
            if (s < 5u) {
                lx += ((float)LINES[l][s + 1u][0] - lx) * f;
                ly += ((float)LINES[l][s + 1u][1] - ly) * f;
            }
            lx = x + (lx + (r * cosine(t) * 1.1f - lx) * q) * k;
            ly = y + (ly + (r * sine(t) - ly) * q) * j;
            if (i)
                line_(px, py, lx, ly, 2.0f, OF[l], x, 0u);
            px = lx;
            py = ly;
        }
    }
}
static void tube_poster(uint32_t i, float x)
{
    const uint32_t kind = B_.poster[i] & 7u, tone = B_.poster[i] >> 3;
    static const uint8_t GROUND[6] = {C_NAVY, C_BRICK, C_TEAL, C_SAND, C_VIOLET, C_MOSS};
    static const uint8_t ON[6] = {C_YELLOW, C_CREAM, C_WHITE, C_BLUE, C_LIME, C_PEACH};
    const uint32_t g = GROUND[tone % 6u], c = ON[tone % 6u];
    const float y = 96.0f, w = 46.0f, h = 62.0f, t = K.t * 0.02f;
    uint32_t k;
    block_(x - w * 0.5f - 2.0f, y - h * 0.5f - 2.0f, x + w * 0.5f + 2.0f, y + h * 0.5f + 2.0f, C_GREY, x, 1u);
    block_(x - w * 0.5f, y - h * 0.5f, x + w * 0.5f, y + h * 0.5f, g, x, 0u);
    if (kind == 0u)                                  /* a snail; it goes along, slower than you can see */
        snail_(x - 12.0f * sine(t), y + 6.0f, 10.0f, 1.0f, c, C_CREAM, 0u);
    else if (kind == 1u)
        for (k = 0; k < 4u; k++)
            snail_(x - 10.0f + 20.0f * (float)(k & 1u), y - 18.0f + 25.0f * (float)(k >> 1), 5.0f + 1.0f * (float)k, k == B_.odd ? -1.0f : 1.0f, k == B_.odd ? C_RED : c, C_WHITE, 0u);
    else if (kind == 2u) {                           /* an eye, that shuts now and then */
        const float open = 9.0f * fm_clampf(1.0f + 14.0f * (sine(t * 1.7f + 0.13f * (float)i) + 0.90f), 0.08f, 1.0f);
        blob_(x, y, 19.0f, open, C_WHITE, x, 0u);
        blob_(x + 4.0f * sine(t * 2.3f), y, fm_minf(8.0f, open), fm_minf(8.0f, open), c, x, 0u);
        blob_(x + 4.0f * sine(t * 2.3f), y, fm_minf(3.5f, open), fm_minf(3.5f, open), C_PAPER, x, 0u);
    } else if (kind == 3u) {                         /* a house with one window lit */
        block_(x - 15.0f, y - 2.0f, x + 15.0f, y + 24.0f, C_BROWN, x, 0u);
        line_(x - 18.0f, y - 2.0f, x, y - 18.0f, 3.0f, C_RED, x, 0u);
        line_(x, y - 18.0f, x + 18.0f, y - 2.0f, 3.0f, C_RED, x, 0u);
        for (k = 0; k < 4u; k++)
            block_(x - 11.0f + 14.0f * (float)(k & 1u), y + 3.0f + 10.0f * (float)(k >> 1), x - 4.0f + 14.0f * (float)(k & 1u), y + 9.0f + 10.0f * (float)(k >> 1), k == B_.odd ? C_YELLOW : C_PAPER, x, 0u);
    } else if (kind == 4u)                           /* a wood, and a way into it */
        for (k = 0; k < 6u; k++) {
            const float q = x - 20.0f + 8.0f * (float)k;
            line_(q, y - 24.0f, q, y + 24.0f, 3.0f, k == B_.odd ? C_PAPER : c, x, 0u);
        }
    else if (kind == 5u) {                           /* only words, that aren't */
        for (k = 0; k < 5u; k++)
            line_(x - 18.0f, y - 22.0f + 8.0f * (float)k, x - 4.0f + 5.0f * (float)((B_.poster[i] * 7u + k * 13u) % 5u), y - 22.0f + 8.0f * (float)k, k ? 2.0f : 5.0f, c, x, 0u);
        snail_(x + 8.0f, y + 20.0f, 6.0f, 1.0f, C_WHITE, c, 0u);
    } else if (kind == 6u) {                         /* the same station */
        block_(x - 21.0f, y + 6.0f, x + 21.0f, y + 26.0f, C_SLATE, x, 0u);
        block_(x - 21.0f, y - 12.0f, x + 21.0f, y + 4.0f, C_RED, x, 0u);
        for (k = 0; k < 5u; k++) {
            blob_(x - 16.0f + 8.0f * (float)k, y + 6.0f, 1.8f, 1.8f, k == B_.odd ? C_PAPER : C_CREAM, x, 0u);
            line_(x - 16.0f + 8.0f * (float)k, y + 8.0f, x - 16.0f + 8.0f * (float)k, y + 16.0f, 3.0f, k == B_.odd ? C_PAPER : C_YELLOW + k, x, 0u);
        }
    } else                                           /* a moon */
        blob_(x + 5.0f, y - 8.0f, 13.0f, 13.0f, c, x, 0u);
}
static void tube_over(void)                          /* overhead: always there */
{
    int32_t i;
    block_(0.0f, 0.0f, WF, 26.0f, C_ROOF, 0.0f, 3u);                               /* overhead */
    for (i = 0; i < 6; i++)
        line_(0.0f, 5.0f + 4.0f * (float)i, WF, 5.0f + 4.0f * (float)i, 1.0f, C_GREY, 7.0f * (float)i, 3u);
    block_(0.0f, 26.0f, WF, 34.0f, C_BAND, 0.0f, 0u);
    block_(0.0f, 34.0f, WF, 56.0f, C_TILE, 0.0f, 2u);
}
static void tube_wall(void)
{
    static const float AT[4] = {26.0f, 90.0f, 0.0f, 213.0f};
    int32_t i;
    block_(0.0f, 55.0f, WF, 146.0f, C_TILE, 0.0f, 2u);                             /* tiles, that somebody got tired of colouring */
    for (i = 0; i < 8; i++)
        line_(0.0f, 41.0f + 15.0f * (float)i, WF, 41.0f + 15.0f * (float)i, 1.0f, C_ROOF, 0.0f, 1u);
    for (i = 0; i < 11; i++)
        line_(9.0f + 24.0f * (float)i, 34.0f, 9.0f + 24.0f * (float)i, 146.0f, 1.0f, C_ROOF, 0.0f, 1u);
    block_(0.0f, 146.0f, WF, 172.0f, C_FLOOR, 0.0f, 4u);                              /* the line */
    line_(0.0f, 158.0f, WF, 158.0f, 2.0f, C_GREY, 0.0f, 1u);
    line_(0.0f, 166.0f, WF, 166.0f, 2.0f, C_GREY, 9.0f, 1u);
    for (i = 0; i < 3; i++)
        tube_poster((uint32_t)i, AT[i == 2 ? 3 : i]);
    tube_map(151.0f, 92.0f, 68.0f, 62.0f);
    if (B_.loose > 0.0f)                             /* and one that has got off its poster */
        snail_(28.0f + 200.0f * B_.loose, 141.0f, 6.0f, 1.0f, C_PINK, C_MINT, 0u);
}
/* ---------------------------------------------------------- the prints --- */
/* One foot, on the floor. The floor is kept, wax and all, by itself (B_.floor): what is trodden on it stays, and wears away a dot at a time. x, y: on the screen; way: which way it points,
 * in turns; side: -1 the left; kind: a shoe, a heel, a bare foot, a boot, a child's, a paw */
static OWN_FN void trodden(float x, float y, float way, float side, uint32_t kind, uint32_t c, float size, uint32_t light)
{
    static const float SOLE[6][6] = {{4.6f, 2.5f, 1.1f, 3.0f, 1.9f, 5.0f}, {3.6f, 2.0f, 1.2f, 1.0f, 0.9f, 5.2f}, {3.9f, 2.3f, 0.9f, 1.9f, 1.6f, 4.6f}, {5.2f, 3.1f, 1.0f, 3.0f, 2.6f, 5.4f}, {3.3f, 1.8f, 0.8f, 1.8f, 1.4f, 3.5f}, {2.1f, 2.3f, 0.0f, 0.0f, 0.0f, 0.0f}};      /* the front of it: half its length, its width, how far on; the heel: and how far back */
    const float s = size * (0.55f + 0.75f * (y - EDGE) * (1.0f / (float)FLOOR)), co = cosine(way), si = sine(way), r = 9.5f * s;
    const float *q = SOLE[kind];
    const int32_t ya = clamp_((int32_t)(y - r * 0.7f), (int32_t)EDGE + 5, W), yb = clamp_((int32_t)(y + r * 0.7f) + 1, (int32_t)EDGE + 5, W), xa = clamp_((int32_t)(x - r), 0, W), xb = clamp_((int32_t)(x + r) + 1, 0, W);
    int32_t px_, py_, k;
    for (py_ = ya; py_ < yb; py_++)
        for (px_ = xa; px_ < xb; px_++) {
            const float dx = ((float)px_ + 0.5f - x) / s, dy = ((float)py_ + 0.5f - y) / (s * 0.66f), f = dx * co + dy * si, a = (dy * co - dx * si) * side, u = (f - q[2]) / q[0], w = (a - 0.10f * f) / (q[1] * (1.0f - 0.22f * fm_maxf(0.0f, -u)));
            int in = u * u + w * w < 1.0f;
            uint32_t v;
            if (q[3] > 0.0f)
                in |= ((f + q[5]) / q[3]) * ((f + q[5]) / q[3]) + (a / q[4]) * (a / q[4]) < 1.0f;
            if (kind == 2u || kind == 5u)            /* toes */
                for (k = 0; k < (kind == 5u ? 4 : 5) && !in; k++) {
                    const float ta = kind == 5u ? ((float)k - 1.5f) * 1.7f : 1.9f - 1.05f * (float)k, tf = kind == 5u ? 3.4f - 0.5f * ((float)k - 1.5f) * ((float)k - 1.5f) : 5.5f - 0.10f * (float)(k * k), tr = kind == 5u ? 0.85f : 0.95f - 0.10f * (float)k;
                    in = (f - tf) * (f - tf) + (a - ta) * (a - ta) < tr * tr;
                }
            if (kind == 3u && in && ((int32_t)(f * 0.9f + 40.0f) & 1))         /* a boot has a tread */
                in = 0;
            if (!in)
                continue;
            v = B_.tooth[((uint32_t)py_ & 63u) << 6 | ((uint32_t)(px_ + (int32_t)c * 9) & 63u)];
            if (v + 2u > light)
                B_.floor[(py_ - (int32_t)EDGE) * W + px_] = (uint8_t)(c << 3 | (v + 2u - light > 7u ? 7u : v + 2u - light));
        }
}
/* the same, where there is no wax */
static void bare(float x, float y, float way, float side, float size, float how)
{
    const float s = size * (0.55f + 0.75f * (y - EDGE) * (1.0f / (float)FLOOR)), co = cosine(way), si = sine(way), r = 9.5f * s;
    const int32_t ya = clamp_((int32_t)(y - r * 0.7f), (int32_t)EDGE + 5, W), yb = clamp_((int32_t)(y + r * 0.7f) + 1, (int32_t)EDGE + 5, W), xa = clamp_((int32_t)(x - r), 0, W), xb = clamp_((int32_t)(x + r) + 1, 0, W);
    const uint32_t light = (uint32_t)(int32_t)(8.0f * (1.0f - how));
    int32_t i, j;
    for (j = ya; j < yb; j++)
        for (i = xa; i < xb; i++) {
            const float dx = ((float)i + 0.5f - x) / s, dy = ((float)j + 0.5f - y) / (s * 0.66f), f = dx * co + dy * si, a = (dy * co - dx * si) * side, u = (f - 1.1f) * (1.0f / 4.8f), w = (a - 0.10f * f) / (2.6f * (1.0f - 0.22f * fm_maxf(0.0f, -u)));
            if ((u * u + w * w < 1.0f || ((f + 5.2f) * (f + 5.2f)) * 0.16f + a * a * 0.25f < 1.0f) && B_.tooth[((uint32_t)j & 63u) << 6 | ((uint32_t)i & 63u)] >= light)
                fb[j * W + i] = 0u;
        }
}
static void wearing(float dt)                           /* a few rows a frame: here and there a dot has a little less wax on it than it had */
{
    B_.wear += dt * 60.0f;
    while (B_.wear >= 1.0f) {
        uint8_t *p = B_.floor + B_.row * LOOK_W;
        int32_t x;
        B_.wear -= 1.0f;
        for (x = 0; x < W; x++)
            if (p[x] & 7u && !(rnd() >> 30))
                p[x]--;                              /* (at 0 there is none) */
        B_.row = B_.row + 1u >= FLOOR ? 0u : B_.row + 1u;
    }
}
static float door_at(uint32_t k) { return 55.0f + DOORS * (float)k; }          /* (when it stands) */
static walker_t *walker(void)
{
    static const uint8_t BRIGHT[16] = {C_RED, C_ORANGE, C_YELLOW, C_LIME, C_GREEN, C_TEAL, C_SKY, C_BLUE, C_VIOLET, C_PINK, C_ROSE, C_MINT, C_LILAC, C_PEACH, C_CREAM, C_WHITE};
    uint32_t i;
    for (i = 0; i < NWALK; i++)
        if (!B_.walk[i].state) {
            walker_t *b = &B_.walk[i];
            b->coat = BRIGHT[tdice(16u)];
            b->kind = (uint8_t)(tdice(15u) == 0u ? 5u : tdice(5u));
            b->size = b->kind == 4u ? 1.35f : span_(1.55f, 2.0f);
            b->pace = span_(0.40f, 0.66f) * (b->kind == 5u || b->kind == 4u ? 0.72f : 1.0f);
            b->wait = 0.0f;
            b->next = unit() * b->pace;
            b->side = 1.0f;
            b->fresh = 9.0f;
            return b;
        }
    return 0;
}
static void enter(void)                              /* somebody comes down to wait */
{
    walker_t *b = walker();
    const uint32_t from = tdice(4u);
    if (!b)
        return;
    b->state = H_COME;
    b->x = from == 0u ? -8.0f : from == 1u ? WF + 8.0f : 20.0f + 200.0f * unit();
    b->y = from < 2u ? span_(EDGE + 22.0f, 226.0f) : 246.0f;
    b->tx = 18.0f + 204.0f * unit();
    b->ty = span_(EDGE + 16.0f, EDGE + 46.0f);
}
static OWN_FN void walkers_on(float dt)
{
    uint32_t i, busy = 0u;
    for (i = 0; i < NWALK; i++) {
        walker_t *b = &B_.walk[i];
        float dx, dy, d, s, step;
        if (!b->state)
            continue;
        if (b->fresh < 3.0f) {                       /* the last one, pressed harder: it isn't there all at once */
            b->fresh += dt * 9.0f;
            trodden(b->px, b->py, b->way, -b->side, b->kind, b->coat, b->size, b->fresh > 2.0f ? 0u : b->fresh > 1.0f ? 2u : 4u);
        }
        if (b->wait > 0.0f) {
            b->wait -= dt;
            busy += b->state >= H_BOARD;
            continue;
        }
        if (b->state == H_WAIT) {
            if (B_.phase == T_BUSY && B_.t > 2.5f) {
                const uint32_t k = fm_fabsf(b->x - door_at(0u)) < fm_fabsf(b->x - door_at(1u)) ? 0u : 1u;
                b->state = H_BOARD;
                b->tx = door_at(k) + 7.0f * both();
                b->ty = EDGE + 3.0f;
                b->wait = 0.05f + 4.5f * unit();
            }
            continue;
        }
        busy += b->state == H_BOARD || (b->state == H_ALIGHT && b->y < EDGE + 20.0f);
        b->next -= dt;
        if (b->next > 0.0f)
            continue;
        b->next += b->pace;
        dx = b->tx - b->x;
        dy = (b->ty - b->y) * 1.5f;                  /* (it is further than it looks) */
        d = fm_sqrtf(dx * dx + dy * dy + 0.01f);
        s = 0.55f + 0.75f * (b->y - EDGE) * (1.0f / (float)FLOOR);
        step = 12.0f * s * b->size;
        if (d < step) {
            if (b->state == H_COME) {
                b->state = H_WAIT;                   /* both feet, side by side, and there they stay */
                b->wait = 1.0f;
                b->way = 0.75f + 0.05f * both();
                b->side = -b->side;
                b->px = b->x + b->side * 2.6f * s * b->size;
                b->py = b->y;
                b->fresh = 0.0f;
                b->side = -b->side;
            } else if (b->state == H_ALIGHT) {
                const uint32_t to = tdice(3u);
                b->state = H_GO;
                b->tx = to == 0u ? -14.0f : to == 1u ? WF + 14.0f : 20.0f + 200.0f * unit();
                b->ty = to < 2u ? span_(EDGE + 30.0f, 230.0f) : 252.0f;
            } else
                b->state = H_NONE;                   /* in; or away */
            continue;
        }
        dx /= d;
        dy /= d;
        b->x += dx * step + 0.8f * both();
        b->y += dy * step * (1.0f / 1.5f);
        b->way = turned(dx, dy);
        b->px = b->x - dy * b->side * 2.6f * s * b->size;
        b->py = b->y + dx * b->side * 1.7f * s * b->size;
        b->side = -b->side;
        b->fresh = 0.0f;
        if (b->py > EDGE + 4.0f)
            trodden(b->px, b->py, b->way, -b->side, b->kind, b->coat, b->size, 6u);
    }
    B_.busy = busy;
}
/* ------------------------------------------------------------ the train --- */
static void tube_train(void)
{
    const float x0 = B_.x, x1 = B_.x + 720.0f, fast = fm_clampf((fm_fabsf(B_.v) - 12.0f) * (1.0f / 22.0f), 0.0f, 1.0f), o = B_.open * 17.0f;
    const uint32_t thin = (uint32_t)(int32_t)(7.9f * fast);          /* (going fast it is only stripes: it goes by without a flicker) */
    int32_t k;
    uint32_t i;
    if (x0 > WF || x1 < 0.0f)
        return;
    B_.even = 6u + (uint32_t)(int32_t)(2.0f * fast);
    block_(x0 + 8.0f, 47.0f, x1, 54.0f, C_ROOF, x0, 0u);
    block_(x0, 53.0f, x1, 132.0f, C_BODY, x0, 0u);
    block_(x0, 132.0f, x1, 160.0f, C_BAND, x0, 0u);
    block_(x0 + 4.0f, 160.0f, x1, 168.0f, C_GLASS, x0, 0u);
    block_(x0, 53.0f, x1, 58.0f, C_BAND, x0, 0u);
    if (fast > 0.02f)
        for (k = 0; k < 7; k++)
            line_(fm_maxf(x0, -4.0f), 66.0f + 9.0f * (float)k, fm_minf(x1, WF + 4.0f), 66.0f + 9.0f * (float)k, 3.0f, k & 1 ? C_ROOF : C_BAND, x0, 6u - (uint32_t)(int32_t)(5.0f * fast));
    if (thin >= 7u)
        return;
    for (k = 0; k < 6; k++) {                        /* a pair of doors, and the windows after it */
        const float d = x0 + 55.0f + DOORS * (float)k, a = d + 26.0f;
        if (d < -140.0f || d > WF + 30.0f)
            continue;
        for (i = 0; i < 2u; i++) {
            const float w = a + 39.5f * (float)i;
            block_(w, 72.0f, w + 35.0f, 112.0f, C_GLASS, x0, thin);
            block_(w + 2.0f, 74.0f, w + 33.0f, 110.0f, C_INSIDE, x0, thin);
        }
        block_(d - 19.0f, 62.0f, d + 19.0f, 158.0f, C_PAPER, x0, thin);            /* what is behind them */
        block_(d - 18.0f, 63.0f, d + 18.0f, 158.0f, C_INSIDE, x0, thin);
        line_(d - 6.0f, 64.0f, d - 6.0f, 156.0f, 2.0f, C_DOOR, x0, thin + 1u);
    }
    for (k = 0; k < 6; k++) {
        const float d = x0 + 55.0f + DOORS * (float)k, a = d + 26.0f;
        if (d < -140.0f || d > WF + 30.0f)
            continue;
        for (i = 0; i < 2u; i++)                     /* (the lights are on, and nobody is in there) */
            line_(a + 39.5f * (float)i, 112.0f, a + 39.5f * (float)i + 35.0f, 112.0f, 2.0f, C_ROOF, x0, thin);
        for (i = 0; i < 2u; i++) {                   /* the doors */
            const float e = i ? d + o : d - 18.0f - o;
            block_(e, 62.0f, e + 18.0f, 158.0f, C_BAND, x0, thin);
            block_(e + 4.0f, 72.0f, e + 14.0f, 112.0f, C_GLASS, x0, thin);
        }
        line_(d - 20.0f, 60.0f, d + 20.0f, 60.0f, 2.0f, C_BAND, x0, thin);
    }
    if (x0 > -40.0f)                                 /* its face */
        block_(x0, 66.0f, x0 + 9.0f, 150.0f, C_BAND, x0, 0u);
}
/* -------------------------------------------------------------- all of it --- */
static void tube_changes(void)                       /* while nobody can see the wall */
{
    const uint32_t i = tdice(3u);
    B_.poster[i] = tdice(3u) ? (uint8_t)((B_.poster[i] & 7u) | tdice(6u) << 3) : (uint8_t)(tdice(8u) | tdice(6u) << 3);
    if (tdice(2u))
        B_.odd = tdice(5u);
    B_.curl_to = fm_minf(1.0f, B_.curl_to + 0.10f + 0.16f * unit());
    if (B_.curl_to >= 1.0f && tdice(4u) == 0u)
        B_.curl_to = 0.0f;
}
static COLD_FN void tube_born(void)
{
    uint32_t i, j, k;
    for (i = 0; i < sizeof B_; i++)
        ((uint8_t *)&B_)[i] = 0u;
    for (i = 0; i < 64u; i++) {                      /* the paper: its tooth; and how the hand went over it, on the slant */
        B_.wob[i] = (int8_t)(int32_t)(64.0f * both());
        for (j = 0; j < 64u; j++)
            B_.tooth[i << 6 | j] = (uint8_t)(rnd() >> 24);
    }
    for (k = 0; k < 2u; k++)                         /* (the paper's bumps are a dot or two across, and drawn out the way the hand went) */
        for (i = 0; i < 64u; i++)
            for (j = 0; j < 64u; j++) {
                const uint32_t a = B_.tooth[i << 6 | j], b = B_.tooth[((i + 1u) & 63u) << 6 | ((j + 63u) & 63u)], c = B_.tooth[((i + 2u) & 63u) << 6 | ((j + 62u) & 63u)], d = B_.tooth[i << 6 | ((j + 1u) & 63u)];
                B_.tooth[i << 6 | j] = (uint8_t)((a + b * 2u + c * (k ? 2u : 1u) + d) / (k ? 6u : 5u));
            }
    for (i = 0; i < 64u; i++)
        for (j = 0; j < 64u; j++) {
            const float a = (float)((i + j) & 63u) * (1.0f / 64.0f), s = 0.55f * sine(a * 7.0f + 0.10f * sine((float)i * (2.0f / 64.0f))) + 0.45f * sine(a * 16.0f);
            B_.tooth[i << 6 | j] = (uint8_t)(int32_t)fm_clampf(5.6f + 1.7f * s + ((float)B_.tooth[i << 6 | j] - 127.0f) * 0.095f, 0.0f, 11.0f);
        }
    for (i = 0; i < 64u; i++)                        /* (a shaky line, not a torn one) */
        B_.wob[i] = (int8_t)((B_.wob[i] * 2 + B_.wob[(i + 1u) & 63u] + B_.wob[(i + 63u) & 63u]) / 4);
    B_.phase = T_EMPTY;
    B_.t = 0.0f;
    B_.wait = span_(5.2f, 15.0f);
    B_.x = 400.0f;
    B_.turn = unit();
    B_.curl = B_.curl_to = 0.05f + 0.5f * F.curl;
    B_.odd = tdice(5u);
    B_.quiet = tdice(4u);
    for (i = 0; i < 3u; i++)
        B_.poster[i] = (uint8_t)((i ? tdice(8u) : 0u) | tdice(6u) << 3);
    K.make = 90;
}
static COLD_FN void tube_make(uint32_t n)            /* (they have been coming and going for a while: so much of it) */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        walkers_on(0.4f);
        wearing(0.4f);
        if (!(i & 7u))
            enter();
    }
}
static COLD_FN void tube_now(void)
{
    uint32_t i;
    i = tdice(5u);                                   /* and there may be a train in already, or one that is just going */
    if (i > 2u) {
        tube_changes();
        B_.x = TUBE_AT;
        B_.open = 1.0f;
        B_.phase = T_BUSY;
        B_.t = i == 3u ? span_(0.0f, 5.0f) : 12.0f;
        if (i == 4u) {
            B_.phase = T_SHUT;
            B_.t = 0.0f;
        }
    }
}
static OWN_FN void station(const view_t *v, float dt)
{
    const float pace = fm_clampf(v->pace, 0.7f, 1.6f), step = dt * pace;
    uint32_t i, k;
    int32_t x, y;
    mark_t q;
    B_.t += step;
    B_.boil += dt * 4.5f;
    while (B_.boil >= 1.0f) {
        B_.boil -= 1.0f;
        B_.hand = (B_.hand + 1u) & 63u;
    }
    while (snail_mark(&q))                           /* (a note: somebody who was only standing there goes for a little walk) */
        if (B_.walk[(uint32_t)(q.x + 128) % NWALK].state == H_WAIT && B_.phase == T_EMPTY) {
            walker_t *b = &B_.walk[(uint32_t)(q.x + 128) % NWALK];
            b->state = H_COME;
            b->tx = fm_clampf(b->x + 34.0f * both(), 12.0f, 228.0f);
            b->ty = fm_clampf(b->y + 12.0f * both(), EDGE + 16.0f, EDGE + 50.0f);
        }
    /* the train */
    B_.v = 0.0f;
    if (B_.phase == T_EMPTY) {
        B_.come -= step;
        if (B_.come <= 0.0f && B_.t < B_.wait) {     /* people come down to wait */
            B_.come = span_(1.2f, 3.4f);
            enter();
        }
        if (B_.t > B_.wait - 5.0f && B_.t - step <= B_.wait - 5.0f)
            snail_leaf(11u, 11.0f);                  /* (it can be heard before it can be seen) */
        if (B_.t > B_.wait) {
            B_.phase = T_IN;
            B_.t = 0.0f;
        }
    } else if (B_.phase == T_IN) {
        const float u = fm_minf(1.0f, B_.t * (1.0f / 6.0f)), w = 1.0f - u;
        B_.x = TUBE_AT + 330.0f * w * w * (0.35f + 0.65f * w);
        B_.v = 330.0f * w * (0.7f + 1.95f * w) * (1.0f / 6.0f) * pace;
        if (u >= 1.0f) {
            tube_changes();
            snail_leaf(12u, 14.0f);
            B_.phase = T_OPEN;
            B_.t = 0.0f;
        }
    } else if (B_.phase == T_OPEN) {
        B_.open = soft_(B_.t * 0.7f - 0.4f);
        if (B_.open >= 1.0f) {
            B_.phase = T_BUSY;
            B_.t = 0.0f;
            for (i = 0; i < 6u; i++) {               /* who gets off here */
                walker_t *b = tdice(5u) ? walker() : 0;
                if (b) {
                    b->state = H_ALIGHT;
                    b->x = b->tx = door_at(i & 1u) + 9.0f * both();
                    b->y = EDGE + 2.0f;
                    b->ty = EDGE + 26.0f;
                    b->wait = 0.2f + 4.0f * unit();
                }
            }
        }
    } else if (B_.phase == T_BUSY) {
        if ((B_.t > 10.0f && !B_.busy) || B_.t > 22.0f) {
            B_.phase = T_SHUT;
            B_.t = 0.0f;
        }
    } else if (B_.phase == T_SHUT) {
        B_.open = 1.0f - soft_(B_.t * 0.7f - 0.5f);
        if (B_.t > 3.6f) {
            snail_leaf(13u, 7.5f);
            B_.phase = T_OUT;
            B_.t = 0.0f;
        }
    } else {
        const float u = B_.t * (1.0f / 7.0f);
        B_.x = TUBE_AT - 720.0f * u * u * (0.45f + 0.55f * u);
        B_.v = 720.0f * u * (0.9f + 1.65f * u) * (1.0f / 7.0f) * pace;
        if (u >= 1.0f) {
            B_.x = 400.0f;
            B_.phase = T_EMPTY;
            snail_leaf(10u, 20.0f);
            B_.t = 0.0f;
            B_.wait = span_(11.0f, 19.0f);
            B_.come = 1.0f;
            if (tdice(3u) == 0u && B_.loose <= 0.0f)
                B_.loose = 0.001f;
        }
    }
    walkers_on(step);
    wearing(step);
    ease(&B_.curl, B_.curl_to, dt * 0.12f);
    B_.turn += dt * 0.002f;
    if (B_.loose > 0.0f) {
        B_.loose += dt * 0.006f;
        if (B_.loose > 1.1f)
            B_.loose = 0.0f;
    }
    /* the colours */
    for (i = 0; i < NCRAYON; i++)
        for (k = 0; k < 8u; k++) {
            const uint8_t *w = i < C_BODY ? WAX[i] : QUIET_[B_.quiet][i - C_BODY];
            const float l = fm_minf(1.0f, K.lit * 1.08f), a = i ? 0.22f + 0.78f * (float)k * (1.0f / 7.0f) : 1.0f, on = i && i < C_BODY ? 0.75f : 0.0f;         /* (light on the paper they are light on the floor: what is trodden there wears away into it) */
            const float under[3] = {(float)WAX[0][0] + ((float)QUIET_[B_.quiet][6][0] * l - (float)WAX[0][0]) * on, (float)WAX[0][1] + ((float)QUIET_[B_.quiet][6][1] * l - (float)WAX[0][1]) * on, (float)WAX[0][2] + ((float)QUIET_[B_.quiet][6][2] * l - (float)WAX[0][2]) * on};
            const float r = under[0] + ((float)w[0] * l - under[0]) * a, g = under[1] + ((float)w[1] * l - under[1]) * a, b = under[2] + ((float)w[2] * l - under[2]) * a;
            B_.lut[i << 3 | k] = (uint16_t)swap((uint32_t)(int32_t)(fm_maxf(r, 0.0f) * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(fm_maxf(g, 0.0f) * (63.0f / 255.0f) + 0.5f) << 5 | (uint32_t)(int32_t)(fm_maxf(b, 0.0f) * (31.0f / 255.0f) + 0.5f));
        }
    /* and it is drawn */
    wipe();
    tube_over();
    if (B_.x > 0.0f || B_.x < -480.0f)
        tube_wall();
    tube_train();
    B_.even = 0u;
    for (y = (int32_t)EDGE; y < W; y++)                                             /* the platform */
        for (x = 0; x < W; x++)                      /* (hardly any grain in it: it is what is on it that is to be seen) */
            fb[y * W + x] = (uint8_t)(C_FLOOR << 3 | (4u + (B_.tooth[((uint32_t)y & 63u) << 6 | ((uint32_t)x & 63u)] >> 2)));
    for (y = (int32_t)EDGE; y < (int32_t)EDGE + 4; y++)
        span_of(0.0f, WF, y, C_BODY, 0, 0u);
    for (y = 0; y < (int32_t)FLOOR; y++) {                                          /* and what is on it */
        const uint8_t *p = B_.floor + y * W;
        uint8_t *o = fb + (y + (int32_t)EDGE) * W;
        for (x = 0; x < W; x++)
            if (p[x] & 7u)
                o[x] = p[x];
    }
    if (F.shade > 0.0f && F.p > 0.02f) {             /* the ones with no colour: bare paper. They come from the far end, a few more with every train, and not to the train */
        const float many = fm_minf(17.0f, 2.0f + 17.0f * F.p);
        for (i = 0; (float)i < many; i++) {
            static const float TO[2][2] = {{232.0f, 146.0f}, {118.0f, 236.0f}};
            const float a = (float)i * (1.0f / 16.0f), bend = 26.0f * sine(a * 0.5f), px_ = TO[0][0] + (TO[1][0] - TO[0][0]) * a - bend, py_ = TO[0][1] + (TO[1][1] - TO[0][1]) * a * (0.55f + 0.45f * a), side = i & 1u ? 1.0f : -1.0f;
            const float r = 1.8f, sc = r * (0.55f + 0.75f * (py_ - EDGE) * (1.0f / (float)FLOOR));
            bare(px_ + side * 2.4f * sc, py_ + side * 1.2f * sc, 0.375f - 0.10f * a, side, r, fm_minf(1.0f, many - (float)i));
        }
    }
}
static void tube_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const uint8_t *p = fb + y0 * W;
    int32_t i;
    for (i = rows * W; i; i--)
        *px++ = B_.lut[*p++];
}
#undef B_
