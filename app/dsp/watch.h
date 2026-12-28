/* SPDX-License-Identifier: MPL-2.0 */
/* WATCH (part of look.c): somebody has to look at the cameras. (The owner's: "you could subtly move things or take things away so it becomes like a sort of
 * hypnotising memory game", and "Watch needs to be scary too though".)
 *
 * Six rooms, a camera in the corner of each, one shown at a time and dissolved into the next. Nothing in them ever moves. But when a room comes round again something in
 * it may have: a chair stands elsewhere, or faces the camera; the picture is gone; a light is out. To begin with there are two rooms, and small things; then more of both. What
 * is moved is moved while nobody is looking, and it is never said, nor whether you were right. After a while there is somebody at the far end of the corridor. They don't
 * move either. They are nearer the next time. And when it has all gone on long enough, everything is as it was in the beginning.
 *
 * A picture that doesn't move can be drawn properly: the next room is worked out while this one is looked at, a few hundred dots a frame, each a line of sight into a room of
 * boxes, balls and drums, and from what it meets three more to each light, so the shadows are soft. Six bits a dot, packed, so that it fits beside the one that is seen */
#define V_ M.watch
#define NROOM 6u
#define NOB 9u
enum { P_BOX, P_BALL, P_DRUM };
enum { X_NONE, X_CHAIR, X_TABLE, X_BED, X_CABINET, X_LAMP, X_TV, X_BALL, X_PHONE, X_SHELF, X_CARTON, X_TROLLEY, X_COATS, X_DOLL, X_FRAME, X_STOOL, X_WHO, NTHING };
#define X_GLOW 255u
typedef struct { uint8_t what, shade; int8_t a[6]; } prim_t;                  /* a box: from, to; a ball: middle, how big; a drum, standing: middle, from, to, how wide. In 2 cm */
#define BX(x0, y0, z0, x1, y1, z1, s) {P_BOX, s, {x0, y0, z0, x1, y1, z1}}
#define BL(x, y, z, r, s) {P_BALL, s, {x, y, z, r, 0, 0}}
#define DR(x, y, z0, z1, r, s) {P_DRUM, s, {x, y, z0, z1, r, 0}}
static const prim_t THING[] = {
    /* chair: it looks along +y */
    BX(-11, -11, 22, 11, 11, 24, 120), BX(-11, -11, 24, 11, -9, 46, 120), BX(-11, -11, 0, -9, -9, 22, 70), BX(9, -11, 0, 11, -9, 22, 70), BX(-11, 9, 0, -9, 11, 22, 70), BX(9, 9, 0, 11, 11, 22, 70),
    /* table */
    BX(-32, -20, 35, 32, 20, 37, 150), BX(-30, -18, 0, -28, -16, 35, 80), BX(28, -18, 0, 30, -16, 35, 80), BX(-30, 16, 0, -28, 18, 35, 80), BX(28, 16, 0, 30, 18, 35, 80),
    /* bed */
    BX(-24, -50, 14, 24, 50, 18, 90), BX(-23, -49, 18, 23, 49, 27, 200), BX(-24, 50, 0, 24, 52, 48, 100), BX(-24, -52, 0, 24, -50, 34, 100), BX(-17, 34, 27, 17, 47, 32, 225), BX(-23, -46, 27, 23, 14, 29, 130),
    /* cabinet */
    BX(-13, -14, 0, 13, 14, 66, 110), BX(-12, 14, 46, 12, 15, 64, 135), BX(-12, 14, 25, 12, 15, 44, 135), BX(-12, 14, 3, 12, 15, 23, 135),
    /* lamp */
    DR(0, 0, 0, 2, 11, 60), DR(0, 0, 2, 66, 1, 60), DR(0, 0, 62, 80, 12, X_GLOW),
    /* television, on legs */
    BX(-20, -12, 24, 20, 12, 52, 50), BX(-16, 12, 27, 16, 13, 49, X_GLOW), BX(-17, -9, 0, -15, 9, 24, 40), BX(15, -9, 0, 17, 9, 24, 40),
    /* ball */
    BL(0, 0, 11, 11, 170),
    /* small table with a telephone on it */
    BX(-14, -14, 28, 14, 14, 30, 120), DR(0, 0, 0, 28, 2, 60), DR(0, 0, 0, 2, 10, 60), BX(-7, -6, 30, 7, 6, 34, 26), BX(-10, -2, 34, 10, 2, 37, 26),
    /* shelves */
    BX(-34, -10, 0, -32, 10, 92, 90), BX(32, -10, 0, 34, 10, 92, 90), BX(-32, -10, 12, 32, 10, 14, 105), BX(-32, -10, 38, 32, 10, 40, 105), BX(-32, -10, 64, 32, 10, 66, 105), BX(-28, -7, 14, -8, 8, 30, 140), BX(4, -7, 40, 26, 8, 54, 120), BX(-24, -7, 66, -2, 8, 80, 150),
    /* cartons */
    BX(-16, -14, 0, 16, 14, 24, 140), BX(-13, -13, 24, 15, 11, 45, 125), BX(-9, -9, 45, 9, 10, 58, 150),
    /* trolley */
    BX(-20, -32, 36, 20, 32, 38, 170), BX(-20, -32, 12, 20, 32, 14, 130), BX(-20, -32, 4, -18, -30, 48, 110), BX(18, -32, 4, 20, -30, 48, 110), BX(-20, 30, 4, -18, 32, 38, 110), BX(18, 30, 4, 20, 32, 38, 110),
    /* a stand with a coat on it, and a hat */
    DR(0, 0, 0, 90, 1, 50), DR(0, 0, 0, 2, 12, 50), DR(0, 0, 36, 74, 11, 34), BL(0, 0, 74, 11, 34), DR(0, 0, 88, 90, 11, 40), DR(0, 0, 90, 96, 7, 40),
    /* a doll, sitting */
    BL(0, 0, 24, 7, 215), BX(-5, -4, 0, 5, 4, 17, 90), BX(-5, 4, 0, -2, 16, 3, 200), BX(2, 4, 0, 5, 16, 3, 200), BL(0, -1, 27, 7, 40), BX(-8, -2, 4, -5, 2, 15, 200), BX(5, -2, 4, 8, 2, 15, 200),
    /* a picture on the wall: it hangs, facing +y */
    BX(-17, 0, 66, 17, 2, 108, 45), BX(-14, 2, 69, 14, 3, 105, 150), BL(0, -1, 91, 7, 215), BX(-9, 2, 69, 9, 4, 81, 50),
    /* stool */
    DR(0, 0, 21, 23, 9, 130), DR(0, 0, 0, 21, 2, 70), DR(0, 0, 0, 2, 8, 70),
    /* somebody */
    BL(0, 0, 97, 6, 9), DR(0, 0, 50, 86, 9, 5), BL(0, 0, 85, 10, 5), BX(-13, -3, 34, -10, 3, 84, 5), BX(10, -3, 34, 13, 3, 84, 5), DR(-5, 0, 0, 52, 5, 5), DR(5, 0, 0, 52, 5, 5),
};
static const uint8_t FROM[NTHING + 1] = {0, 0, 6, 11, 17, 21, 24, 28, 29, 34, 42, 45, 51, 57, 64, 68, 71, 78};
static const uint8_t ROUND[NTHING] = {0, 27, 44, 62, 37, 41, 32, 11, 26, 58, 34, 45, 50, 19, 26, 14, 52};          /* half as wide as it is, or as high, the more: 2 cm */
static const uint8_t TALL[NTHING] = {0, 23, 18, 24, 33, 40, 26, 11, 18, 46, 29, 24, 48, 16, 88, 11, 50};           /* where its middle is */
static const uint8_t WIDE[NTHING] = {0, 17, 40, 58, 20, 13, 24, 12, 15, 36, 22, 38, 13, 17, 17, 10, 14};           /* what it needs of the floor */
enum { OB_CEIL = 1, OB_WALL = 2 };
enum { R_WARD, R_HALL, R_OFFICE, R_STORE, R_CHILDREN, R_WAITING };

static uint32_t wdice(uint32_t n) { return (rnd() >> 9) % n; }
static float wspan(float a, float b) { return a + (b - a) * unit(); }
static wob_t *put_in(wroom_t *r, uint32_t kind, float x, float y, float turn_, uint32_t flags)
{
    uint32_t i;
    for (i = 0; i < NOB; i++)
        if (!r->ob[i].kind) {
            wob_t *o = &r->ob[i];
            o->kind = (uint8_t)kind;
            o->x = (uint8_t)(int32_t)(x * 20.0f + 0.5f);
            o->y = (uint8_t)(int32_t)(y * 20.0f + 0.5f);
            o->turn = (uint8_t)(uint32_t)(int32_t)((turn_ - fm_floorf(turn_)) * 256.0f);
            o->flags = (uint8_t)flags;
            return o;
        }
    return 0;
}
/* the rooms, as they are to begin with. The camera is in the corner by 0, 0; the door is in the wall opposite */
static void rooms_new(void)
{
    uint32_t i, k;
    for (i = 0; i < sizeof V_.room; i++)
        ((uint8_t *)V_.room)[i] = 0u;
    for (i = 0; i < NROOM; i++) {
        wroom_t *r = &V_.room[i];
        r->kind = (uint8_t)i;
        r->flip = (uint8_t)wdice(2u);
        r->lights = 7u;
        r->w = 4.6f;
        r->d = 5.4f;
        r->door = 1.2f + 0.4f * unit();
        r->papers = (uint8_t)wdice(4u);
        if (i == R_WARD) {
            put_in(r, X_BED, 3.3f, 3.9f, 0.0f, 0u);
            put_in(r, X_CHAIR, 1.9f, 3.6f, 0.62f, 0u);
            put_in(r, X_CABINET, 4.2f, 1.6f, 0.25f, 0u);
            put_in(r, X_TROLLEY, 1.0f, 4.3f, 0.02f, 0u);
            put_in(r, X_FRAME, 3.5f, 5.38f, 0.5f, OB_WALL);
            put_in(r, X_STOOL, 2.7f, 2.4f, 0.0f, 0u);
        } else if (i == R_HALL) {
            r->w = 2.5f;
            r->d = 12.4f;
            r->door = 0.75f;
            put_in(r, X_CHAIR, 2.05f, 3.4f, 0.25f, 0u);
            put_in(r, X_TROLLEY, 0.55f, 5.6f, 0.0f, 0u);
            put_in(r, X_CHAIR, 2.05f, 7.6f, 0.25f, 0u);
            put_in(r, X_FRAME, 2.48f, 4.9f, 0.25f, OB_WALL);
            put_in(r, X_STOOL, 0.45f, 8.8f, 0.0f, 0u);
        } else if (i == R_OFFICE) {
            put_in(r, X_TABLE, 2.7f, 3.6f, 0.02f, 0u);
            put_in(r, X_CHAIR, 2.6f, 4.45f, 0.5f, 0u);
            put_in(r, X_CABINET, 4.2f, 4.8f, 0.25f, 0u);
            put_in(r, X_LAMP, 0.5f, 5.0f, 0.0f, 0u);
            put_in(r, X_PHONE, 3.9f, 2.1f, 0.1f, 0u);
            put_in(r, X_COATS, 1.35f, 3.7f, 0.0f, 0u);
            put_in(r, X_FRAME, 3.2f, 5.38f, 0.5f, OB_WALL);
        } else if (i == R_STORE) {
            put_in(r, X_SHELF, 4.3f, 3.4f, 0.25f, 0u);
            put_in(r, X_SHELF, 3.4f, 5.15f, 0.5f, 0u);
            put_in(r, X_CARTON, 1.5f, 4.3f, 0.06f, 0u);
            put_in(r, X_CARTON, 3.0f, 2.4f, 0.86f, 0u);
            put_in(r, X_BALL, 2.0f, 3.1f, 0.0f, 0u);
            put_in(r, X_STOOL, 0.8f, 3.4f, 0.0f, 0u);
        } else if (i == R_CHILDREN) {
            for (k = 0; k < 5u; k++) {               /* chairs, in a ring, that all look at the middle of it; there are six places */
                float a = (float)k / 6.0f + 0.04f;
                put_in(r, X_CHAIR, 2.5f + 1.15f * cosine(a), 3.35f + 1.15f * sine(a), a + 0.25f, 0u);
            }
            put_in(r, X_BALL, 2.5f, 3.3f, 0.0f, 0u);
            put_in(r, X_DOLL, 4.2f, 4.9f, 0.40f, 0u);
        } else {
            put_in(r, X_CHAIR, 1.4f, 5.0f, 0.5f, 0u);
            put_in(r, X_CHAIR, 2.1f, 5.0f, 0.5f, 0u);
            put_in(r, X_CHAIR, 4.2f, 3.6f, 0.25f, 0u);
            put_in(r, X_TV, 3.9f, 1.7f, 0.17f, 0u);
            put_in(r, X_PHONE, 4.1f, 4.8f, 0.0f, 0u);
            put_in(r, X_TABLE, 2.2f, 3.3f, 0.0f, 0u);
        }
    }
}
/* ------------------------------------------------------------ what it looks like --- */
static uint32_t whash(int32_t x, int32_t y, uint32_t k)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + k * 2246822519u;
    h = (h ^ h >> 13) * 1274126177u;
    return h ^ h >> 16;
}
typedef struct { float o[3], d[3]; } wray_t;
typedef struct { float t, n[3]; uint32_t shade, thing; } whit_t;
/* the nearest thing along a line. Or (n: 0) whether there is any at all before h->t */
static int things(const wray_t *y, whit_t *h, int any)
{
    const wroom_t *r = &V_.room[V_.next];
    uint32_t i, j;
    int found = 0;
    for (i = 0; i <= NOB; i++) {
        const wob_t *o = i < NOB ? &r->ob[i] : &V_.who;
        const uint32_t kind = o->kind;
        const float big = 0.02f * (float)ROUND[kind], up = 0.02f * (float)TALL[kind], ceil_ = o->flags & OB_CEIL ? 2.7f : 0.0f;
        float c, s, b, q, p[3], e[3], v[3];
        if (!kind)
            continue;
        p[0] = y->o[0] - (float)o->x * 0.05f;        /* its own idea of where we are */
        p[1] = y->o[1] - (float)o->y * 0.05f;
        p[2] = y->o[2];
        v[2] = p[2] - (ceil_ > 0.0f ? ceil_ - up : up);
        b = p[0] * y->d[0] + p[1] * y->d[1] + v[2] * y->d[2];
        q = p[0] * p[0] + p[1] * p[1] + v[2] * v[2] - big * big;
        if (q > 0.0f && (b > 0.0f || b * b < q))     /* (it goes by) */
            continue;
        if (q > 0.0f && -b - big > h->t)
            continue;
        c = cosine((float)o->turn * (1.0f / 256.0f));
        s = sine((float)o->turn * (1.0f / 256.0f));
        e[0] = c * y->d[0] + s * y->d[1];
        e[1] = c * y->d[1] - s * y->d[0];
        e[2] = y->d[2];
        b = c * p[0] + s * p[1];
        p[1] = (c * p[1] - s * p[0]) * 50.0f;
        p[0] = b * 50.0f;
        p[2] *= 50.0f;
        if (ceil_ > 0.0f) {                          /* (it stands on the ceiling) */
            p[2] = 50.0f * ceil_ - p[2];
            e[2] = -e[2];
        }
        for (j = 0; j < 3u; j++)
            v[j] = 0.02f / (fm_fabsf(e[j]) < 1e-5f ? (e[j] < 0.0f ? -1e-5f : 1e-5f) : e[j]);
        for (j = FROM[kind]; j < FROM[kind + 1u]; j++) {
            const prim_t *m = &THING[j];
            const int8_t *a = m->a;
            float t, n0, n1, n2;
            if (any && m->shade == X_GLOW)
                continue;
            if (m->what == P_BOX) {
                float x0 = ((float)a[0] - p[0]) * v[0], x1 = ((float)a[3] - p[0]) * v[0], y0 = ((float)a[1] - p[1]) * v[1], y1 = ((float)a[4] - p[1]) * v[1], z0 = ((float)a[2] - p[2]) * v[2], z1 = ((float)a[5] - p[2]) * v[2], in_x = fm_minf(x0, x1), in_y = fm_minf(y0, y1), in_z = fm_minf(z0, z1), out;
                t = fm_maxf(in_x, fm_maxf(in_y, in_z));
                out = fm_minf(fm_maxf(x0, x1), fm_minf(fm_maxf(y0, y1), fm_maxf(z0, z1)));
                if (t > out || t < 0.001f || t >= h->t)
                    continue;
                n0 = t == in_x ? (e[0] > 0.0f ? -1.0f : 1.0f) : 0.0f;
                n1 = t != in_x && t == in_y ? (e[1] > 0.0f ? -1.0f : 1.0f) : 0.0f;
                n2 = t != in_x && t != in_y ? (e[2] > 0.0f ? -1.0f : 1.0f) : 0.0f;
            } else if (m->what == P_BALL) {
                float x0 = p[0] - (float)a[0], y0 = p[1] - (float)a[1], z0 = p[2] - (float)a[2], bb = x0 * e[0] + y0 * e[1] + z0 * e[2], cc = x0 * x0 + y0 * y0 + z0 * z0 - (float)(a[3] * a[3]), dd = bb * bb - cc, k = 1.0f / (float)a[3];
                if (dd < 0.0f)
                    continue;
                t = (-bb - fm_sqrtf(dd));
                n0 = (x0 + t * e[0]) * k;
                n1 = (y0 + t * e[1]) * k;
                n2 = (z0 + t * e[2]) * k;
                t *= 0.02f;
                if (t < 0.001f || t >= h->t)
                    continue;
            } else {
                float x0 = p[0] - (float)a[0], y0 = p[1] - (float)a[1], rr = (float)a[4], aa = e[0] * e[0] + e[1] * e[1] + 1e-7f, bb = x0 * e[0] + y0 * e[1], cc = x0 * x0 + y0 * y0 - rr * rr, dd = bb * bb - aa * cc, z0 = ((float)a[2] - p[2]) * v[2], z1 = ((float)a[3] - p[2]) * v[2], in_z = fm_minf(z0, z1), side, out;
                if (dd < 0.0f)
                    continue;
                dd = fm_sqrtf(dd);
                side = (-bb - dd) / aa * 0.02f;
                out = fm_minf((-bb + dd) / aa * 0.02f, fm_maxf(z0, z1));
                t = fm_maxf(side, in_z);
                if (t > out || t < 0.001f || t >= h->t)
                    continue;
                n0 = n1 = 0.0f;
                n2 = e[2] > 0.0f ? -1.0f : 1.0f;
                if (side > in_z) {
                    n0 = (x0 + t * 50.0f * e[0]) / rr;
                    n1 = (y0 + t * 50.0f * e[1]) / rr;
                    n2 = 0.0f;
                }
            }
            if (any)
                return 1;
            found = 1;
            h->t = t;
            h->n[0] = c * n0 - s * n1;
            h->n[1] = c * n1 + s * n0;
            h->n[2] = ceil_ > 0.0f ? -n2 : n2;
            h->shade = m->shade;
            h->thing = i;
        }
    }
    return found;
}
#define ROOF 2.7f
static float lit_by(const float *p, const float *n, const float *l, float strong, float wide, uint32_t many, uint32_t *g)
{
    float all = 0.0f;
    uint32_t k;
    for (k = 0; k < many; k++) {
        wray_t y;
        whit_t h;
        float dd, len, f;
        *g = *g * 1664525u + 1013904223u;
        y.d[0] = l[0] + wide * ((float)(*g >> 24) * (1.0f / 128.0f) - 1.0f) - p[0];
        y.d[1] = l[1] + wide * ((float)(*g >> 16 & 255u) * (1.0f / 128.0f) - 1.0f) - p[1];
        y.d[2] = l[2] - p[2];
        dd = y.d[0] * y.d[0] + y.d[1] * y.d[1] + y.d[2] * y.d[2];
        len = fm_sqrtf(dd + 1e-6f);
        f = (y.d[0] * n[0] + y.d[1] * n[1] + y.d[2] * n[2]) / len;
        if (f <= 0.0f)
            continue;
        f *= strong / (0.35f + dd);
        if (f < 0.002f)
            continue;
        y.d[0] /= len;
        y.d[1] /= len;
        y.d[2] /= len;
        y.o[0] = p[0] + n[0] * 0.012f;
        y.o[1] = p[1] + n[1] * 0.012f;
        y.o[2] = p[2] + n[2] * 0.012f;
        h.t = len - 0.03f;
        if (!things(&y, &h, 1))
            all += f;
    }
    return all / (float)many;
}
/* one dot of the next room, 0..63 */
static uint32_t wsight(int32_t px, int32_t py, float ax, float ay)
{
    const wroom_t *r = &V_.room[V_.next];
    const float w = r->w, d = r->d;
    wray_t y;
    whit_t h;
    float u = ((float)px - 120.0f + ax) * (1.0f / 120.0f), v = ((float)py - 120.0f + ay) * (1.0f / 120.0f), rr = u * u + v * v, k = 0.74f * (0.86f + 0.17f * rr), len, p[3], l, a, beyond = 0.0f, lamp[3];
    uint32_t g = whash(px, py, 7u + V_.turns + (ax > 0.5f ? 99u : 0u)), i, on = r->lights;
    if (r->flip)
        u = -u;
    u *= k;
    v *= k;
    y.d[0] = V_.fx + V_.rx * u - V_.fx * V_.dip * v;
    y.d[1] = V_.fy + V_.ry * u - V_.fy * V_.dip * v;
    y.d[2] = V_.fz - v * V_.uz;
    len = 1.0f / fm_sqrtf(y.d[0] * y.d[0] + y.d[1] * y.d[1] + y.d[2] * y.d[2]);
    for (i = 0; i < 3u; i++)
        y.d[i] *= len;
    y.o[0] = V_.cam[0];
    y.o[1] = V_.cam[1];
    y.o[2] = V_.cam[2];
    /* the room itself: which of its sides */
    h.n[0] = h.n[1] = h.n[2] = 0.0f;
    h.shade = 0u;
    h.thing = 99u;
    h.t = y.d[2] < 0.0f ? -y.o[2] / y.d[2] : (ROOF - y.o[2]) / fm_maxf(y.d[2], 1e-5f);
    h.n[2] = y.d[2] < 0.0f ? 1.0f : -1.0f;
    a = y.d[0] > 0.0f ? (w - y.o[0]) / fm_maxf(y.d[0], 1e-5f) : -y.o[0] / fm_minf(y.d[0], -1e-5f);
    if (a < h.t) {
        h.t = a;
        h.n[2] = 0.0f;
        h.n[0] = y.d[0] > 0.0f ? -1.0f : 1.0f;
    }
    a = y.d[1] > 0.0f ? (d - y.o[1]) / fm_maxf(y.d[1], 1e-5f) : -y.o[1] / fm_minf(y.d[1], -1e-5f);
    if (a < h.t) {
        h.t = a;
        h.n[0] = h.n[2] = 0.0f;
        h.n[1] = y.d[1] > 0.0f ? -1.0f : 1.0f;
    }
    things(&y, &h, 0);
    for (i = 0; i < 3u; i++)
        p[i] = y.o[i] + h.t * y.d[i];
    if (h.shade)
        l = (float)h.shade * (1.0f / 255.0f);
    else {
        uint32_t s = (whash((int32_t)(p[0] * 40.0f), (int32_t)(p[1] * 40.0f), (uint32_t)(int32_t)(p[2] * 40.0f)) & 15u);
        l = 1.0f + 0.006f * ((float)s - 7.5f);
        if (h.n[2] > 0.0f) {                         /* the floor: squares */
            const int32_t sx = (int32_t)(p[0] * 2.5f), sy = (int32_t)(p[1] * 2.5f);
            const float ex = fm_fabsf(p[0] * 2.5f - (float)sx - 0.5f), ey = fm_fabsf(p[1] * 2.5f - (float)sy - 0.5f);
            l *= (sx ^ sy) & 1 ? 0.36f : 0.27f + 0.01f * (float)(whash(sx, sy, 3u) & 3u);
            if (fm_maxf(ex, ey) > 0.485f)
                l *= 0.7f;
        } else if (h.n[2] < 0.0f) {                  /* overhead: tiles; and the lights */
            const float ex = p[0] * (1.0f / 0.6f), ey = p[1] * (1.0f / 0.6f), fx = ex - (float)(int32_t)ex, fy = ey - (float)(int32_t)ey;
            l *= fm_minf(fm_minf(fx, 1.0f - fx), fm_minf(fy, 1.0f - fy)) < 0.02f ? 0.42f : 0.66f;
            for (i = 0; i < V_.nlight; i++)
                if (fm_fabsf(p[0] - V_.light[i][0]) < 0.30f && fm_fabsf(p[1] - V_.light[i][1]) < 0.62f) {
                    if (on >> i & 1u)
                        return 63u;
                    l = 0.30f;
                }
        } else {                                     /* the walls: paint, darker to the height of a chair; and the door */
            const float x = h.n[0] != 0.0f ? p[1] : p[0];
            l *= p[2] < 0.10f ? 0.20f : p[2] < 1.08f ? 0.40f : p[2] < 1.12f ? 0.24f : 0.62f;
            if (r->papers == 1u && p[2] > 1.12f)
                l *= ((int32_t)(x * 8.0f) & 1) ? 1.0f : 0.92f;
            if (h.n[1] < 0.0f) {
                const float e = fm_fabsf(x - r->door);
                if (e < 0.50f && p[2] < 2.12f) {
                    l = 0.22f;
                    if (e < 0.44f && p[2] < 2.06f) {
                        if (r->open == 0u) {         /* shut */
                            l = 0.44f * (e > 0.30f || p[2] < 0.25f || p[2] > 1.85f || fm_fabsf(p[2] - 1.05f) < 0.08f ? 1.0f : 0.90f);
                            if (x - r->door > 0.32f && fm_fabsf(p[2] - 1.0f) < 0.035f)
                                l = 0.8f;
                        } else if (r->open == 1u)    /* open, and no light in there at all */
                            return (g >> 27) == 0u ? 1u : 0u;
                        else {                       /* open, and a light on somewhere beyond it */
                            beyond = 0.30f + 0.32f * (p[2] * 0.5f) + 0.12f * (x - r->door);
                            l = beyond;
                            return (uint32_t)clamp_((int32_t)(63.0f * fm_sqrtf(l) + 0.5f), 0, 63);
                        }
                    }
                }
            }
        }
    }
    if (h.shade == X_GLOW) {
        const wob_t *o = &r->ob[h.thing < NOB ? h.thing : 0u];
        if (o->kind == X_TV)                         /* on, and nothing on it */
            return on & 8u ? 34u + (whash(px, py, 11u) & 15u) + (py & 1 ? 0u : 7u) : 3u;
        if (on & 8u)
            return 60u;
        l = 0.55f;
    }
    /* the light on it */
    a = 0.0f;
    for (i = 0; i < V_.nlight; i++)
        if (on >> i & 1u) {
            lamp[0] = V_.light[i][0];
            lamp[1] = V_.light[i][1];
            lamp[2] = ROOF - 0.03f;
            a += lit_by(p, h.n, lamp, r->kind == R_HALL ? 3.1f : 4.6f, 0.30f, 2u, &g);
        }
    if (on & 8u && V_.glow[2] > 0.0f)
        a += lit_by(p, h.n, V_.glow, 0.42f, 0.10f, 2u, &g);
    if (r->open == 2u) {                             /* and what comes in at the door */
        lamp[0] = r->door;
        lamp[1] = d - 0.12f;
        lamp[2] = 1.3f;
        if (h.n[1] >= 0.0f)
            a += lit_by(p, h.n, lamp, on & 7u ? 0.25f : 0.80f, 0.26f, 2u, &g);
    }
    {   /* what comes off the walls; less in the corners */
        float e = fm_minf(fm_minf(p[0], w - p[0]), fm_minf(p[1], d - p[1])), f = fm_minf(p[2], ROOF - p[2]), z = h.n[0] != 0.0f || h.n[1] != 0.0f ? f : e, eye = -(y.d[0] * h.n[0] + y.d[1] * h.n[1] + y.d[2] * h.n[2]);
        a += (0.012f + 0.050f * V_.many) * (0.45f + 0.55f * fm_minf(1.0f, z * 2.2f)) * (h.n[2] > 0.0f ? 1.0f : 0.8f);
        /* the camera has a small light of its own that nobody in the room can see: when the others are out it is all there is */
        a += (V_.many > 0.0f || r->open == 2u ? 0.05f : 0.85f) * eye / (0.8f + 0.55f * h.t * h.t);
    }
    l *= a;
    l *= 1.0f - 0.34f * fm_minf(rr, 1.9f);           /* (the glass is darker at its edge) */
    if (h.thing == NOB && V_.eyes) {                 /* (it comes back from the back of an eye) */
        const float ex = p[0] - V_.eye[0], ey = p[1] - V_.eye[1], ez = p[2] - 1.95f, side = fm_fabsf(-V_.look[1] * ex + V_.look[0] * ey);
        if (fm_fabsf(side - 0.045f) < 0.016f && fm_fabsf(ez) < 0.014f && V_.look[0] * ex + V_.look[1] * ey > 0.0f)
            l = 0.30f;
    }
    l = fm_sqrtf(fm_maxf(l, 0.0f)) * 1.02f;
    return (uint32_t)clamp_((int32_t)(63.0f * (l < 0.7f ? l : 0.7f + (l - 0.7f) * 0.62f) + (float)(g >> 28) * (1.0f / 16.0f)), 0, 63);
}
static uint32_t wdot(int32_t px, int32_t py) { return (wsight(px, py, 0.25f, 0.30f) + wsight(px, py, 0.75f, 0.70f) + 1u) >> 1; }         /* (twice, and what is between: its edges) */
/* everything about the room that is the same for every dot */
static void room_light(void)
{
    const wroom_t *r = &V_.room[V_.next];
    float a, c, s;
    uint32_t i;
    V_.nlight = r->kind == R_HALL ? 3u : 1u;
    for (i = 0, V_.many = 0.0f; i < V_.nlight; i++) {
        V_.light[i][0] = r->kind == R_HALL ? 1.25f : 0.5f * r->w;
        V_.light[i][1] = r->kind == R_HALL ? 2.2f + 3.9f * (float)i : 0.54f * r->d;
        V_.many += (float)(r->lights >> i & 1u) / (float)V_.nlight;
    }
    V_.glow[2] = 0.0f;
    for (i = 0; i < NOB; i++)
        if (r->ob[i].kind == X_LAMP || r->ob[i].kind == X_TV) {
            const float t = (float)r->ob[i].turn * (1.0f / 256.0f), f = r->ob[i].kind == X_TV ? 0.36f : 0.0f;
            V_.glow[0] = (float)r->ob[i].x * 0.05f - f * sine(t);
            V_.glow[1] = (float)r->ob[i].y * 0.05f + f * cosine(t);
            V_.glow[2] = r->ob[i].kind == X_TV ? 0.76f : 1.42f;
        }
    V_.cam[0] = r->kind == R_HALL ? 0.42f : 0.28f;
    V_.cam[1] = 0.26f;
    V_.cam[2] = r->kind == R_HALL ? 2.30f : 2.48f;
    a = r->kind == R_HALL ? 0.225f : 0.142f;         /* (turns, from along x) */
    c = cosine(a);
    s = sine(a);
    V_.dip = r->kind == R_HALL ? -0.22f : -0.50f;
    a = 1.0f / fm_sqrtf(1.0f + V_.dip * V_.dip);
    V_.fx = c * a;
    V_.fy = s * a;
    V_.fz = V_.dip * a;
    V_.uz = a;
    V_.rx = s;
    V_.ry = -c;
    if (V_.who.kind) {
        V_.eye[0] = (float)V_.who.x * 0.05f;
        V_.eye[1] = (float)V_.who.y * 0.05f;
        V_.look[0] = V_.cam[0] - V_.eye[0];
        V_.look[1] = V_.cam[1] - V_.eye[1];
        a = 1.0f / fm_sqrtf(V_.look[0] * V_.look[0] + V_.look[1] * V_.look[1] + 1e-4f);
        V_.look[0] *= a;
        V_.look[1] *= a;
    }
}
/* ------------------------------------------------------------ what is different --- */
static float to_camera(const wroom_t *r, const wob_t *o)       /* which way it would have to face */
{
    const float dx = (r->kind == R_HALL ? 0.42f : 0.28f) - (float)o->x * 0.05f, dy = 0.26f - (float)o->y * 0.05f;
    float a = 0.0f, best = -9.0f, t;
    for (t = 0.0f; t < 1.0f; t += 1.0f / 32.0f) {
        const float q = -sine(t) * dx + cosine(t) * dy;
        if (q > best) {
            best = q;
            a = t;
        }
    }
    return a;
}
static int free_at(const wroom_t *r, uint32_t kind, float x, float y, uint32_t but)
{
    const float me = 0.02f * (float)WIDE[kind];
    uint32_t i;
    if (x < me + 0.05f || y < me + 0.9f || x > r->w - me - 0.05f || y > r->d - me - 0.05f || x + y < 3.6f)
        return 0;
    if (r->kind != R_HALL && (y < 0.45f * x || (WIDE[kind] > 30u && x + y < 4.6f)))          /* (where the camera doesn't look; and nothing large stands in front of it) */
        return 0;
    for (i = 0; i < NOB; i++)
        if (r->ob[i].kind && i != but && !(r->ob[i].flags & (OB_WALL | OB_CEIL))) {
            const float dx = (float)r->ob[i].x * 0.05f - x, dy = (float)r->ob[i].y * 0.05f - y, w = me + 0.02f * (float)WIDE[r->ob[i].kind];
            if (dx * dx + dy * dy < w * w * 0.72f)
                return 0;
        }
    return 1;
}
static int moved(wroom_t *r, uint32_t i, float near_, float far_)
{
    wob_t *o = &r->ob[i];
    uint32_t n;
    for (n = 0; n < 30u; n++) {
        const float a = unit(), b = wspan(near_, far_), x = (float)o->x * 0.05f + b * cosine(a), y = (float)o->y * 0.05f + b * sine(a);
        if (free_at(r, o->kind, x, y, i)) {
            o->x = (uint8_t)(int32_t)(x * 20.0f + 0.5f);
            o->y = (uint8_t)(int32_t)(y * 20.0f + 0.5f);
            return 1;
        }
    }
    return 0;
}
static int looks(uint32_t kind) { return kind == X_CHAIR || kind == X_DOLL || kind == X_TV || kind == X_CABINET; }          /* (it has a front) */
/* one thing about a room is changed. How odd it may be goes by how long this has been going on: 0..1 */
static void change(wroom_t *r, float odd)
{
    uint32_t n, i, k, many = 0u;
    for (i = 0; i < NOB; i++)
        many += r->ob[i].kind != 0u;
    for (n = 0; n < 14u; n++) {
        const uint32_t what = wdice(odd < 0.25f ? 6u : odd < 0.5f ? 10u : 13u);
        wob_t *o;
        for (k = 0, i = wdice(NOB); k < NOB && !r->ob[i].kind; k++)
            i = (i + 1u) % NOB;
        o = &r->ob[i];
        if (!o->kind)
            return;
        if (what < 2u) {                             /* it stands somewhere else */
            if (!(o->flags & (OB_WALL | OB_CEIL)) && o->kind != X_BED && moved(r, i, 0.45f, 1.5f))
                return;
        } else if (what == 2u || what == 6u) {       /* it is gone; and may turn up in another room */
            if (many > 3u && o->kind != X_BED) {
                if (V_.nbag < 6u && !(o->flags & OB_WALL))
                    V_.bag[V_.nbag++] = o->kind;
                o->kind = X_NONE;
                return;
            }
        } else if (what == 3u) {                     /* it is turned */
            if (looks(o->kind) || o->kind == X_TROLLEY || o->kind == X_CARTON || o->kind == X_TABLE) {
                o->turn = (uint8_t)(o->turn + 40u + wdice(176u));
                return;
            }
        } else if (what == 4u) {                     /* something is here that was in another room */
            if (V_.nbag && many < NOB) {
                const uint32_t kind = V_.bag[V_.nbag - 1u];
                o = put_in(r, kind, 2.3f, 3.2f, unit(), 0u);
                if (o && moved(r, (uint32_t)(o - r->ob), 0.0f, 1.9f)) {
                    V_.nbag--;
                    return;
                }
                if (o)
                    o->kind = X_NONE;
            }
        } else if (what == 5u) {                     /* the door */
            r->open = (uint8_t)(r->open ? 0u : odd < 0.3f ? 2u : 1u + wdice(2u));
            return;
        } else if (what < 9u) {                      /* it faces the camera */
            if (looks(o->kind) && !(o->flags & OB_CEIL)) {
                o->turn = (uint8_t)(uint32_t)(int32_t)(to_camera(r, o) * 256.0f);
                if (odd > 0.6f)                      /* they all do */
                    for (k = 0; k < NOB; k++)
                        if (r->ob[k].kind == o->kind && !(r->ob[k].flags & OB_CEIL))
                            r->ob[k].turn = (uint8_t)(uint32_t)(int32_t)(to_camera(r, &r->ob[k]) * 256.0f);
                return;
            }
        } else if (what == 9u || what == 10u) {      /* a light has failed */
            for (k = 0, many = 0u; k < NROOM; k++)
                many += !(V_.room[k].lights & 7u);
            if (r->kind == R_HALL ? (r->lights & 7u) : many < 2u || r->lights == 0u) {
                r->lights = (uint8_t)(r->kind == R_HALL ? r->lights & ~(1u << (r->lights & 1u ? 0u : r->lights & 2u ? 1u : 2u)) : r->lights ? 0u : 7u);
                if (what == 9u && r->kind != R_HALL)
                    r->lights |= 8u;                 /* (or: only the lamp, or the television, is on) */
                return;
            }
        } else if (what == 11u) {                    /* it is on the ceiling */
            if (o->kind == X_CHAIR || o->kind == X_STOOL || o->kind == X_DOLL) {
                o->flags ^= OB_CEIL;
                return;
            }
        } else if (many < NOB && o->kind == X_CHAIR) {           /* and there is one more than there was */
            wob_t *q = put_in(r, X_CHAIR, (float)o->x * 0.05f, (float)o->y * 0.05f, 0.0f, 0u);
            if (q && moved(r, (uint32_t)(q - r->ob), 0.7f, 1.7f)) {
                q->turn = (uint8_t)(uint32_t)(int32_t)(to_camera(r, q) * 256.0f);
                return;
            }
            if (q)
                q->kind = X_NONE;
        }
    }
}
/* which room is next, and what has been done to it since; then it is begun */
static void next_room(void)
{
    const uint32_t many = V_.turns < 4u ? 2u : fm_minf((float)(2u + (V_.turns - 1u) / 5u), (float)NROOM) >= (float)NROOM ? NROOM : 2u + (V_.turns - 1u) / 5u;
    static const uint8_t IN[NROOM] = {R_OFFICE, R_CHILDREN, R_HALL, R_WARD, R_WAITING, R_STORE};         /* (the order they are let in) */
    uint32_t i, best = 0u, most = 0u, k;
    float odd = fm_clampf((float)V_.turns * (1.0f / 64.0f), 0.0f, 1.0f);
    wroom_t *r;
    for (i = 0; i < many; i++) {                     /* (the one that hasn't been seen for longest, more or less) */
        const uint32_t n = IN[i], since = (V_.room[n].seen ? V_.turns - V_.room[n].last : 60u) * 4u + wdice(5u);
        if (n != V_.now && since > most) {
            most = since;
            best = n;
        }
    }
    V_.who.kind = X_NONE;
    V_.eyes = 0u;
    if (V_.end) {                                    /* and in the end everything is as it was */
        if (--V_.end == 0u) {
            rooms_new();
            V_.turns = 0u;
            V_.nbag = 0u;
            V_.come = 0u;
            V_.now = 99u;
            best = IN[0];
        }
    }
    r = &V_.room[best];
    V_.next = best;
    if (r->seen) {
        k = V_.owed > 2u ? 2u : V_.owed;
        if (odd > 0.55f && k && unit() < 0.5f)
            k++;
        while (k--) {
            change(r, odd);
            V_.owed = V_.owed ? V_.owed - 1u : 0u;
        }
    }
    /* somebody */
    if (r->kind == R_HALL && V_.turns > 22u && !V_.end) {
        static const float AT[5] = {11.9f, 9.7f, 7.0f, 4.7f, 2.9f};
        if (V_.come < 5u && (V_.come || unit() < 0.7f)) {
            r->open = V_.come ? 1u : 0u;
            V_.who.kind = X_WHO;
            V_.who.x = (uint8_t)(V_.come == 4u ? 30u : 23u + (V_.come & 1u) * 4u);
            V_.who.y = (uint8_t)(int32_t)(AT[V_.come] * 20.0f);
            V_.come++;
            if (V_.come >= 3u)
                r->lights &= (uint8_t)~(1u << (V_.come == 3u ? 0u : V_.come == 4u ? 1u : 2u));
        } else if (V_.come == 5u) {                  /* and then there is nobody there; and the lights are on */
            r->lights = 7u;
            V_.come = 6u;
        }
    } else if (V_.come >= 6u && !V_.end && r->kind != R_HALL && V_.come++ == 7u) {
        r->lights = 0u;                              /* (they have gone somewhere) */
        V_.who.kind = X_WHO;
        V_.who.x = (uint8_t)(int32_t)((r->w - 0.42f) * 20.0f);
        V_.who.y = (uint8_t)(int32_t)((r->d - 0.45f) * 20.0f);
        for (i = 0; i < NOB; i++)
            if (r->ob[i].kind && r->ob[i].x > 70u && r->ob[i].y > 82u && !(r->ob[i].flags & OB_WALL))
                r->ob[i].kind = X_NONE;
        V_.eyes = 1u;
        V_.end = 7u;
    }
    if (V_.who.kind)
        V_.who.turn = (uint8_t)(uint32_t)(int32_t)(to_camera(r, &V_.who) * 256.0f);
    if (V_.who.kind && !(r->lights & 7u))
        V_.eyes = 1u;
    r->seen = 1u;
    r->last = (uint8_t)V_.turns;
    V_.at = 0;
    room_light();
}
/* ------------------------------------------------------------------- the picture --- */
static void watch_born(void)
{
    uint32_t i;
    for (i = 0; i < sizeof V_; i++)
        ((uint8_t *)&V_)[i] = 0u;
    V_.now = 99u;
    V_.tone = wdice(3u);
    V_.first = 1u;
    rooms_new();
    next_room();
    V_.left = 0.0f;
    V_.heard = 0xFFFFFFFFu;
    for (i = 0; i < LOOK_W * LOOK_W; i++)
        fb[i] = 6u;
}
static uint32_t kept(uint32_t i)                     /* six bits of it */
{
    const uint8_t *p = V_.pix + (i >> 2) * 3u;
    const uint32_t k = i & 3u;
    return k == 0u ? p[0] & 63u : k == 1u ? (uint32_t)(p[0] >> 6 | (p[1] & 15u) << 2) : k == 2u ? (uint32_t)(p[1] >> 4 | (p[2] & 3u) << 4) : p[2] >> 2;
}
static void keep(uint32_t i, uint32_t v)
{
    uint8_t *p = V_.pix + (i >> 2) * 3u;
    const uint32_t k = i & 3u;
    if (k == 0u) p[0] = (uint8_t)((p[0] & 0xC0u) | v);
    else if (k == 1u) { p[0] = (uint8_t)((p[0] & 63u) | v << 6); p[1] = (uint8_t)((p[1] & 0xF0u) | v >> 2); }
    else if (k == 2u) { p[1] = (uint8_t)((p[1] & 15u) | v << 4); p[2] = (uint8_t)((p[2] & 0xFCu) | v >> 4); }
    else p[2] = (uint8_t)((p[2] & 3u) | v << 2);
}
static void watch(const view_t *v, float dt)
{
    static const uint8_t TONE[3][6] = {{5, 9, 8, 196, 216, 190}, {5, 7, 11, 186, 202, 222}, {9, 8, 6, 214, 206, 186}};
    const float pace = fm_clampf(v->pace, 0.6f, 1.6f);
    int32_t n;
    uint32_t i;
    mark_t q;
    if (V_.heard == 0xFFFFFFFFu) {
        V_.heard = v->clang;
        V_.told = v->turns;
    }
    if (v->sound == SOUND_NIGHT) {                   /* what is put down is heard */
        if (v->clang != V_.heard)
            V_.owed = V_.owed < 3u ? V_.owed + 1u : 3u;
    } else if (!V_.first && V_.at == 0 && !V_.dealt) {           /* (nobody says when: then two times in three) */
        V_.owed += wdice(3u) != 0u;
        V_.dealt = 1u;
    }
    V_.heard = v->clang;
    while (snail_mark(&q))                           /* a note pulls the tape a little */
        V_.pull = fm_minf(V_.pull + 0.10f, 0.7f);
    ease(&V_.pull, 0.0f, dt * 0.9f);
    /* the next room, a few hundred dots of it: it is to be there in about seven seconds */
    n = (int32_t)(57600.0f * dt * pace * (V_.first ? 0.36f : 0.145f)) + 1;
    for (; n > 0 && V_.at < W * W; n--, V_.at++)
        keep((uint32_t)V_.at, wdot(V_.at % W, V_.at / W));
    V_.left -= dt * pace;
    if (V_.at >= W * W && V_.fade <= 0.0f && (v->sound == SOUND_NIGHT && !V_.first ? v->turns != V_.told : V_.left <= 0.0f)) {
        V_.fade = V_.first ? 3.0f : 4.2f;            /* it is time: one becomes the other */
        V_.told = v->turns;
        V_.first = 0u;
    }
    if (V_.fade > 0.0f) {
        const float was = V_.fade;
        uint32_t k;
        V_.fade -= dt * pace;
        /* (so much of what is left of the way, that it goes at one speed; at the end it is there) */
        k = V_.fade <= 0.0f ? 256u : (uint32_t)(int32_t)(256.0f * fm_minf(1.0f, dt * pace / was) * 1.6f);
        k = k > 256u ? 256u : k;
        V_.part += k;
        k = V_.part >> 2 << 2;
        if (V_.fade <= 0.0f)
            k = 256u;
        if (k) {
            V_.part = 0u;
            for (i = 0; i < LOOK_W * LOOK_W; i += 4u) {
                const uint8_t *p = V_.pix + (i >> 2) * 3u;
                const int32_t a = p[0] & 63, b = (p[0] >> 6) | (p[1] & 15) << 2, c = (p[1] >> 4) | (p[2] & 3) << 4, e = p[2] >> 2;
                fb[i] = (uint8_t)(fb[i] + (((a * 4 - fb[i]) * (int32_t)k + ((a * 4 > fb[i]) ? 255 : 0)) >> 8));
                fb[i + 1u] = (uint8_t)(fb[i + 1u] + (((b * 4 - fb[i + 1u]) * (int32_t)k + ((b * 4 > fb[i + 1u]) ? 255 : 0)) >> 8));
                fb[i + 2u] = (uint8_t)(fb[i + 2u] + (((c * 4 - fb[i + 2u]) * (int32_t)k + ((c * 4 > fb[i + 2u]) ? 255 : 0)) >> 8));
                fb[i + 3u] = (uint8_t)(fb[i + 3u] + (((e * 4 - fb[i + 3u]) * (int32_t)k + ((e * 4 > fb[i + 3u]) ? 255 : 0)) >> 8));
            }
        }
        if (V_.fade <= 0.0f) {
            V_.now = V_.next;
            V_.turns++;
            V_.left = 7.0f;
            V_.dealt = 0u;
            if (v->sound != SOUND_NIGHT)
                V_.owed += wdice(3u) != 0u;
            next_room();
            V_.dealt = 1u;
        }
    }
    /* what colour it is: hardly any. It breathes with the light of the place */
    for (i = 0; i < 64u; i++) {
        const float t = (float)i * (1.0f / 63.0f), l = K.lit * 1.04f * (0.93f + 0.07f * K.tide);
        const uint8_t *c = TONE[V_.tone];
        V_.lut[i] = (uint16_t)swap((uint32_t)(int32_t)(((float)c[0] + (float)(c[3] - c[0]) * t) * l * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(((float)c[1] + (float)(c[4] - c[1]) * t) * l * (63.0f / 255.0f) + 0.5f) << 5
                                    | (uint32_t)(int32_t)(((float)c[2] + (float)(c[5] - c[2]) * t) * l * (31.0f / 255.0f) + 0.5f));
    }
    V_.roll += dt * 0.031f;
    V_.roll -= fm_floorf(V_.roll);
    V_.grain = rnd();
    (void)kept;
}
static void watch_band(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t y, x;
    uint32_t g = V_.grain ^ (uint32_t)y0 * 2654435761u;
    for (y = y0; y < y0 + rows; y++, px += W) {
        /* the tape: a few rows are a dot or two aside, where it is pulled; a band goes slowly up it that is a little lighter; every other row is a little darker */
        const float at = (float)y * (1.0f / 240.0f) - 1.0f + V_.roll, band_ = at - fm_floorf(at), w = V_.pull * (0.25f + fm_expf(-60.0f * (band_ - 0.5f) * (band_ - 0.5f))) * 1.5f * sine((float)y * 0.021f + K.t * 0.6f);
        const int32_t off = (int32_t)(w + 100.5f) - 100, more = (band_ > 0.42f && band_ < 0.58f ? (int32_t)(9.0f * smooth_(1.0f - fm_fabsf(band_ - 0.5f) * 12.5f)) : 0) - (y & 1 ? 5 : 0);
        const uint8_t *p = fb + y * W;
        for (x = 0; x < W; x++) {
            int32_t s = x + off, v;
            s = s < 0 ? 0 : s > W - 1 ? W - 1 : s;
            g = g * 1664525u + 1013904223u;
            v = p[s] + more + (int32_t)(g >> 28) + (int32_t)(g >> 24 & 7u) - 11;
            px[x] = V_.lut[v < 0 ? 0 : v > 255 ? 63 : v >> 2];
        }
        if (y >= 224 && y < 229)                     /* which camera it is: six small squares */
            for (x = 0; x < (int32_t)NROOM * 9; x++)
                if (x % 9 < 5) {
                    const uint32_t me = V_.now == (uint32_t)(x / 9);
                    if (me || y == 224 || y == 228 || x % 9 == 0 || x % 9 == 4)
                        px[12 + x] = V_.lut[me ? 40u : 17u];
                }
    }
}
#undef V_
#undef BX
#undef BL
#undef DR
