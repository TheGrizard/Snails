/* SPDX-License-Identifier: MPL-2.0 */
/* TUBE (part of look.c): an underground station, in wax crayon on black paper. (The owner's: "a London tube train drawn in crayon with multicoloured people getting in and off"; "you could have
 * snails in the maps or details on the pictures and have them shift and change".) A train comes, its doors open, people get off and people get on, it goes. It is all drawn again every
 * frame, and with a new hand five times a second, so it trembles as a drawn film does (its lines do; the wax itself
 * hardly: that flickered).
 *   What is on the wall over the line is only seen between trains; and while a train is in front of it something is changed. The map of the line curls, a little more each time, into a shell.
 *   Somebody at the end of the platform was never coloured in. They don't get on */
#define B_ M.tube
#define NBODY 14u
enum { C_PAPER, C_RED, C_ORANGE, C_YELLOW, C_LIME, C_GREEN, C_TEAL, C_SKY, C_BLUE, C_VIOLET, C_PINK, C_ROSE, C_BROWN, C_CREAM, C_GREY, C_WHITE, C_NAVY, C_BRICK, C_SAND, C_MINT, C_LILAC, C_MOSS, C_SLATE, C_PEACH, NCRAYON };
static const uint8_t WAX[NCRAYON][3] = {
    {13, 13, 19}, {226, 48, 44}, {242, 124, 34}, {246, 204, 52}, {168, 214, 62}, {46, 160, 84}, {36, 168, 168}, {92, 180, 234}, {48, 92, 214}, {130, 74, 206}, {240, 110, 178}, {224, 70, 120},
    {138, 84, 48}, {236, 222, 184}, {140, 142, 152}, {244, 242, 236}, {34, 46, 104}, {166, 66, 48}, {214, 176, 112}, {146, 222, 184}, {190, 158, 232}, {102, 122, 58}, {74, 82, 104}, {248, 178, 138}};
enum { T_EMPTY, T_IN, T_OPEN, T_BUSY, T_SHUT, T_OUT };
enum { H_NONE, H_COME, H_WAIT, H_BOARD, H_ABOARD, H_ALIGHT, H_GO };
#define DOORS 130.0f                                 /* so far from one pair to the next */
#define FEET 206.0f                                  /* where people stand; and the edge of the platform */
#define EDGE 172.0f
static uint32_t tdice(uint32_t n) { return (rnd() >> 9) % n; }
static inline void wax(int32_t x, int32_t y, uint32_t c, int32_t ox, uint32_t light)       /* one dot of it: there is only wax where the paper stands up. light: how lightly, 0..7 */
{
    if ((uint32_t)x < LOOK_W && (uint32_t)y < LOOK_W) {
        const uint32_t v = B_.tooth[(((uint32_t)y + B_.hand) & 63u) << 6 | (((uint32_t)(x - ox) - B_.hand) & 63u)];
        if (v > light)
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
    t = B_.tooth + ((((uint32_t)y + B_.hand) & 63u) << 6);
    p = fb + y * W + a;
    u = (uint32_t)(a - ox) - B_.hand;
    for (; a < b; a++, p++, u++) {
        const uint32_t v = t[u & 63u];
        if (v > light)
            *p = (uint8_t)(c << 3 | (v - light > 7u ? 7u : v - light));
    }
}
static void block_(float x0, float y0, float x1, float y1, uint32_t c, float ox, uint32_t light)
{
    int32_t y, a = (int32_t)(y0 + 1000.5f) - 1000, b = (int32_t)(y1 + 1000.5f) - 1000;
    if (x1 < -2.0f || x0 > WF + 2.0f)
        return;
    for (y = a < 0 ? 0 : a; y < b && y < W; y++)
        span_of(x0 + hand(y - a + (int32_t)c, 1.2f), x1 + hand(y - a + 31, 1.2f), y, c, (int32_t)ox, light);
}
static void blob_(float cx, float cy, float rx, float ry, uint32_t c, float ox, uint32_t light)
{
    int32_t y;
    const int32_t a = (int32_t)(cy - ry), b = (int32_t)(cy + ry) + 1;
    for (y = a < 0 ? 0 : a; y <= b && y < W; y++) {
        const float d = ((float)y + 0.5f - cy) / ry, w = rx * fm_sqrtf(fm_maxf(0.0f, 1.0f - d * d));
        if (w > 0.3f)
            span_of(cx - w + hand(y * 3 + (int32_t)c, 0.9f), cx + w + hand(y * 3 + 40, 0.9f), y, c, (int32_t)ox, light);
    }
}
static void line_(float ax, float ay, float bx, float by, float w, uint32_t c, float ox, uint32_t light)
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
/* a snail: its shell so large, looking left (-1) or right */
static void snail_(float x, float y, float r, float way, uint32_t c, uint32_t body, uint32_t light)
{
    float px = 0.0f, py = 0.0f;
    uint32_t i;
    line_(x - 1.5f * r * way, y + r, x + 1.5f * r * way, y + r, fm_maxf(1.0f, 0.36f * r), body, x, light);
    line_(x + 1.45f * r * way, y + r, x + 1.75f * r * way, y - 0.1f * r, fm_maxf(1.0f, 0.26f * r), body, x, light);
    line_(x + 1.6f * r * way, y + 0.2f * r, x + 2.05f * r * way, y - 0.5f * r, 1.0f, body, x, light);
    for (i = 0; i <= 26u; i++) {                     /* wound outwards */
        const float a = (float)i * (1.0f / 26.0f), t = 2.35f * a, q = r * (0.06f + 0.94f * a);
        const float nx = x - way * q * cosine(t), ny = y + 0.05f * r - q * sine(t);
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
    block_(0.0f, 0.0f, WF, 26.0f, C_SLATE, 0.0f, 3u);                               /* overhead */
    for (i = 0; i < 6; i++)
        line_(0.0f, 5.0f + 4.0f * (float)i, WF, 5.0f + 4.0f * (float)i, 1.0f, C_GREY, 7.0f * (float)i, 3u);
    block_(0.0f, 26.0f, WF, 34.0f, B_.line, 0.0f, 0u);
    block_(0.0f, 34.0f, WF, 56.0f, C_CREAM, 0.0f, 5u);
}
static void tube_wall(void)
{
    static const float AT[4] = {26.0f, 90.0f, 0.0f, 213.0f};
    int32_t i;
    block_(0.0f, 55.0f, WF, 146.0f, C_CREAM, 0.0f, 5u);                             /* tiles, that somebody got tired of colouring */
    for (i = 0; i < 8; i++)
        line_(0.0f, 41.0f + 15.0f * (float)i, WF, 41.0f + 15.0f * (float)i, 1.0f, C_SAND, 0.0f, 4u);
    for (i = 0; i < 11; i++)
        line_(9.0f + 24.0f * (float)i, 34.0f, 9.0f + 24.0f * (float)i, 146.0f, 1.0f, C_SAND, 0.0f, 4u);
    block_(0.0f, 146.0f, WF, EDGE, C_BROWN, 0.0f, 5u);                              /* the line */
    line_(0.0f, 158.0f, WF, 158.0f, 2.0f, C_GREY, 0.0f, 1u);
    line_(0.0f, 166.0f, WF, 166.0f, 2.0f, C_GREY, 9.0f, 1u);
    for (i = 0; i < 3; i++)
        tube_poster((uint32_t)i, AT[i == 2 ? 3 : i]);
    tube_map(151.0f, 92.0f, 68.0f, 62.0f);
    if (B_.loose > 0.0f)                             /* and one that has got off its poster */
        snail_(28.0f + 200.0f * B_.loose, 141.0f, 6.0f, 1.0f, C_PINK, C_MINT, 0u);
}
/* ----------------------------------------------------------- the people --- */
static void body_(float x, float y, float size, const tbody_t *b, float step, uint32_t light)
{
    const float h = size, lean = 1.2f * sine(step * 2.0f), s = b->walk * sine(step), top = y - h, hip = y - 0.42f * h, neck = y - 0.80f * h, w = 0.145f * h * (0.85f + 0.10f * (float)(b->look & 3u)), ox = x;
    if (b->look & 4u) {                              /* a skirt */
        int32_t i;
        for (i = 0; i < (int32_t)(0.20f * h); i++)
            span_of(x - w * 0.8f - (float)i * 0.32f, x + w * 0.8f + (float)i * 0.32f, (int32_t)(hip + (float)i), b->coat, (int32_t)ox, light);
    }
    line_(x - 0.05f * h, hip, x - 0.05f * h + 0.16f * h * s, y, fm_maxf(2.0f, 0.075f * h), b->legs, ox, light);
    line_(x + 0.05f * h, hip, x + 0.05f * h - 0.16f * h * s, y, fm_maxf(2.0f, 0.075f * h), b->legs, ox, light);
    {
        int32_t i;
        const int32_t n = (int32_t)(hip - neck) + 1;
        for (i = 0; i < n; i++) {
            const float a = (float)i / (float)n;
            span_of(x - w * (0.72f + 0.34f * a) + lean * (1.0f - a) + hand(i + b->coat, 0.9f), x + w * (0.72f + 0.34f * a) + lean * (1.0f - a) + hand(i + 30, 0.9f), (int32_t)neck + i, b->coat, (int32_t)ox, light);
        }
    }
    line_(x - w * 0.8f + lean, neck + 0.05f * h, x - w * 1.15f - 0.10f * h * s, hip + 0.02f * h, fm_maxf(2.0f, 0.055f * h), b->sleeve, ox, light);
    line_(x + w * 0.8f + lean, neck + 0.05f * h, x + w * 1.15f + 0.10f * h * s, hip + 0.02f * h, fm_maxf(2.0f, 0.055f * h), b->sleeve, ox, light);
    if (b->look & 8u)                                /* a bag */
        block_(x + w * 1.0f + 0.10f * h * s, hip, x + w * 1.0f + 0.10f * h * s + 0.15f * h, hip + 0.15f * h, b->bag, ox, light);
    blob_(x + lean * 1.3f, top + 0.095f * h, 0.085f * h, 0.105f * h, b->skin, ox, light);
    if (b->look & 16u) {                             /* a hat; or hair */
        block_(x + lean * 1.3f - 0.13f * h, top + 0.015f * h, x + lean * 1.3f + 0.13f * h, top + 0.045f * h, b->hair, ox, light);
        block_(x + lean * 1.3f - 0.075f * h, top - 0.055f * h, x + lean * 1.3f + 0.075f * h, top + 0.03f * h, b->hair, ox, light);
    } else {
        blob_(x + lean * 1.3f, top + 0.035f * h, 0.095f * h, 0.055f * h, b->hair, ox, light);
        if (b->look & 32u)
            block_(x + lean * 1.3f - 0.10f * h, top + 0.03f * h, x + lean * 1.3f - 0.05f * h, top + 0.20f * h, b->hair, ox, light);
    }
}
static void dressed(tbody_t *b)
{
    static const uint8_t BRIGHT[18] = {C_RED, C_ORANGE, C_YELLOW, C_LIME, C_GREEN, C_TEAL, C_SKY, C_BLUE, C_VIOLET, C_PINK, C_ROSE, C_MINT, C_LILAC, C_PEACH, C_BRICK, C_CREAM, C_BROWN, C_SAND};
    b->coat = BRIGHT[tdice(15u)];
    b->legs = BRIGHT[tdice(18u)];
    b->skin = BRIGHT[tdice(18u)];                    /* (as anybody with a box of crayons would) */
    b->hair = BRIGHT[tdice(18u)];
    b->bag = BRIGHT[tdice(15u)];
    b->sleeve = tdice(3u) ? b->coat : BRIGHT[tdice(15u)];
    b->look = (uint8_t)tdice(64u);
    if (b->hair == b->skin)
        b->hair = b->skin == C_BROWN ? C_YELLOW : C_BROWN;
    b->tall = (uint8_t)(58u + tdice(17u));
    b->step = unit();
    b->walk = 0.0f;
    b->wait = 0.0f;
    b->pace = span_(20.0f, 34.0f);
}
static tbody_t *somebody_(void)
{
    uint32_t i;
    for (i = 0; i < NBODY; i++)
        if (!B_.body[i].state) {
            dressed(&B_.body[i]);
            return &B_.body[i];
        }
    return 0;
}
static float door_at(uint32_t k) { return 55.0f + DOORS * (float)k; }          /* (when it stands) */
static int go_to(tbody_t *b, float dt)
{
    const float dx = b->tx - b->x, dy = b->ty - b->y, d = fm_sqrtf(dx * dx + dy * dy * 1.5f), v = b->pace * dt;
    ease(&b->walk, d > 1.0f ? 1.0f : 0.0f, dt * 5.0f);
    if (d <= v || d < 0.5f) {
        b->x = b->tx;
        b->y = b->ty;
        return 1;
    }
    b->x += dx / d * v;
    b->y += dy / d * v;
    b->step += v * 0.028f;
    b->step -= fm_floorf(b->step);
    return 0;
}
static void people_on(float dt)
{
    uint32_t i, busy = 0u;
    for (i = 0; i < NBODY; i++) {
        tbody_t *b = &B_.body[i];
        if (!b->state)
            continue;
        if (b->state == H_ABOARD) {
            if (B_.phase == T_EMPTY)
                b->state = H_NONE;
            continue;
        }
        if (b->wait > 0.0f) {
            b->wait -= dt;
            ease(&b->walk, 0.0f, dt * 5.0f);
            busy += b->state == H_ALIGHT || b->state == H_BOARD;
            continue;
        }
        if (b->state == H_WAIT) {
            if (B_.phase == T_BUSY && B_.t > 2.0f) {
                const uint32_t k = fm_fabsf(b->x - door_at(0u)) < fm_fabsf(b->x - door_at(1u)) ? 0u : 1u;
                b->state = H_BOARD;
                b->door = (uint8_t)k;
                b->tx = door_at(k) + 7.0f * both();
                b->ty = EDGE + 7.0f;
                b->wait = 4.0f * unit();
            }
            ease(&b->walk, 0.0f, dt * 5.0f);
            continue;
        }
        if (!go_to(b, dt)) {
            busy += b->state == H_BOARD || (b->state == H_ALIGHT && b->y < EDGE + 9.0f);
            continue;
        }
        if (b->state == H_COME)
            b->state = H_WAIT;
        else if (b->state == H_BOARD) {
            if (b->ty > EDGE)
                b->ty = EDGE - 9.0f, busy++;         /* up, and in */
            else
                b->state = H_ABOARD;
        } else if (b->state == H_ALIGHT) {           /* out: and away */
            if (b->ty < EDGE + 9.0f) {
                b->ty = EDGE + 10.0f;
                busy++;
            } else {
                b->state = H_GO;
                b->tx = unit() < 0.5f ? -24.0f : WF + 24.0f;
                b->ty = FEET + 14.0f * both() + 4.0f;
            }
        } else if (b->state == H_GO)
            b->state = H_NONE;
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
    block_(x0 + 8.0f, 47.0f, x1, 54.0f, C_GREY, 0.0f, 0u);
    block_(x0, 53.0f, x1, 132.0f, C_WHITE, 0.0f, 0u);
    block_(x0, 132.0f, x1, 160.0f, C_BLUE, 0.0f, 0u);
    block_(x0 + 4.0f, 160.0f, x1, 168.0f, C_SLATE, 0.0f, 0u);
    block_(x0, 53.0f, x1, 58.0f, C_RED, 0.0f, 0u);
    if (fast > 0.02f)
        for (k = 0; k < 7; k++)
            line_(fm_maxf(x0, -4.0f), 66.0f + 9.0f * (float)k, fm_minf(x1, WF + 4.0f), 66.0f + 9.0f * (float)k, 3.0f, k & 1 ? C_SKY : C_GREY, 0.0f, 6u - (uint32_t)(int32_t)(5.0f * fast));
    if (thin >= 7u)
        return;
    for (k = 0; k < 6; k++) {                        /* a pair of doors, and the windows after it */
        const float d = x0 + 55.0f + DOORS * (float)k, a = d + 26.0f;
        if (d < -140.0f || d > WF + 30.0f)
            continue;
        for (i = 0; i < 2u; i++) {
            const float w = a + 39.5f * (float)i;
            block_(w, 72.0f, w + 35.0f, 112.0f, C_NAVY, 0.0f, thin);
            block_(w, 72.0f, w + 35.0f, 78.0f, C_YELLOW, 0.0f, thin + 2u);
        }
        block_(d - 19.0f, 62.0f, d + 19.0f, 158.0f, C_PAPER, 0.0f, thin);            /* what is behind them */
        block_(d - 18.0f, 63.0f, d + 18.0f, 158.0f, C_YELLOW, 0.0f, thin + 3u);
        line_(d - 6.0f, 64.0f, d - 6.0f, 156.0f, 2.0f, C_ORANGE, 0.0f, thin + 1u);
    }
    for (i = 0; i < NBODY; i++) {                    /* who is in it */
        const tbody_t *b = &B_.body[i];
        if (b->state == H_ABOARD || (b->state == H_ALIGHT && b->y < EDGE + 2.0f && b->ty < EDGE + 9.0f) || (b->state == H_BOARD && b->ty < EDGE && b->y < EDGE + 2.0f))
            body_(b->x + (b->state == H_ABOARD || B_.phase < T_BUSY ? B_.x - TUBE_AT : 0.0f), b->y - 7.0f, (float)b->tall, b, b->step, thin);
    }
    for (k = 0; k < 6; k++) {
        const float d = x0 + 55.0f + DOORS * (float)k, a = d + 26.0f;
        if (d < -140.0f || d > WF + 30.0f)
            continue;
        for (i = 0; i < 2u; i++) {                   /* heads, in the windows; not the same ones as last time */
            const float w = a + 39.5f * (float)i;
            const uint32_t id = (uint32_t)k * 2u + i, f = (B_.faces * 2654435769u + id * 1640531527u) >> 9;
            if (f & 3u) {
                blob_(w + 11.0f + (float)(f >> 4 & 7u), 97.0f, 6.0f, 7.5f, C_RED + (f >> 8) % 11u, 0.0f, thin);
                blob_(w + 11.0f + (float)(f >> 4 & 7u), 91.0f, 6.5f, 3.5f, C_RED + (f >> 13) % 12u, 0.0f, thin);
                block_(w + 3.0f + (float)(f >> 4 & 7u), 104.0f, w + 19.0f + (float)(f >> 4 & 7u), 112.0f, C_RED + (f >> 17) % 11u, 0.0f, thin);
            }
            line_(w, 112.0f, w + 35.0f, 112.0f, 2.0f, C_GREY, 0.0f, thin);
        }
        for (i = 0; i < 2u; i++) {                   /* the doors: red */
            const float e = i ? d + o : d - 18.0f - o;
            block_(e, 62.0f, e + 18.0f, 158.0f, C_RED, 0.0f, thin);
            block_(e + 4.0f, 72.0f, e + 14.0f, 112.0f, C_NAVY, 0.0f, thin);
        }
        line_(d - 20.0f, 60.0f, d + 20.0f, 60.0f, 2.0f, C_BRICK, 0.0f, thin);
    }
    if (x0 > -40.0f)                                 /* its face */
        block_(x0, 66.0f, x0 + 9.0f, 150.0f, C_YELLOW, 0.0f, 0u);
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
    B_.faces++;
}
static void tube_born(void)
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
    B_.wait = 6.0f;
    B_.x = 400.0f;
    B_.turn = unit();
    B_.curl = B_.curl_to = 0.05f + 0.5f * F.curl;
    B_.odd = tdice(5u);
    B_.faces = rnd();
    B_.line = C_RED + tdice(9u);
    B_.who = 0.0f;
    for (i = 0; i < 3u; i++)
        B_.poster[i] = (uint8_t)((i ? tdice(8u) : 0u) | tdice(6u) << 3);
    for (i = 0; i < 3u + tdice(3u); i++) {
        tbody_t *b = somebody_();
        if (b) {
            b->state = H_WAIT;
            b->x = b->tx = 24.0f + 190.0f * unit();
            b->y = b->ty = FEET + 13.0f * both();
        }
    }
}
static void station(const view_t *v, float dt)
{
    const float pace = fm_clampf(v->pace, 0.7f, 1.6f), step = dt * pace;
    uint32_t i, k, order[NBODY], n = 0u;
    int32_t y;
    mark_t q;
    B_.t += step;
    B_.boil += dt * 4.5f;
    while (B_.boil >= 1.0f) {
        B_.boil -= 1.0f;
        B_.hand = (B_.hand + 1u) & 63u;
    }
    while (snail_mark(&q))                           /* (a note: somebody shifts from one foot to the other) */
        B_.body[(uint32_t)(q.x + 128) % NBODY].walk = fm_maxf(B_.body[(uint32_t)(q.x + 128) % NBODY].walk, 0.35f);
    /* the train */
    B_.v = 0.0f;
    if (B_.phase == T_EMPTY) {
        B_.come -= step;
        if (B_.come <= 0.0f && B_.t < B_.wait) {     /* people come down to wait */
            tbody_t *b = somebody_();
            B_.come = span_(1.6f, 4.5f);
            if (b) {
                b->state = H_COME;
                b->x = unit() < 0.5f ? -22.0f : WF + 22.0f;
                b->y = b->ty = FEET + 14.0f * both();
                b->tx = 20.0f + 200.0f * unit();
                b->pace = span_(20.0f, 34.0f);
                b->wait = 0.0f;
            }
        }
        if (B_.t > B_.wait) {
            B_.phase = T_IN;
            B_.t = 0.0f;
            for (i = 0; i < 5u; i++) {               /* who is on it, and wants to get off here */
                tbody_t *b = tdice(4u) ? somebody_() : 0;
                if (b) {
                    b->state = H_ALIGHT;
                    b->x = b->tx = door_at(i & 1u) + 8.0f * both();
                    b->y = EDGE - 9.0f;
                    b->ty = EDGE - 9.0f;
                    b->pace = span_(20.0f, 32.0f);
                    b->wait = 999.0f;
                }
            }
        }
    } else if (B_.phase == T_IN) {
        const float u = fm_minf(1.0f, B_.t * (1.0f / 6.0f)), w = 1.0f - u;
        B_.x = TUBE_AT + 330.0f * w * w * (0.35f + 0.65f * w);
        B_.v = 330.0f * w * (0.7f + 1.95f * w) * (1.0f / 6.0f) * pace;
        if (u >= 1.0f) {
            tube_changes();
            B_.phase = T_OPEN;
            B_.t = 0.0f;
        }
    } else if (B_.phase == T_OPEN) {
        B_.open = soft_(B_.t * 0.7f - 0.4f);
        if (B_.open >= 1.0f) {
            B_.phase = T_BUSY;
            B_.t = 0.0f;
            for (i = 0; i < NBODY; i++)
                if (B_.body[i].state == H_ALIGHT)
                    B_.body[i].wait = 0.3f + 2.6f * unit();
        }
    } else if (B_.phase == T_BUSY) {
        if ((B_.t > 9.0f && !B_.busy) || B_.t > 24.0f) {
            B_.phase = T_SHUT;
            B_.t = 0.0f;
        }
    } else if (B_.phase == T_SHUT) {
        B_.open = 1.0f - soft_(B_.t * 0.7f - 0.5f);
        if (B_.t > 3.6f) {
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
            B_.t = 0.0f;
            B_.wait = span_(11.0f, 19.0f);
            B_.come = 1.0f;
            if (tdice(3u) == 0u && B_.loose <= 0.0f)
                B_.loose = 0.001f;
        }
    }
    people_on(step);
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
            const float l = fm_minf(1.0f, K.lit * 1.08f), a = i ? 0.22f + 0.78f * (float)k * (1.0f / 7.0f) : 1.0f;
            const float r = (float)WAX[0][0] + ((float)WAX[i][0] * l - (float)WAX[0][0]) * a, g = (float)WAX[0][1] + ((float)WAX[i][1] * l - (float)WAX[0][1]) * a, b = (float)WAX[0][2] + ((float)WAX[i][2] * l - (float)WAX[0][2]) * a;
            B_.lut[i << 3 | k] = (uint16_t)swap((uint32_t)(int32_t)(fm_maxf(r, 0.0f) * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(fm_maxf(g, 0.0f) * (63.0f / 255.0f) + 0.5f) << 5 | (uint32_t)(int32_t)(fm_maxf(b, 0.0f) * (31.0f / 255.0f) + 0.5f));
        }
    /* and it is drawn */
    wipe();
    tube_over();
    if (B_.x > 0.0f || B_.x < -480.0f)
        tube_wall();
    tube_train();
    block_(0.0f, EDGE, WF, 240.0f, C_SLATE, 0.0f, 3u);                              /* the platform */
    block_(0.0f, EDGE, WF, EDGE + 4.0f, C_WHITE, 0.0f, 0u);
    line_(0.0f, EDGE + 11.0f, WF, EDGE + 11.0f, 3.0f, C_YELLOW, 0.0f, 1u);
    for (i = 0; i < NBODY; i++) {                    /* people: the furthest first */
        const tbody_t *b = &B_.body[i];
        if (!b->state || b->state == H_ABOARD || (b->state == H_ALIGHT && b->ty < EDGE + 9.0f) || (b->state == H_BOARD && b->ty < EDGE && b->y < EDGE + 2.0f))
            continue;
        for (k = n++; k && B_.body[order[k - 1u]].y > b->y; k--)
            order[k] = order[k - 1u];
        order[k] = i;
    }
    if (F.shade > 0.0f) {                            /* the one that nobody coloured in: bare paper, and a line round it. Each train, a little nearer */
        tbody_t b = {0};
        const float x = 226.0f - 96.0f * fm_minf(1.0f, F.p), h = 60.0f + 14.0f * F.p;
        b.coat = b.legs = b.skin = b.hair = b.sleeve = b.bag = C_GREY;
        b.look = 1u;
        body_(x - 1.6f, EDGE + 27.0f, h, &b, 0.0f, 3u);
        body_(x + 1.6f, EDGE + 27.0f, h, &b, 0.0f, 3u);
        body_(x, EDGE + 25.6f, h, &b, 0.0f, 3u);
        b.coat = b.legs = b.skin = b.hair = b.sleeve = b.bag = C_PAPER;
        for (y = 0; y < 3; y++) {
            B_.hand += 9u;
            body_(x, EDGE + 27.0f, h - 1.0f, &b, 0.0f, 0u);
        }
        B_.hand = (B_.hand - 27u) & 63u;
    }
    for (i = 0; i < n; i++) {
        const tbody_t *b = &B_.body[order[i]];
        body_(b->x, b->y, (float)b->tall * (0.80f + 0.20f * fm_clampf((b->y - EDGE) * (1.0f / 40.0f), 0.0f, 1.2f)), b, b->step, 0u);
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
