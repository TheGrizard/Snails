/* SPDX-License-Identifier: MPL-2.0 */
/* ALOFT (part of look.c): straight down, from very high up; the top of the screen is forwards. (The owner's: "what you would see if you strapped a camera under a
 * passenger aircraft flying over fields and mountains and lakes and rivers ... as if the top of the screen is forwards".)
 *
 * The country has no end and is not kept anywhere: what is at a place is worked out from where it is, a row at a time as it comes over the top of the screen, and
 * then only moves down. So it can take its time over each row: how high the land lies, cut by its rivers; what the sun does to that; snow, rock, heath, woods;
 * and where it is low and level, fields, each dealt out of a larger one, with hedges, lanes and villages. A dot is a material (16) and a light (16): what colour that is
 * depends on the time of day, which goes round, slowly: at night the villages are lit. Under us, nearer than the ground and so faster, clouds, and their shadows */
#define A M.aloft
enum { DEEP, SHOAL, SHORE, GRASS, MEADOW, WHEAT, PLOUGH, CROP, RAPE, TREES, HEATH, ROCK, SNOW, LANE, ROOFS, HEDGE };
static const uint8_t LAND[16][3] = {
    {16, 44, 70}, {40, 88, 102}, {172, 160, 124}, {86, 122, 58}, {124, 148, 74}, {194, 168, 96}, {124, 92, 64}, {66, 112, 56},
    {190, 176, 62}, {34, 60, 40}, {110, 98, 74}, {126, 118, 110}, {196, 206, 218}, {170, 164, 150}, {150, 100, 82}, {44, 66, 38},
};
#define AG 63                                       /* the clouds: every four dots */
static uint32_t ahash(int32_t x, int32_t y, uint32_t k)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + k * 2246822519u + K.seed;
    h = (h ^ h >> 13) * 1274126177u;
    return h ^ h >> 16;
}
/* a smooth unevenness, 0..1, whose hills are `size` dots across */
static float anoise(float x, float y, uint32_t k)
{
    float fx = fm_floorf(x), fy = fm_floorf(y), u = x - fx, w = y - fy, a, b;
    int32_t i = (int32_t)fx, j = (int32_t)fy;
    u = smooth_(u);
    w = smooth_(w);
    a = (float)(ahash(i, j, k) >> 16) + ((float)(ahash(i + 1, j, k) >> 16) - (float)(ahash(i, j, k) >> 16)) * u;
    b = (float)(ahash(i, j + 1, k) >> 16) + ((float)(ahash(i + 1, j + 1, k) >> 16) - (float)(ahash(i, j + 1, k) >> 16)) * u;
    return (a + (b - a) * w) * (1.0f / 65535.0f);
}
/* how high it is there (0 the water .. 1 and more, the tops); how far the nearest river is, in its own measure; how wild the country is */
static float ahigh(float x, float y, float *river, float *wild)
{
    float broad = 0.65f * anoise(x * (1.0f / 390.0f), y * (1.0f / 390.0f), 1u) + 0.35f * anoise(x * (1.0f / 170.0f), y * (1.0f / 170.0f), 2u), m = smooth_(fm_clampf((broad - 0.47f) * 5.0f, 0.0f, 1.0f)), h, r, v, a, wx, wy, top = 0.0f, amp = 0.60f, was = 1.0f, f = 1.0f / 68.0f;
    uint32_t i;
    h = 0.30f + 0.17f * (anoise(x * (1.0f / 74.0f), y * (1.0f / 74.0f), 3u) - 0.5f) + 0.07f * (anoise(x * (1.0f / 27.0f), y * (1.0f / 27.0f), 4u) - 0.5f);
    if (m > 0.01f) {
        const float ux = x + 34.0f * (anoise(x * (1.0f / 52.0f), y * (1.0f / 52.0f), 9u) - 0.5f), uy = y + 34.0f * (anoise(x * (1.0f / 52.0f), y * (1.0f / 52.0f), 10u) - 0.5f);         /* (nothing up here is straight) */
        for (i = 0; i < 5u; i++) {                   /* ridges, and on their sides smaller ones */
            float c = 0.80f, d = 0.60f, qx = ux * f, qy = uy * f;
            if (i & 1u) {                            /* (every other lot turned, so that they don't line up) */
                a = qx * c - qy * d;
                qy = qx * d + qy * c;
                qx = a;
            }
            a = 1.0f - fm_fabsf(2.0f * anoise(qx + 17.0f * (float)i, qy, 5u + i) - 1.0f) * 1.25f;
            a = fm_maxf(a, 0.0f);
            a = a * a * fm_minf(1.0f, 0.25f + was * 1.3f);
            was = a;
            top += a * amp;
            amp *= 0.54f;
            f *= 1.93f;
        }
        h += m * (0.05f + 0.80f * top + 0.42f * anoise(x * (1.0f / 120.0f), y * (1.0f / 120.0f), 16u));
    }
    wx = x + 26.0f * (anoise(x * (1.0f / 46.0f), y * (1.0f / 46.0f), 11u) - 0.5f);
    wy = y + 26.0f * (anoise(x * (1.0f / 46.0f), y * (1.0f / 46.0f), 12u) - 0.5f);
    r = 0.72f * anoise(wx * (1.0f / 210.0f), wy * (1.0f / 250.0f), 13u) + 0.28f * anoise(wx * (1.0f / 84.0f), wy * (1.0f / 84.0f), 14u);
    r = fm_fabsf(r - 0.5f);
    v = fm_clampf(r * (7.0f - 2.0f * m), 0.0f, 1.0f);                  /* (it has cut its valley) */
    h = 0.17f + (h - 0.17f) * (0.10f + 0.90f * v * (2.0f - v));
    a = anoise(x * (1.0f / 150.0f), y * (1.0f / 120.0f), 15u);           /* and here and there it lies so low that there is a lake */
    if (a < 0.30f)
        h -= (0.30f - a) * (1.1f - 0.5f * m) * (1.2f - 0.7f * v);
    *river = r;
    *wild = m;
    return h;
}
/* one field out of many: a square of land, turned as the land there is turned, and shared out four times */
static uint32_t afield(float x, float y, int32_t *light)
{
    float qx = x + 70.0f * (anoise(x * (1.0f / 95.0f), y * (1.0f / 95.0f), 19u) - 0.5f), qy = y + 70.0f * (anoise(x * (1.0f / 95.0f), y * (1.0f / 95.0f), 18u) - 0.5f);
    int32_t bx = (int32_t)fm_floorf(qx * (1.0f / 230.0f)), by = (int32_t)fm_floorf(qy * (1.0f / 230.0f)), cx, cy;
    float turn_ = (float)(ahash(bx, by, 20u) & 255u) * (0.25f / 255.0f), c = cosine(turn_), s = sine(turn_), u, v, eu, ev, e, wu = 58.0f, wv = 58.0f, d;
    uint32_t id, i;
    x -= 230.0f * (float)bx;
    y -= 230.0f * (float)by;
    x += 9.0f * (anoise(x * (1.0f / 60.0f), y * (1.0f / 60.0f), 21u) - 0.5f);
    y += 9.0f * (anoise(x * (1.0f / 60.0f), y * (1.0f / 60.0f), 22u) - 0.5f);
    u = (x * c + y * s) * (1.0f / 58.0f);
    v = (y * c - x * s) * (1.0f / 58.0f);
    cx = (int32_t)fm_floorf(u);
    cy = (int32_t)fm_floorf(v);
    u = (u - (float)cx) * wu;
    v = (v - (float)cy) * wv;
    cx += bx * 64;
    cy += by * 64;
    id = ahash(cx, cy, 23u);
    e = fm_minf(fm_minf(u, wu - u), fm_minf(v, wv - v));
    /* lanes, along some of its sides; and at some of the corners a village */
    if ((v < 1.1f && (ahash(cx, cy, 24u) & 3u) < 2u) || (u < 1.1f && (ahash(cx, cy, 25u) & 3u) < 2u)) {
        *light = 9;
        return LANE;
    }
    eu = u < 29.0f ? u : u - 58.0f;
    ev = v < 29.0f ? v : v - 58.0f;
    if (ahash(cx + (u >= 29.0f), cy + (v >= 29.0f), 26u) % 9u == 0u) {
        d = eu * eu + ev * ev;
        i = ahash((int32_t)(x * 0.5f), (int32_t)(y * 0.5f), 27u);
        if (d < 200.0f && (float)(i & 255u) > d * 0.95f + 40.0f) {
            *light = 5 + (int32_t)(i >> 9 & 7u);
            return (i >> 13 & 3u) ? ROOFS : LANE;
        }
        if (d < 200.0f && (i >> 16 & 1u)) {
            *light = 7;
            return TREES;
        }
    }
    for (i = 0; i < 4u && (wu > 17.0f || wv > 17.0f); i++) {
        float at = 0.30f + 0.40f * (float)(id >> 8 & 255u) * (1.0f / 255.0f);
        if (i && (id & 7u) == 0u)
            break;                                   /* (some are left large) */
        if (wu * (0.7f + 0.6f * (float)(id >> 16 & 255u) * (1.0f / 255.0f)) > wv) {
            at *= wu;
            e = fm_minf(e, fm_fabsf(u - at));
            if (u < at) { wu = at; id = umix(id + 1u); }
            else { u -= at; wu -= at; id = umix(id + 2u); }
        } else {
            at *= wv;
            e = fm_minf(e, fm_fabsf(v - at));
            if (v < at) { wv = at; id = umix(id + 3u); }
            else { v -= at; wv -= at; id = umix(id + 4u); }
        }
    }
    *light = 7 + (int32_t)(id >> 20 & 3u);
    if (e < 0.75f && (id >> 5 & 3u))
        return HEDGE;
    i = id >> 24 & 15u;
    if (i > 5u && ((int32_t)((id >> 12 & 1u ? u : v) * 0.5f) & 1))                                      /* (the way it is ploughed, or sown, or mown) */
        *light += 1;
    return i < 4u ? GRASS : i < 7u ? MEADOW : i < 10u ? WHEAT : i < 12u ? PLOUGH : i < 14u ? CROP : i == 14u ? RAPE : TREES;
}
/* a stretch of the next row */
static void arow(int32_t x0, int32_t x1)
{
    int32_t x, l;
    float y = (float)A.row;
    for (x = x0; x < x1; x++) {
        float river, wild, fx = (float)x + A.side, h = ahigh(fx, y, &river, &wild), dx, dy, s, n;
        uint32_t m, g = ahash(x + (int32_t)A.side, A.row, 30u);
        if (!x)
            A.left = ahigh(fx - 1.0f, y, &n, &s);
        dx = h - A.left;                             /* (up to the right, and up ahead) */
        dy = h - A.under[x];
        A.left = h;
        A.under[x] = h;
        s = 8.0f + (-dx * 0.75f - dy * 0.65f) * (wild > 0.4f ? 85.0f : 165.0f);                      /* the sun: behind us, on the left */
        n = (float)(g & 255u) * (1.0f / 255.0f) - 0.5f;
        if (h > 0.110f && river < 0.0075f + 0.0065f * (1.0f - wild) && h < 0.60f) {
            m = river < 0.0050f + 0.004f * (1.0f - wild) ? DEEP : SHOAL;
            s = 8.0f + n;
        } else if (h < 0.135f) {
            m = h < 0.095f ? DEEP : h < 0.128f ? SHOAL : SHORE;
            s = m == SHORE ? 9.0f + 2.0f * n : 6.5f + 30.0f * fm_maxf(h, 0.0f) + 0.8f * n;
        } else {
            float steep = fm_fabsf(dx) + fm_fabsf(dy), wood = 0.6f * anoise(fx * (1.0f / 34.0f), y * (1.0f / 34.0f), 31u) + 0.4f * anoise(fx * (1.0f / 11.0f), y * (1.0f / 11.0f), 32u), line = h + 0.16f * (wood - 0.5f) + 0.07f * n - (wild > 0.4f ? 1.6f * fm_maxf(0.0f, dx + dy) : 0.0f);         /* (snow lies longer where the sun doesn't come) */
            if (line > 0.92f && steep < 0.12f)
                m = SNOW;
            else if (line > 0.70f || steep > 0.070f)
                m = ROCK;
            else if (line > 0.50f)
                m = wood > 0.55f && line < 0.57f ? TREES : HEATH;
            else if (wood + steep * 7.0f + 0.25f * wild > 0.67f || (river < 0.022f && wood > 0.52f))
                m = TREES;
            else if (wild > 0.75f)
                m = GRASS;
            else {
                l = 8;
                m = afield(fx, y, &l);
                s += (float)(l - 8);
            }
            s += n * (m == TREES ? 4.5f : m == ROCK ? 3.0f : m == HEATH ? 2.5f : m == SNOW ? 0.8f : 1.3f);
            if (m == SNOW)
                s += 2.0f;
        }
        l = clamp_((int32_t)(s + 0.5f), 0, 15);
        A.next[x] = (uint8_t)(m << 4 | (uint32_t)l);
    }
}
static void aloft_born(void)
{
    uint32_t i;
    float a, b;
    A.row = (int32_t)(rnd() >> 14);
    A.side = 1000.0f + (float)(rnd() >> 16);
    for (i = 0; i < LOOK_W; i++)
        A.under[i] = ahigh((float)i + A.side, (float)A.row - 1.0f, &a, &b);
    A.at = 0.0f;
    A.top = 0;
    A.fill = 0u;
    A.done = 0;
    A.day = unit() * 0.55f;                          /* (we set out by daylight) */
    A.cx = unit() * 200.0f;
    A.cy = unit() * 200.0f;
    A.thick = 0.16f;
    A.thick_to = 0.20f;
    A.thick_t = 20.0f;
    for (i = 0; i < 8u; i++)
        A.glint[i].a = 0.0f;
    K.gap = 1.0f;
}
/* the row that is finished goes in at the top, over the oldest */
static void aon(void)
{
    uint8_t *o;
    int32_t x;
    A.top = A.top ? A.top - 1 : W - 1;
    o = fb + A.top * W;
    for (x = 0; x < W; x++)
        o[x] = A.next[x];
    A.row++;
    A.done = 0;
}
static float aday(float from, float to, float x) { return smooth_(fm_clampf((x - from) / (to - from), 0.0f, 1.0f)); }
static OWN_FN void aloft(const view_t *v, float dt)
{
    float speed = fm_clampf(7.5f * (0.35f + 0.65f * v->pace), 3.5f, 13.0f), sun, low, night, amb[3], lamp[3], haze[3], d;
    uint32_t i, j, n;
    int32_t want;
    mark_t mk;
    if (A.fill < LOOK_W) {                           /* to begin with: all of it, in the dark, some rows a frame */
        for (i = 0; i < 14u && A.fill < LOOK_W; i++, A.fill++) {
            arow(0, W);
            aon();
        }
        if (A.fill >= LOOK_W)
            arow(0, W), A.done = W;
    } else {
        A.at += speed * dt;
        while (A.at >= 1.0f) {
            if (A.done < W)
                arow(A.done, W);
            aon();
            A.at -= 1.0f;
        }
        want = clamp_((int32_t)(A.at * 1.35f * WF) + 8, 0, W);               /* (as much of the next as will have it ready in time) */
        if (want > A.done) {
            arow(A.done, want);
            A.done = want;
        }
    }
    /* the time of day: 0 morning, 0.35 noon, 0.62 sunset, 0.7..0.92 night. Round in nine minutes */
    A.day += dt * (1.0f / 540.0f) * fm_clampf(v->pace, 0.5f, 2.0f);
    A.day -= fm_floorf(A.day);
    d = A.day;
    night = aday(0.62f, 0.72f, d) * (1.0f - aday(0.90f, 0.99f, d));
    low = fm_maxf(aday(0.48f, 0.61f, d) * (1.0f - aday(0.64f, 0.71f, d)), fm_maxf(aday(0.90f, 0.97f, d), 1.0f - aday(0.0f, 0.10f, d)));
    sun = 1.0f - night;
    amb[0] = 0.40f * sun + 0.10f * low + 0.095f * night;
    amb[1] = 0.45f * sun + 0.130f * night;
    amb[2] = 0.53f * sun - 0.03f * low + 0.250f * night;
    lamp[0] = 1.02f * sun * (1.0f - 0.10f * low);
    lamp[1] = 0.95f * sun * (1.0f - 0.42f * low);
    lamp[2] = 0.80f * sun * (1.0f - 0.68f * low);
    haze[0] = 20.0f * sun + 22.0f * low + 3.0f * night;
    haze[1] = 26.0f * sun + 6.0f * low + 5.0f * night;
    haze[2] = 38.0f * sun + 8.0f * low + 13.0f * night;
    {
        float fill = A.fill >= LOOK_W ? 1.0f : 0.0f;
        ease(&A.open, fill, dt * 1.2f);
        if (fill <= 0.0f)
            A.open = 0.0f;
        fill = K.lit * A.open * (0.94f + 0.06f * K.tide);
        for (i = 0; i < 16u; i++)
            for (j = 0; j < 16u; j++) {
                float s = (float)j * (1.0f / 15.0f), c[3], glow_ = 0.0f;
                s = s * s * 1.45f;
                if (i <= SHOAL)
                    s = 0.55f + 0.5f * s;
                if (i == ROOFS)
                    glow_ = night * ((j & 1u) ? 1.0f : 0.25f);
                else if (i == LANE)
                    glow_ = night * ((j & 3u) == 1u ? 0.30f : 0.04f);
                for (n = 0; n < 3u; n++)
                    c[n] = (float)LAND[i][n] * (amb[n] + lamp[n] * s) * 0.86f + haze[n];
                c[0] += 230.0f * glow_;
                c[1] += 158.0f * glow_;
                c[2] += 70.0f * glow_;
                for (n = 0; n < 3u; n++)
                    c[n] = fm_clampf(c[n] * fill * 0.90f, 0.0f, 214.0f);
                A.lut[i * 16u + j] = (uint16_t)((uint32_t)(int32_t)(c[0] * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(c[1] * (63.0f / 255.0f) + 0.5f) << 5 | (uint32_t)(int32_t)(c[2] * (31.0f / 255.0f) + 0.5f));
            }
        for (n = 0; n < 3u; n++)
            amb[n] = fm_clampf(fill * (255.0f * (amb[n] * 0.84f + lamp[n] * 0.50f) + haze[n] * 0.5f), 0.0f, 205.0f);
        A.white = (uint32_t)(int32_t)(amb[0] * (31.0f / 255.0f)) << 11 | (uint32_t)(int32_t)(amb[1] * (63.0f / 255.0f)) << 5 | (uint32_t)(int32_t)(amb[2] * (31.0f / 255.0f));
        for (i = 0; i < 8u; i++) {
            uint32_t p = (A.white | A.white << 16) & 0x07E0F81Fu;
            A.puff[i] = p * (32u - (i > 2u ? (i - 2u) * 2u : 0u)) >> 5 & 0x07E0F81Fu;
        }
        A.dark = (uint32_t)(int32_t)(15.0f * sun);
    }
    /* the clouds: thinner and thicker, now and then so thick that there is nothing else for a while. They are nearer, so they go by half as fast again */
    A.thick_t -= dt;
    if (A.thick_t <= 0.0f) {
        A.thick_to = unit() < 0.10f ? 0.52f : span_(0.02f, 0.26f);
        A.thick_t = A.thick_to > 0.5f ? span_(12.0f, 18.0f) : span_(24.0f, 55.0f);
    }
    A.thick += fm_clampf(A.thick_to - A.thick, -0.03f, 0.03f) * dt;
    A.cy += speed * 1.55f * dt;
    A.cx += dt * 0.9f;
    for (i = 0; i < AG - 1; i++)
        for (j = 0; j < AG - 1; j++) {
            float x = ((float)j * 4.0f + A.cx), y = (A.cy - (float)i * 4.0f), a = 0.50f * anoise(x * (1.0f / 88.0f), y * (1.0f / 88.0f), 40u);
            a += 0.27f * anoise(x * (1.0f / 37.0f), y * (1.0f / 37.0f), 41u);
            a = (a + 0.23f + A.thick - 1.0f) * 4.6f + 0.55f;
            if (a > -0.7f && a < 1.6f)
                a += 1.0f * (anoise(x * (1.0f / 17.0f), y * (1.0f / 17.0f), 42u) - 0.5f);
            A.cloud[i][j] = (uint8_t)(int32_t)(27.4f * smooth_(fm_clampf(a, 0.0f, 1.0f)));
        }
    /* a note: something down there catches the light, for a moment, and is left behind */
    K.gap -= dt;
    while (snail_mark(&mk))
        if (K.gap < 0.0f) {
            for (n = 0, i = 1; i < 8u; i++)
                if (A.glint[i].a < A.glint[n].a)
                    n = i;
            A.glint[n].x = 120.0f + (float)mk.x * (108.0f / 126.0f);
            A.glint[n].y = 78.0f - (float)mk.y * (60.0f / 126.0f) + 14.0f * both();
            A.glint[n].a = 1.0f;
            A.glint[n].t = 0.0f;
            K.gap = 0.45f;
        }
    for (i = 0; i < 8u; i++)
        if (A.glint[i].a > 0.0f) {
            A.glint[i].t += dt;
            A.glint[i].y += speed * dt;
            A.glint[i].a = A.glint[i].t > 2.6f || A.glint[i].y > 235.0f ? 0.0f : 1.0f;
        }
}
static OWN_FN void aloft_band(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t x, y, k;
    uint32_t f = (uint32_t)(int32_t)(A.at * 32.0f), i, gr = 0x5bd1e995u + (uint32_t)y0;
    f = f > 31u ? 31u : f;
    for (y = y0; y < y0 + rows; y++) {
        /* between two rows of it, as far as it has got: so it glides */
        const uint8_t *q = fb + ((A.top + y) % W) * W, *u = y ? fb + ((A.top + y - 1) % W) * W : A.next;
        const uint8_t *c0 = A.cloud[y >> 2], *c1 = A.cloud[(y >> 2) + 1], *s0 = A.cloud[y >> 2 > 5 ? (y >> 2) - 5 : 0], *s1 = A.cloud[y >> 2 > 5 ? (y >> 2) - 4 : 0];
        int32_t g = y & 3;
        for (x = 0; x < W; x += 4, q += 4, u += 4) {
            int32_t j = x >> 2, a = c0[j] * (4 - g) + c1[j] * g, b = c0[j + 1] * (4 - g) + c1[j + 1] * g, sj = j > 3 ? j - 3 : 0, sh = (s0[sj] * (4 - g) + s1[sj] * g) >> 2;
            uint32_t dark = 32u - ((uint32_t)sh * A.dark >> 5);
            int32_t b0 = c0[j > 1 ? j - 2 : 0];                  /* (how thick it is a little towards the sun: thicker there, and this is its shaded side) */
            b = (b - a);
            a *= 4;
            for (k = 0; k < 4; k++, a += b) {
                gr = gr * 1103515245u + 12345u;      /* (so that a cloud has no steps in it) */
                uint32_t p = A.lut[q[k]], r = A.lut[u[k]], t = ((uint32_t)a + (gr >> 28)) >> 4;
                p = (p | p << 16) & 0x07E0F81Fu;
                if (f) {
                    r = (r | r << 16) & 0x07E0F81Fu;
                    p = (p + (((r - p) * f) >> 5)) & 0x07E0F81Fu;
                }
                if (dark < 32u)
                    p = p * dark >> 5 & 0x07E0F81Fu;
                if (t) {
                    r = A.puff[clamp_(3 + ((b0 - (int32_t)t) >> 2), 0, 7)];
                    p = (p + (((r - p) * t) >> 5)) & 0x07E0F81Fu;
                }
                *px++ = (uint16_t)swap((p | p >> 16) & 0xFFFFu);
            }
        }
    }
    px -= rows * W;
    for (i = 0; i < 8u; i++)
        if (A.glint[i].a > 0.0f && A.glint[i].y > (float)y0 - 4.0f && A.glint[i].y < (float)(y0 + rows) + 3.0f) {
            float l = A.glint[i].t < 0.7f ? A.glint[i].t * (1.0f / 0.7f) : 1.0f - (A.glint[i].t - 0.7f) * (1.0f / 1.9f);
            int32_t gx = (int32_t)A.glint[i].x, gy = (int32_t)A.glint[i].y, dx, dy;
            l = smooth_(fm_clampf(l, 0.0f, 1.0f)) * K.lit;
            for (dy = -3; dy <= 3; dy++)
                for (dx = -3; dx <= 3; dx++) {
                    float r2 = (float)(dx * dx) + ((float)dy + (float)gy - A.glint[i].y) * ((float)dy + (float)gy - A.glint[i].y);
                    int32_t t = (int32_t)(30.0f * l / (1.0f + 1.1f * r2) - 1.0f), yy = gy + dy - y0, xx = gx + dx;
                    if (t > 0 && yy >= 0 && yy < rows && xx >= 0 && xx < W)
                        px[yy * W + xx] = (uint16_t)swap(mix565(swap(px[yy * W + xx]), 0xFFDBu, (uint32_t)t));
                }
        }
}
#undef A
