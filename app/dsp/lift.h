/* SPDX-License-Identifier: MPL-2.0 */
/* LIFT (part of look.c): one stands in it and faces the doors, as one does. (The owner's: "another liminal space of being on a lift and the numbers changing and having lift music and the doors
 * opening on different floors".) The number over the doors goes up, or down. It stops. The doors open on a floor; nobody gets in, nobody gets out; they shut. For a while the numbers are such as a
 * building has. Then they aren't, and nor are the floors.
 *
 * The lift is drawn once, light and dark only, when one gets in (into fb, a byte a dot): brushed steel, a strip of light, a rail, two rows of buttons. After that only the number, the doors and
 * what is behind them are worked out. What is behind them is asked for a dot at a time, by where one would be looking. LIFT the sound leads (lift_.h), if it is on; otherwise it runs by itself */
#define L_ M.lift
enum { L_RIDE, L_SLOW, L_OPENS, L_OPEN, L_SHUTS };
enum { FL_HOTEL, FL_OFFICE, FL_BRICK, FL_SEA, FL_WOOD, FL_LIFT, FL_POOL, FL_STARS, FL_SNOW, FL_LAST, FL_DARK, NFLOOR };
#define LDX 60                                       /* half as wide as the doors are */
#define LDY 56                                       /* and where they begin, and end */
#define LDB 216
static uint32_t lhash(uint32_t x, uint32_t y)
{
    uint32_t h = (x * 374761393u + y * 668265263u) ^ K.own;
    h = (h ^ h >> 13) * 1274126177u;
    return h ^ h >> 16;
}
static float lgrain(uint32_t x, uint32_t y) { return (float)(lhash(x, y) & 255u) * (1.0f / 127.5f) - 1.0f; }
static float bump(float d, float w) { return fm_maxf(0.0f, 1.0f - d * d / (w * w)); }
/* the lift itself: how light it is there */
static float lift_dot(int32_t x, int32_t y)
{
    const float fx = (float)x + 0.5f, fy = (float)y + 0.5f, dx = fx - 120.0f, ax = fm_fabsf(dx), side = ax > 90.0f ? (ax - 90.0f) * (1.0f / 30.0f) : 0.0f, up_ = 16.0f - 16.0f * side, down = 216.0f + 24.0f * side;
    float v;
    if (fy < up_) {                                  /* overhead: a milky pane, with light behind it */
        const float in = fm_clampf((84.0f - ax * (16.0f / (16.0f + fy))) * 0.25f, 0.0f, 1.0f);
        return 0.30f + 0.62f * in - 0.10f * in * bump(fm_fabsf(ax - 30.0f), 1.2f);
    }
    if (fy > down) {                                 /* underfoot */
        const float z = 24.0f / (fy - 192.0f), u = dx * z * 0.05f + 40.0f, w = z * 9.0f;
        const uint32_t a = (uint32_t)(int32_t)u + (uint32_t)(int32_t)w;
        v = 0.115f + (a & 1u ? 0.022f : 0.0f) + 0.008f * lgrain((uint32_t)x, (uint32_t)y);
        return v + 0.10f * bump(dx, 62.0f) * bump(fy - 216.0f, 15.0f);
    }
    if (side > 0.0f) {                               /* the walls to each side: steel, in panels, and a rail */
        const float mid = 122.0f, q = (fy - mid) / (1.0f + 0.30f * side), rail = fy - (152.0f + 9.0f * side), th = 3.0f + 1.8f * side;
        v = 0.31f - 0.10f * side - 0.0011f * (fy - 16.0f) + 0.014f * lgrain((uint32_t)(int32_t)(q * 1.3f + 300.0f), 7u) + 0.006f * lgrain((uint32_t)x, (uint32_t)y);
        v -= 0.10f * bump(ax - 105.0f, 0.9f) + 0.09f * bump(q + 40.0f, 1.0f);
        v *= 0.55f + 0.45f * fm_minf(1.0f, side * 5.0f);
        if (rail > -th && rail < th)
            v = 0.20f + 0.55f * bump(rail + th * 0.35f, th * 0.9f);
        else if (rail >= th && rail < th + 5.0f)
            v *= 0.55f + 0.09f * (rail - th);
        return v;
    }
    if (ax < 60.0f && fy >= 56.0f) {                 /* the doors: what is behind one is in them, as in a spoon */
        v = 0.40f - 0.0013f * (fy - 56.0f) + 0.022f * lgrain((uint32_t)x, 3u) + 0.010f * lgrain((uint32_t)x, (uint32_t)(y >> 4) + 50u) + 0.006f * lgrain((uint32_t)x, (uint32_t)y);
        v += 0.17f * bump(ax - 30.0f, 11.0f) * (1.0f - 0.0038f * (fy - 56.0f)) - 0.09f * bump(ax - 47.0f, 9.0f);
        v *= 1.0f - 0.45f * bump(ax - 60.0f, 7.0f) - 0.35f * bump(fy - 56.0f, 6.0f) - 0.65f * bump(ax, 1.3f);
        return v + 0.05f * bump(ax - 1.9f, 0.8f);
    }
    if (ax < 65.0f && fy >= 51.0f)                   /* their frame */
        return (ax > 64.0f || fy < 52.0f ? 0.52f : 0.33f) - 0.0009f * (fy - 51.0f);
    v = 0.265f - 0.00075f * (fy - 16.0f) + 0.014f * lgrain((uint32_t)y, 11u) + 0.006f * lgrain((uint32_t)x, (uint32_t)y);
    v *= 1.0f - 0.40f * bump(ax - 90.0f, 8.0f) - 0.30f * bump(fy - 216.0f, 7.0f);
    if (ax < 28.0f && fy > 22.0f && fy < 47.0f)      /* where the number is */
        return ax > 26.5f || fy < 23.5f || fy > 45.5f ? 0.40f : 0.030f;
    if (dx > 69.0f && dx < 86.0f && fy > 92.0f && fy < 190.0f) {          /* the buttons */
        const float by = (fy - 98.0f) * (1.0f / 11.0f), cy = by - fm_floorf(by) - 0.5f, cx = dx < 77.5f ? dx - 73.5f : dx - 81.5f, r = fm_sqrtf(cx * cx + cy * cy * 121.0f);
        v = 0.36f - 0.0006f * (fy - 92.0f) + 0.008f * lgrain((uint32_t)y, 19u);
        if (dx < 70.0f || dx > 85.0f || fy < 93.0f || fy > 189.0f)
            return 0.47f;
        if (by >= 0.0f && by < 8.0f)
            v = r < 2.6f ? 0.50f + 0.05f * (cy * -4.0f) : r < 3.9f ? 0.15f : v;
    }
    return v;
}
/* the number: dots, five by seven to a letter, three letters */
static const uint8_t LFONT[15][7] = {
    {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {14, 17, 1, 6, 1, 17, 14}, {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14}, {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8}, {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
    {0, 0, 0, 31, 0, 0, 0}, {4, 14, 21, 4, 4, 4, 4}, {4, 4, 4, 4, 21, 14, 4}, {0, 0, 0, 0, 0, 0, 0}, {0, 10, 21, 21, 10, 0, 0},                /* minus, up, down, nothing, for ever */
};
static void lift_says(int32_t n, uint32_t way)       /* 999: for ever; 998: nothing at all */
{
    uint32_t c[3], i, r;
    const uint32_t m = (uint32_t)(n < 0 ? -n : n);
    c[0] = way;
    c[1] = n < 0 ? 10u : m > 9u ? m / 10u % 10u : 13u;
    c[2] = m % 10u;
    if (n < -9) {
        c[0] = 10u;
        c[1] = m / 10u % 10u;
    }
    if (n == 999) {
        c[1] = 13u;
        c[2] = 14u;
    } else if (n == 998)
        c[0] = c[1] = c[2] = 13u;
    for (r = 0; r < 7u; r++) {
        L_.was[r] = L_.now[r];
        L_.now[r] = 0u;
        for (i = 0; i < 3u; i++)
            L_.now[r] = L_.now[r] << 6 | LFONT[c[i]][r];
    }
    L_.fade = 0.0f;
}
static void lift_floor(void)                         /* the next number, as we go by */
{
    const float odd = fm_clampf(((float)L_.rides - 2.0f) * 0.09f, 0.0f, 0.85f);
    int32_t n = L_.n;
    n += L_.up ? 1 : -1;
    if (unit() < odd * 0.45f)
        n = unit() < 0.35f ? L_.n : (int32_t)((rnd() >> 9) % 60u) - 12;            /* (the same one again; or another altogether) */
    n = n > 99 ? 99 : n < -99 ? -99 : n;
    L_.n = n;
    L_.passed++;
    lift_says(unit() < odd * 0.10f ? 999 : unit() < odd * 0.06f ? 998 : n, L_.up ? 11u : 12u);
}
static void lift_leave(void)                         /* the doors have shut: where to? */
{
    uint32_t k, i;
    L_.rides++;
    if (L_.rides > 19u)
        L_.rides = 1u;                               /* (and in the end it is a lift in a building again) */
    L_.up = L_.n < 3 ? 1u : L_.n > 24 ? 0u : unit() < 0.5f;
    if (L_.rides > 7u && unit() < 0.25f)
        L_.up ^= 1u;
    lift_says(L_.n, L_.up ? 11u : 12u);
    for (i = 0; i < 20u; i++) {
        k = L_.rides < 3u ? (rnd() >> 9) % 3u : (rnd() >> 9) % NFLOOR;
        if (k != L_.floor && k != L_.last && (k != FL_LAST || still.ok))
            break;
    }
    L_.last = L_.floor;
    L_.floor = k;
    L_.of = rnd();
    L_.lit |= 1u << (rnd() >> 9) % 16u;              /* somebody has pressed one. (More of them, the longer it goes on) */
    if (L_.rides < 6u && (L_.rides & 1u))
        L_.lit = 1u << (rnd() >> 9) % 16u;
}
static void lift_born(void)
{
    uint8_t *q = (uint8_t *)(void *)&L_;
    int32_t x, y;
    uint32_t i;
    for (i = 0; i < sizeof L_; i++)
        q[i] = 0u;
    for (y = 0; y < W; y++)
        for (x = 0; x < W; x++)
            fb[y * W + x] = (uint8_t)(int32_t)(255.0f * fm_clampf(lift_dot(x, y), 0.0f, 1.0f));
    L_.n = 1 + (int32_t)((rnd() >> 9) % 9u);
    L_.floor = L_.last = 99u;
    L_.heard = 0xFFFFFFFFu;
    L_.left = span_(4.0f, 12.0f);
    L_.rides = (rnd() >> 9) % 9u;                    /* (not always from where it is still an ordinary one) */
    L_.n += L_.rides > 4u ? (int32_t)((rnd() >> 9) % 20u) : 0;
    lift_leave();
    L_.next = 1.2f;
    L_.speed = 0.8f;
    if (!foreseen() && unit() < 0.4f) {              /* and now and then its doors are open already, somewhere */
        L_.ph = L_OPEN;
        L_.t = 3.0f;
        L_.left = span_(5.0f, 9.0f);
        L_.speed = 0.0f;
    }
}
/* ---- the floors ---- */
static float frac_(float x) { return x - fm_floorf(x); }
/* what is seen through the open doors at that dot of the screen */
static uint32_t floor_dot(float x, float y, uint32_t gr)
{
    const float X = (x - 120.0f) * (1.0f / 150.0f), Y = (y - 124.0f) * (1.0f / 150.0f), n = ((float)(gr & 63u) - 31.5f) * 0.00045f, l = L_.light;
    switch (L_.floor) {
    case FL_HOTEL:
    case FL_OFFICE:
    case FL_POOL: {
        /* a passage, straight on: which side of it is met first, and where */
        const float wide = L_.floor == FL_POOL ? 1.5f : 0.92f, low = L_.floor == FL_POOL ? 0.74f : 0.62f, high = L_.floor == FL_POOL ? 0.95f : 0.66f, zx = wide / fm_maxf(fm_fabsf(X), 0.004f), zy = (Y > 0.0f ? low : high) / fm_maxf(fm_fabsf(Y), 0.004f), end = L_.floor == FL_POOL ? 7.0f : 13.0f;
        const float z = fm_minf(fm_minf(zx, zy), end), dark = 1.0f / (1.0f + 0.10f * z * z * 0.35f);
        float u, w, v;
        if (L_.floor == FL_HOTEL) {
            const float lamp = 0.55f + 0.55f * bump(frac_(z * 0.5f + 0.25f) - 0.5f, 0.34f);
            if (z >= end)
                return rgb_(0.10f * l + n, 0.055f * l + n, 0.04f * l + n);
            if (zx < zy) {                           /* walls: paper above, wood below, a door to each room */
                w = Y * z;
                u = frac_(z * 0.5f + (X > 0.0f ? 0.25f : 0.0f));
                if (u > 0.30f && u < 0.66f && w > -0.36f) {
                    v = 0.42f - (u < 0.33f || u > 0.63f || w < -0.33f ? 0.22f : 0.0f) + (u > 0.58f && u < 0.61f && w > 0.10f && w < 0.15f ? 0.5f : 0.0f);
                    return rgb_(v * lamp * dark * l + n, v * 0.62f * lamp * dark * l + n, v * 0.38f * lamp * dark * l + n);
                }
                v = w > 0.16f ? 0.36f : 0.60f + (frac_(z * 5.0f) < 0.5f ? 0.035f : 0.0f);
                v -= fm_fabsf(w - 0.16f) < 0.018f ? 0.18f : 0.0f;
                return w > 0.16f ? rgb_(v * lamp * dark * l + n, v * 0.55f * lamp * dark * l + n, v * 0.34f * lamp * dark * l + n) : rgb_(v * lamp * dark * l + n, v * 0.80f * lamp * dark * l + n, v * 0.50f * lamp * dark * l + n);
            }
            if (Y > 0.0f) {                          /* a carpet, of the kind they have */
                const float p = X * z * 4.0f, q = z * 2.6f, e = fm_fabsf(frac_(p + q) - 0.5f) + fm_fabsf(frac_(p - q) - 0.5f);
                v = (e > 0.62f ? 1.0f : e > 0.44f ? 0.42f : 0.68f) * lamp * dark * l;
                return rgb_(0.62f * v + n, 0.13f * v + n, 0.12f * v + n);
            }
            v = 0.44f * lamp * dark * l;
            return rgb_(v + n, 0.82f * v + n, 0.58f * v + n);
        }
        if (L_.floor == FL_OFFICE) {
            if (z >= end)
                return rgb_(0.30f * l + n, 0.30f * l + n, 0.20f * l + n);
            if (zy < zx && Y < 0.0f) {
                const float s = frac_(z * 0.45f);
                if (fm_fabsf(X * z) < 0.26f && s > 0.30f && s < 0.62f)
                    return rgb_(0.98f * l * (0.5f + 0.5f * dark), 1.0f * l * (0.5f + 0.5f * dark), 0.88f * l * (0.5f + 0.5f * dark));
                v = (0.44f - (frac_(X * z * 2.0f + 0.5f) < 0.03f || frac_(z * 0.9f) < 0.02f ? 0.09f : 0.0f)) * dark * l;
                return rgb_(v + n, v + n, 0.80f * v + n);
            }
            if (zy < zx) {
                v = (0.30f + 0.10f * bump(frac_(z * 0.45f) - 0.46f, 0.30f)) * dark * l;
                return rgb_(v + n, 0.90f * v + n, 0.58f * v + n);
            }
            w = Y * z;
            u = frac_(z * 0.29f + (X > 0.0f ? 0.4f : 0.0f));
            v = (0.62f + 0.10f * bump(frac_(z * 0.45f) - 0.46f, 0.35f) - (w > 0.55f ? 0.22f : 0.0f)) * dark * l;
            if (u > 0.40f && u < 0.62f && w > -0.34f)       /* a way off, to somewhere there is no light */
                v *= 0.16f;
            return rgb_(v + n, 0.93f * v + n, 0.60f * v + n);
        }
        /* a bath, tiled, and nobody in it */
        if (z >= end) {
            v = (0.42f - (frac_(X * end * 3.0f) < 0.06f || frac_(Y * end * 3.0f) < 0.06f ? 0.08f : 0.0f)) * l;
            return rgb_(0.50f * v + n, 0.95f * v + n, 0.92f * v + n);
        }
        u = zx < zy ? Y * z : X * z;
        if (zy < zx && Y > 0.0f && fm_fabsf(u) < 1.12f) {    /* the water: what light there is, moving about in it */
            const float a = sine(u * 0.9f + 0.35f * sine(z * 0.7f + K.t * 0.05f) + K.t * 0.031f) + sine(z * 0.8f - K.t * 0.043f + 0.3f * sine(u * 1.1f - K.t * 0.037f)), c = 1.0f - fm_minf(1.0f, fm_fabsf(a) * 2.2f);
            v = (0.42f + 0.55f * c * c) * dark * l;
            return rgb_(0.20f * v + 0.10f * c * l + n, 0.82f * v + n, 0.95f * v + n);
        }
        v = (0.70f - (frac_(u * 3.0f) < 0.07f || frac_(z * 3.0f) < 0.07f ? 0.13f : 0.0f)) * dark * (zy < zx && Y < 0.0f ? 0.7f : 1.0f) * l;
        return rgb_(0.66f * v + n, 1.0f * v + n, 0.96f * v + n);
    }
    case FL_BRICK: {                                 /* it has stopped between two floors */
        const float r_ = (y - 40.0f) * (1.0f / 15.0f), u = (x + 200.0f) * (1.0f / 34.0f) + ((uint32_t)(int32_t)r_ & 1u ? 0.5f : 0.0f), a = frac_(u), b = frac_(r_);
        const uint32_t h = lhash((uint32_t)(int32_t)u, (uint32_t)(int32_t)r_ + 900u);
        const float fall = (0.95f - 0.0034f * (y - 56.0f)) * l, v = (0.44f + 0.0009f * (float)(h & 127u)) * fall * (1.0f - 0.25f * bump(b - 1.0f, 0.3f) + 0.10f * bump(b - 0.12f, 0.15f));
        if (a < 0.055f || b < 0.13f)
            return rgb_(0.30f * fall + 2.0f * n, 0.28f * fall + 2.0f * n, 0.26f * fall + 2.0f * n);
        return rgb_(v + 2.0f * n, (0.46f + 0.0006f * (float)(h >> 8 & 63u)) * v + 2.0f * n, 0.36f * v + 2.0f * n);
    }
    case FL_SEA: {                                   /* right up to the sill */
        const float hor = 118.0f;
        if (y < hor) {
            const float mx = x - 142.0f, my = y - 82.0f, m = mx * mx + my * my, k = (hor - y) * (1.0f / 62.0f);
            float v = 0.05f + 0.11f * (1.0f - k) * (1.0f - k) + 0.10f / (1.0f + m * 0.006f);
            if (m < 90.0f)
                v = 0.90f - 0.12f * bump(mx - 2.0f, 5.0f) * bump(my + 1.0f, 4.0f);
            else if ((lhash((uint32_t)(int32_t)x, (uint32_t)(int32_t)y) & 1023u) < 4u)
                v += 0.35f;
            return rgb_(0.80f * v * l + n, 0.90f * v * l + n, 1.15f * v * l + n);
        } else {
            const float z = 60.0f / (y - hor + 1.2f), u = (x - 142.0f) * z * 0.05f, a = sine(z * 1.7f + 0.22f * sine(u * 0.31f + K.t * 0.021f) + K.t * 0.10f) + 0.7f * sine(z * 0.73f + u * 0.17f + K.t * 0.061f) + 0.5f * sine(u * 0.6f - z * 0.4f - K.t * 0.08f) + 0.016f * fm_minf(y - hor, 60.0f) * sine((y - hor) * 0.075f + 0.35f * sine(x * 0.013f + K.t * 0.05f) - K.t * 0.09f);
            const float way_ = bump(x - 142.0f - 7.0f * a, 8.0f + 0.30f * (y - hor)), v = 0.055f + 0.035f * a + way_ * fm_maxf(0.0f, 0.22f + 0.40f * a);
            return rgb_(0.72f * v * l + n, 0.92f * v * l + n, 1.15f * v * l + n);
        }
    }
    case FL_WOOD: {                                  /* the nearer trees the darker, and mist */
        float v = 0.34f - 0.0011f * fm_fabsf(y - 130.0f), k;
        uint32_t i;
        const float g = y - 150.0f;
        if (g > 0.0f)
            v = 0.30f - 0.0036f * g + 0.012f * lgrain((uint32_t)(int32_t)(x * 0.5f), (uint32_t)(int32_t)y);
        for (i = 0; i < 3u; i++) {
            const float each = 15.0f + 13.0f * (float)i, u = x * (1.0f / each) + 7.3f * (float)i, c = fm_floorf(u), foot_ = 152.0f + 17.0f * (float)i;
            const uint32_t h = lhash((uint32_t)(int32_t)c + 40u, i + 70u) + L_.of;
            const float at = 0.28f + 0.0017f * (float)(h * 40503u >> 8 & 255u), w = (0.07f + 0.00028f * (float)(h >> 8 & 255u)) * (1.0f + 0.35f * bump(y - foot_, 12.0f)), d = fm_fabsf(u - c - at - 0.0007f * (y - 120.0f) * ((h & 1u) ? 1.0f : -1.0f));
            if (y < foot_ && d < w + 0.04f && (h >> 3 & 3u)) {
                k = fm_clampf((w - d) * each + 0.5f, 0.0f, 1.0f);
                v += (0.215f - 0.085f * (float)i + 0.03f * (u - c - at) / w - v) * k;
            }
        }
        return rgb_(0.80f * v * l + n, 1.02f * v * l + n, 0.92f * v * l + n);
    }
    case FL_LIFT: {                                  /* a lift, with its doors open: and in it */
        float u = x, w = y, k = 1.0f;
        uint32_t i;
        for (i = 0; i < 6u; i++) {
            u = 120.0f + (u - 120.0f) * 1.72f;
            w = 146.0f + (w - 146.0f) * 1.52f;
            k *= 0.82f;
            if (fm_fabsf(u - 120.0f) >= 60.0f || w < 56.0f || w >= 216.0f)
                break;
        }
        u = fm_clampf(u, 0.0f, 239.0f);
        w = fm_clampf(w, 0.0f, 239.0f);
        k *= (float)fb[(int32_t)w * W + (int32_t)u] * (1.0f / 255.0f) * l * 1.1f;
        return rgb_(k + n, 0.94f * k + n, 0.82f * k + n);
    }
    case FL_STARS: {                                 /* no floor */
        const float u = x + K.t * 0.9f, a = (y - 292.0f - 0.0040f * (x - 90.0f) * (x - 90.0f));
        const uint32_t h = lhash((uint32_t)(int32_t)(u + 100.0f), (uint32_t)(int32_t)y);
        float v = (h & 511u) < 5u ? 0.30f + 0.0027f * (float)(h >> 10 & 255u) : 0.0f;
        const float limb = (x - 150.0f) * (x - 150.0f) + (y - 330.0f) * (y - 330.0f);
        (void)a;
        if (limb < 150.0f * 150.0f) {                /* something very large, below */
            const float e = 1.0f - limb * (1.0f / 22500.0f);
            v = 0.55f * bump(e, 0.09f) + 0.05f;
            return rgb_(0.45f * v * l, 0.75f * v * l + n, 1.25f * v * l + n);
        }
        v += 0.16f * bump((fm_sqrtf(limb) - 150.0f) * 0.1f, 1.0f);
        return rgb_(v * l + 0.012f, v * l + 0.014f + n, 1.1f * v * l + 0.035f + n);
    }
    case FL_SNOW: {                                  /* a plain, at dusk; and a long way out on it a door, with a light on */
        const float hor = 132.0f + 1.5f * sine(x * 0.004f + 0.2f);
        float v, w;
        const float dx = fm_fabsf(x - 97.0f);
        uint32_t i;
        if (y < hor)
            v = 0.24f + 0.0024f * (y - 56.0f);
        else
            v = 0.46f + 0.0028f * (y - hor) + 0.02f * sine((x + 3.0f * y) * 0.011f);
        w = 0.0f;
        if (dx < 5.0f && y > 112.0f && y < 133.0f)
            w = 1.0f;
        else if (y >= 133.0f && dx < 5.0f + 0.35f * (y - 133.0f))
            w = 0.30f * bump(y - 133.0f, 44.0f);
        for (i = 0; i < 2u; i++) {                   /* it is snowing */
            const float s = 9.0f + 7.0f * (float)i, u = x / s + 0.35f * sine(K.t * 0.07f + (float)i * 0.4f), q = y / s - K.t * (0.55f + 0.2f * (float)i);
            const uint32_t h = lhash((uint32_t)(int32_t)(u + 50.0f), (uint32_t)(int32_t)fm_floorf(q) + 77u * i);
            const float cx = frac_(u + 50.0f) - 0.2f - 0.0023f * (float)(h & 255u), cy = frac_(q) - 0.2f - 0.0023f * (float)(h >> 8 & 255u), r = (cx * cx + cy * cy) * s * s;
            if ((h >> 16 & 3u) && r < 1.7f + (float)i)
                v += (0.72f - v) * 0.6f * (1.0f - r / (1.7f + (float)i));
        }
        return rgb_((0.78f * v + 0.95f * w * (1.0f - v)) * l + n, (0.86f * v + 0.72f * w * (1.0f - v)) * l + n, (1.08f * v + 0.18f * w * (1.0f - v)) * l + n);
    }
    case FL_LAST:                                    /* where we have been */
        return mix565(0u, still_dot(&still, (x - 60.0f) * (1.0f / 120.0f), (y - 56.0f) * (1.0f / 160.0f)), (uint32_t)(int32_t)(30.0f * fm_minf(1.0f, l)));
    default: {                                       /* nobody has put a light on. Only ours, a little way in over the floor */
        const float g = fm_maxf(0.0f, y - 172.0f) * (1.0f / 44.0f), v = 0.14f * g * g * bump(x - 120.0f, 56.0f + 14.0f * g);
        return rgb_(v * l + 0.4f * n + 0.006f, 0.92f * v * l + 0.4f * n + 0.006f, 0.78f * v * l + 0.4f * n + 0.008f);
    }
    }
}
/* ---- */
static void lift_to(uint32_t ph)
{
    L_.ph = ph;
    L_.t = 0.0f;
    if (ph == L_RIDE)
        lift_leave();
    if (ph == L_SLOW && L_.passed < 2u)
        lift_floor();
    if (ph == L_OPENS)
        lift_says(L_.n, 13u);
    L_.next = 1.6f;
    L_.passed = 0u;
}
static OWN_FN void lift(const view_t *v, float dt)
{
    static const float LAST[5] = {16.0f, 2.6f, 2.8f, 13.0f, 2.8f};
    const float pace = fm_clampf(v->pace, 0.6f, 1.6f);
    uint32_t i, r = L_.ph;
    mark_t q;
    while (snail_mark(&q))
        ;
    L_.t += dt;
    if (v->lift < 5u) {                              /* the sound says */
        if (v->lift != L_.heard) {
            L_.heard = v->lift;
            L_.due = v->lift + 1u;
        }
        if (L_.due) {                                /* (from wherever we were with another sound: but doors that are open have to shut first, and shut ones to open. They were the one, and then the other) */
            const uint32_t to = L_.due - 1u;
            if (to < L_OPEN && L_.open > 0.01f) {
                if (r != L_SHUTS) {
                    const float was = L_.open;
                    lift_to(L_SHUTS);
                    while (L_.t < 2.4f && 1.0f - smooth_(fm_clampf(L_.t * 0.42f, 0.0f, 1.0f)) > was)         /* (from as far as they are open) */
                        L_.t += 0.04f;
                }
            } else if (to == L_OPEN && L_.open < 0.99f) {
                if (r != L_OPENS) {
                    const float was = L_.open;
                    lift_to(L_OPENS);
                    while (L_.t < 2.8f && smooth_(fm_clampf((L_.t - 0.5f) * 0.45f, 0.0f, 1.0f)) < was)
                        L_.t += 0.04f;
                }
            } else {
                if (to != r)
                    lift_to(to);
                L_.due = 0u;
            }
        }
    } else {
        L_.left -= dt * pace;
        if (L_.left <= 0.0f && !(F.phase != F_LIVE && r == L_OPEN)) {
            r = (r + 1u) % 5u;
            L_.left = LAST[r] * (r == L_RIDE || r == L_OPEN ? span_(0.75f, 1.35f) : 1.0f);
            lift_to(r);
        }
    }
    /* the floors go by: a number each, and in the crack between the doors its light, down or up */
    ease(&L_.speed, L_.ph == L_RIDE ? 1.0f : L_.ph == L_SLOW ? 0.35f : 0.0f, dt * 1.1f);
    if (L_.ph <= L_SLOW) {
        L_.next -= dt * pace * L_.speed * 0.52f;
        if (L_.next <= 0.0f) {
            L_.next += 1.0f;
            lift_floor();
        }
    }
    L_.fade = fm_minf(1.0f, L_.fade + dt * 5.0f);
    L_.open = L_.ph == L_OPENS ? smooth_(fm_clampf((L_.t - 0.5f) * 0.45f, 0.0f, 1.0f)) : L_.ph == L_OPEN ? 1.0f : L_.ph == L_SHUTS ? 1.0f - smooth_(fm_clampf(L_.t * 0.42f, 0.0f, 1.0f)) : 0.0f;
    L_.light = K.lit * 1.12f;
    if (L_.floor == FL_OFFICE)                       /* (one of its lights is not well: slowly) */
        L_.light *= 0.92f + 0.08f * sine(K.t * 0.31f) * sine(K.t * 0.11f);
    for (i = 0; i < 256u; i++) {                     /* light and dark: warm, as it is in there */
        const float l = (float)i * (1.0f / 255.0f) * K.lit * (1.06f + 0.05f * K.tide);
        L_.lut[i] = (uint16_t)rgb_(l * 1.03f, l * 0.955f, l * 0.80f + 0.012f * K.lit);
    }
    L_.grain = rnd();
}
static OWN_FN void lift_band(uint16_t *px, int32_t y0, int32_t rows)
{
    const float ox = (float)LDX * L_.open;
    const int32_t oi = (int32_t)ox;
    const uint32_t part = (uint32_t)(int32_t)((ox - (float)oi) * 32.0f), light = (uint32_t)(int32_t)(255.0f * fm_minf(1.0f, K.lit));
    int32_t x, y;
    uint32_t g = L_.grain ^ (uint32_t)y0 * 2654435761u, i;
    uint16_t *o = px;
    for (y = y0; y < y0 + rows; y++, o += W) {
        const uint8_t *p = fb + y * W;
        for (x = 0; x < W; x++) {                    /* (a grain of a quarter of a step, so that the steel has no steps in it) */
            const uint32_t v = (uint32_t)p[x] + (((uint32_t)x * 5u ^ (uint32_t)y * 3u) & 3u);
            o[x] = L_.lut[v > 255u ? 255u : v];
        }
        if (y >= LDY && y < LDB) {
            if (oi || part) {                        /* the doors, so far apart */
                for (x = 120 - LDX; x < 120 - oi; x++)
                    o[x] = L_.lut[p[x + oi]];
                for (x = 119 + LDX; x >= 120 + oi; x--)
                    o[x] = L_.lut[p[x - oi]];
                for (x = 120 - oi - 1; x <= 120 + oi; x++) {
                    uint32_t c;
                    if (x < 120 - LDX || x >= 120 + LDX)
                        continue;
                    g = g * 1664525u + 1013904223u;
                    if (x & 1 && x > 120 - oi + 5 && x < 119 + oi - 5) {          /* (every other dot of it; the others are between) */
                        const uint32_t a = o[x - 1], b = floor_dot((float)x + 1.5f, (float)y + 0.5f, g >> 20);
                        o[x] = (uint16_t)((a & b) + (((a ^ b) & 0xF7DEu) >> 1));
                        o[++x] = (uint16_t)b;
                        continue;
                    }
                    c = floor_dot((float)x + 0.5f, (float)y + 0.5f, g >> 20);
                    if (x == 120 - oi - 1 || x == 120 + oi)              /* (the dot a door ends in) */
                        c = mix565(o[x], c, part);
                    else if (x < 120 - oi + 5 || x > 119 + oi - 5) {     /* (its shadow) */
                        const int32_t e = x < 120 ? x - (120 - oi) : 119 + oi - x;
                        c = mix565(c, 0u, (uint32_t)(15 - 3 * e));
                    }
                    o[x] = (uint16_t)c;
                }
            } else if (L_.speed > 0.02f) {           /* the crack between them: a floor goes by */
                const float at = L_.next - fm_floorf(L_.next), gy = L_.up ? 56.0f + 190.0f * (1.0f - at) - 15.0f : 56.0f + 190.0f * at - 15.0f, e = bump((float)y - gy, 26.0f);
                const uint32_t k = (uint32_t)(int32_t)(26.0f * e * e * fm_minf(1.0f, L_.speed) * fm_minf(1.0f, K.lit));
                if (k) {
                    o[119] = (uint16_t)mix565(o[119], 0xFF37u, k);
                    o[120] = (uint16_t)mix565(o[120], 0xFF37u, k);
                    for (i = 1; i < 8u; i++) {
                        o[119 - i] = (uint16_t)mix565(o[119 - i], 0xE613u, k * (8u - i) >> 5);
                        o[120 + i] = (uint16_t)mix565(o[120 + i], 0xE613u, k * (8u - i) >> 5);
                    }
                }
            }
        }
        if (y >= 26 && y < 43) {                     /* the number: little lamps, seven rows of them */
            const float ry = ((float)(y - 26) + 0.5f) * (7.0f / 17.0f), cy = frac_(ry) - 0.5f;
            const uint32_t r = (uint32_t)(int32_t)ry, a = L_.was[r], b = L_.now[r];
            for (x = 98; x < 142; x++) {
                const float rx = ((float)(x - 98) + 0.5f) * (18.0f / 44.0f), cx = frac_(rx) - 0.5f, d = cx * cx + cy * cy;
                const uint32_t bit = 17u - (uint32_t)(int32_t)rx, on = (a >> bit & 1u ? 1.0f - L_.fade : 0.0f) + (b >> bit & 1u ? L_.fade : 0.0f) > 0.0f;
                const float s = ((a >> bit & 1u ? 1.0f - L_.fade : 0.0f) + (b >> bit & 1u ? L_.fade : 0.0f)) * fm_clampf(1.35f - 4.6f * d, 0.0f, 1.0f);
                if (on)
                    o[x] = (uint16_t)mix565(o[x], 0xFCC8u, (uint32_t)(int32_t)(31.0f * s) * light >> 8);
            }
        }
        if (y >= 98 && y < 186)                      /* the buttons that somebody pressed */
            for (i = 0; i < 2u; i++) {
                const uint32_t row_ = (uint32_t)(y - 98) / 11u, id = row_ * 2u + i;
                if (L_.lit >> id & 1u) {
                    const float cy = (float)y + 0.5f - 98.0f - 11.0f * (float)row_ - 5.5f, cx0 = i ? 201.5f : 193.5f;
                    for (x = (int32_t)cx0 - 5; x < (int32_t)cx0 + 6; x++) {
                        const float cx = (float)x + 0.5f - cx0, d = fm_sqrtf(cx * cx + cy * cy), s = bump(d - 3.2f, 1.7f) + 0.35f * bump(d, 6.0f);
                        if (s > 0.0f)
                            o[x] = (uint16_t)mix565(o[x], 0xFCC8u, (uint32_t)(int32_t)(30.0f * fm_minf(1.0f, s)) * light >> 8);
                    }
                }
            }
    }
    for (i = 0; i < (uint32_t)(rows * W) / 2u; i++) {
        uint32_t *w = (uint32_t *)(void *)px + i;
        *w = (*w >> 8 & 0x00FF00FFu) | (*w & 0x00FF00FFu) << 8;
    }
}
#undef L_
