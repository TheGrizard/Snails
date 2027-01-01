/* SPDX-License-Identifier: MPL-2.0 */
/* WATCH (part of look.c): somebody has to look at the cameras. (The owner's: "you could subtly move things or take things away so it becomes like a sort of
 * hypnotising memory game", "Watch needs to be scary too though"; and of the first six, which were one room six times: "can I have 6 different rooms please ... maybe have
 * the entrance door hallway, staircase, kitchen, meeting room, office room".)
 *
 * Six places in one building, a camera in each, one shown at a time, and then, all at once, the next. Nothing in them ever moves. But when one comes round again something in
 * it may have: a chair stands elsewhere, or faces the camera; the picture is gone; a light is out. First all six are shown as they are; then small things; then more. What
 * is moved is moved while nobody is looking, and it is never said, nor whether you were right. After a while there is somebody at the front door. They don't
 * move either. They are further in the next time. And when it has all gone on long enough, everything is as it was in the beginning.
 *
 * A picture that doesn't move can be drawn properly: the next one is worked out while this one is looked at, a few hundred dots a frame, each two lines of sight into a room of
 * boxes, balls and drums, and from what each meets two more to every light, so the shadows are soft. Six bits a dot, packed, so that it fits beside the one that is seen */
#define V_ M.watch
#define NROOM 6u
#define NOB WATCH_NOB
enum { P_BOX, P_BALL, P_DRUM, P_SLOPE };
enum { X_NONE, X_CHAIR, X_TABLE, X_CABINET, X_LAMP, X_TV, X_BALL, X_PHONE, X_CARTON, X_COATS, X_DOLL, X_FRAME, X_STOOL, X_BIN, X_POT, X_WHO,
       X_FIXED, X_STAIRS = X_FIXED, X_COUNTER, X_UPPERS, X_UPPERS_OPEN, X_FRIDGE, X_FRIDGE_OPEN, X_COOKER, X_LONG, X_DESK, X_BOARD, X_MAT, NTHING };
#define X_GLOW 255u
typedef struct { uint8_t what, shade; int8_t a[6]; } prim_t;                  /* a box: from, to; a ball: middle, how big; a drum, standing: middle, from, to, how wide; a rail: a box that goes up as the stairs do. In 2 cm */
#define BX(x0, y0, z0, x1, y1, z1, s) {P_BOX, s, {x0, y0, z0, x1, y1, z1}}
#define RL(x0, y0, z0, x1, y1, z1, s) {P_SLOPE, s, {x0, y0, z0, x1, y1, z1}}
#define BL(x, y, z, r, s) {P_BALL, s, {x, y, z, r, 0, 0}}
#define DR(x, y, z0, z1, r, s) {P_DRUM, s, {x, y, z0, z1, r, 0}}
#define STEP(k) BX(-27, -77 + 11 * k, 0, 27, -66 + 11 * k, 9 * k + 9, 128 + (k & 1) * 10)
#define RISE (9.0f / 11.0f)
static const prim_t THING[] = {
    /* chair: it looks along +y */
    BX(-11, -11, 22, 11, 11, 24, 120), BX(-11, -11, 24, 11, -9, 46, 120), BX(-11, -11, 0, -9, -9, 22, 70), BX(9, -11, 0, 11, -9, 22, 70), BX(-11, 9, 0, -9, 11, 22, 70), BX(9, 9, 0, 11, 11, 22, 70),
    /* table */
    BX(-27, -20, 35, 27, 20, 37, 160), BX(-25, -18, 0, -23, -16, 35, 80), BX(23, -18, 0, 25, -16, 35, 80), BX(-25, 16, 0, -23, 18, 35, 80), BX(23, 16, 0, 25, 18, 35, 80),
    /* cabinet */
    BX(-13, -14, 0, 13, 14, 66, 110), BX(-12, 14, 46, 12, 15, 64, 135), BX(-12, 14, 25, 12, 15, 44, 135), BX(-12, 14, 3, 12, 15, 23, 135),
    /* lamp */
    DR(0, 0, 0, 2, 11, 60), DR(0, 0, 2, 66, 1, 60), DR(0, 0, 62, 80, 12, X_GLOW),
    /* television, on legs */
    BX(-20, -12, 24, 20, 12, 52, 50), BX(-16, 12, 27, 16, 13, 49, X_GLOW), BX(-17, -9, 0, -15, 9, 24, 40), BX(15, -9, 0, 17, 9, 24, 40),
    /* ball */
    BL(0, 0, 9, 9, 190),
    /* small table with a telephone on it */
    BX(-14, -14, 28, 14, 14, 30, 120), DR(0, 0, 0, 28, 2, 60), DR(0, 0, 0, 2, 10, 60), BX(-7, -6, 30, 7, 6, 34, 26), BX(-10, -2, 34, 10, 2, 37, 26),
    /* cartons */
    BX(-16, -14, 0, 16, 14, 24, 140), BX(-13, -13, 24, 15, 11, 45, 125), BX(-9, -9, 45, 9, 10, 58, 150),
    /* a stand with a coat on it, and a hat */
    DR(0, 0, 0, 90, 1, 50), DR(0, 0, 0, 2, 12, 50), DR(0, 0, 36, 74, 11, 34), BL(0, 0, 74, 11, 34), DR(0, 0, 88, 90, 11, 40), DR(0, 0, 90, 96, 7, 40),
    /* a doll, sitting */
    BL(0, 0, 24, 7, 215), BX(-5, -4, 0, 5, 4, 17, 90), BX(-5, 4, 0, -2, 16, 3, 200), BX(2, 4, 0, 5, 16, 3, 200), BL(0, -1, 27, 7, 40), BX(-8, -2, 4, -5, 2, 15, 200), BX(5, -2, 4, 8, 2, 15, 200),
    /* a picture on the wall: it hangs, facing +y */
    BX(-17, 0, 66, 17, 2, 108, 45), BX(-14, 2, 69, 14, 3, 105, 150), BL(0, -1, 91, 7, 215), BX(-9, 2, 69, 9, 4, 81, 50),
    /* stool */
    DR(0, 0, 21, 23, 9, 130), DR(0, 0, 0, 21, 2, 70), DR(0, 0, 0, 2, 8, 70),
    /* bin, with umbrellas or with paper */
    DR(0, 0, 0, 20, 9, 75), DR(3, 2, 20, 36, 1, 50), DR(-3, 1, 20, 33, 1, 60), DR(0, 0, 19, 21, 8, 150),
    /* a kettle */
    DR(0, 0, 0, 11, 6, 190), BL(0, 0, 11, 5, 170), BX(-1, 5, 6, 1, 10, 9, 150), BX(-1, -10, 5, 1, -5, 14, 40),
    /* somebody */
    BL(0, 0, 97, 6, 9), DR(0, 0, 50, 86, 9, 5), BL(0, 0, 85, 10, 5), BX(-13, -3, 34, -10, 3, 84, 5), BX(10, -3, 34, 13, 3, 84, 5), DR(-5, 0, 0, 52, 5, 5), DR(5, 0, 0, 52, 5, 5),
    /* the stairs: fourteen, a landing; posts and a rail on the open side */
    STEP(0), STEP(1), STEP(2), STEP(3), STEP(4), STEP(5), STEP(6), STEP(7), STEP(8), STEP(9), STEP(10), STEP(11), STEP(12), STEP(13), BX(-27, 77, 117, 27, 108, 126, 140),
    RL(-27, -72, 104, -24, 77, 108, 60), RL(-26, -72, 66, -25, 77, 68, 60), BX(-29, -80, 0, -23, -74, 56, 60), BL(-26, -77, 59, 4, 60),
    DR(-26, -50, 27, 72, 1, 60), DR(-26, -28, 45, 90, 1, 60), DR(-26, -6, 63, 108, 1, 60), DR(-26, 16, 81, 126, 1, 60),
    /* kitchen: what stands along the wall, with a sink let into it; it looks along +y */
    BX(-47, -15, 0, 47, 13, 43, 140), BX(-47, -15, 43, 47, 15, 45, 190), BX(-22, 13, 4, -21, 14, 41, 60), BX(4, 13, 4, 5, 14, 41, 60), BX(26, 13, 4, 27, 14, 41, 60), BX(8, -9, 45, 32, 9, 46, 60), DR(20, -12, 45, 58, 1, 200), BX(19, -12, 57, 21, -3, 59, 200),
    /* and the cupboards over it, shut */
    BX(-47, -15, 74, 47, 0, 106, 165), BX(-24, 0, 75, -23, 1, 105, 50), BX(0, 0, 75, 1, 1, 105, 50), BX(24, 0, 75, 25, 1, 105, 50),
    /* and open, all of them */
    BX(-47, -15, 74, 47, -14, 106, 60), BX(-47, -15, 105, 47, 0, 106, 165), BX(-47, -15, 74, 47, 0, 75, 165), BX(-47, -15, 89, 47, -2, 90, 120), BX(-47, -15, 74, -46, 22, 106, 165), BX(-24, -15, 74, -23, 22, 106, 165), BX(0, -15, 74, 1, 22, 106, 165), BX(24, -15, 74, 25, 22, 106, 165),
    /* a refrigerator */
    BX(-16, -16, 0, 16, 14, 88, 205), BX(-16, 14, 57, 16, 15, 58, 60), BX(12, 14, 36, 13, 17, 54, 90), BX(12, 14, 60, 13, 17, 72, 90),
    /* and open: the light in it is on */
    BX(-16, -16, 0, 16, -14, 88, X_GLOW), BX(-16, -16, 0, -14, 14, 88, 205), BX(14, -16, 0, 16, 14, 88, 205), BX(-16, -16, 57, 16, 14, 88, 205), BX(-16, -16, 0, 16, 14, 4, 205), BX(16, 14, 2, 18, 45, 57, 205), BX(-14, -14, 26, 14, 10, 27, 160), BX(-14, -14, 41, 14, 10, 42, 160),
    /* a cooker */
    BX(-15, -15, 0, 15, 14, 45, 175), BX(-12, 14, 8, 12, 15, 32, 30), BX(-12, 15, 35, 12, 17, 36, 90), DR(-7, -6, 45, 46, 5, 30), DR(7, -6, 45, 46, 5, 30), DR(-7, 6, 45, 46, 5, 30), DR(7, 6, 45, 46, 5, 30),
    /* a long table */
    BX(-27, -92, 35, 27, 92, 38, 120), BX(-14, -74, 0, 14, -68, 35, 60), BX(-14, 68, 0, 14, 74, 35, 60),
    /* a desk, with a computer on it that looks along -y; its drawers */
    BX(-38, -18, 35, 38, 18, 37, 130), BX(-37, -17, 0, -16, 17, 35, 95), BX(35, -17, 0, 37, 17, 35, 95), BX(-15, -4, 38, 11, 16, 60, 165), BX(-12, -5, 41, 8, -4, 57, X_GLOW), BX(-16, -16, 37, 8, -8, 38, 190), BX(-6, 0, 36, 2, 10, 39, 120),
    /* a white board; what is on it is drawn on it (board_) */
    BX(-52, 0, 46, 52, 2, 100, 70), BX(-50, 2, 48, 50, 3, 98, 235),
    /* a mat */
    BX(-26, -16, 0, 26, 16, 1, 60),
};
static const uint8_t FROM[NTHING + 1] = {0, 0, 6, 11, 15, 18, 22, 23, 28, 31, 37, 44, 48, 51, 55, 59, 66, 89, 97, 101, 109, 113, 121, 128, 131, 138, 140, 141};
enum { OB_CEIL = 1, OB_WALL = 2, OB_FIX = 4 };
enum { R_ENTRY, R_STAIRS, R_KITCHEN, R_MEETING, R_OFFICE, R_CHILDREN };
enum { D_PLAIN, D_FRONT };
enum { S_SMALL = 1, S_CHAIR = 2, S_BIG = 4 };

/* what each place is like. Walls: 0 the far one (y = d), 1 at x = w, 2 at x = 0, 3 the near one */
typedef struct {
    float w, d, h, cam[3], yaw, dip, zoom, light[2][2], gain;
    uint8_t nlight, floor_, wall_, door, door_wall, win_wall, blinds;         /* (9: none) */
    float door_at, door_wide, win_at, win_wide, win_lo, win_hi;
} place_t;
static const place_t PLACE[NROOM] = {
    {3.0f, 7.0f, 2.9f, {0.60f, 0.25f, 2.35f}, 0.236f, -0.27f, 0.74f, {{1.5f, 3.9f}, {0.0f, 0.0f}}, 5.2f, 1u, 0u, 1u, D_FRONT, 0u, 9u, 0u, 1.5f, 0.80f, 0.0f, 0.0f, 0.0f, 0.0f},
    {4.2f, 5.2f, 5.0f, {0.30f, 0.30f, 2.05f}, 0.140f, -0.02f, 0.92f, {{1.9f, 2.6f}, {0.0f, 0.0f}}, 13.0f, 1u, 4u, 0u, D_PLAIN, 0u, 9u, 0u, 1.05f, 0.44f, 0.0f, 0.0f, 0.0f, 0.0f},
    {4.0f, 3.8f, 2.5f, {0.25f, 0.25f, 2.25f}, 0.128f, -0.44f, 0.82f, {{2.0f, 1.9f}, {0.0f, 0.0f}}, 3.8f, 1u, 3u, 2u, D_PLAIN, 0u, 1u, 0u, 0.57f, 0.44f, 1.45f, 0.50f, 1.10f, 1.95f},
    {6.2f, 4.8f, 2.6f, {0.16f, 2.40f, 2.35f}, 0.0f, -0.34f, 0.80f, {{2.2f, 2.4f}, {4.4f, 2.4f}}, 2.7f, 2u, 2u, 3u, D_PLAIN, 0u, 3u, 1u, 4.75f, 0.46f, 3.4f, 1.40f, 0.95f, 2.05f},
    {3.8f, 4.2f, 2.5f, {3.55f, 0.28f, 2.25f}, 0.352f, -0.46f, 0.80f, {{1.9f, 2.1f}, {0.0f, 0.0f}}, 3.6f, 1u, 1u, 4u, D_PLAIN, 2u, 0u, 1u, 1.75f, 0.44f, 2.0f, 0.80f, 0.95f, 1.95f},
    {5.0f, 5.2f, 2.8f, {2.50f, 0.14f, 2.66f}, 0.250f, -0.66f, 0.92f, {{2.5f, 3.1f}, {0.0f, 0.0f}}, 4.6f, 1u, 5u, 5u, D_PLAIN, 0u, 2u, 0u, 4.1f, 0.44f, 3.4f, 0.60f, 1.00f, 2.00f},
};
/* where things may stand in each of them: x, y, how high (5 cm), which way (in 256ths of a turn), what may */
typedef struct { uint8_t x, y, z, turn, what; } spot_t;
#define SP(x, y, z, t, w) {(uint8_t)((x) * 20.0f + 0.5f), (uint8_t)((y) * 20.0f + 0.5f), (uint8_t)((z) * 20.0f + 0.5f), (uint8_t)((t) * 256.0f), w}
#define ONSTEP(k) SP(3.6f, 1.61f + 0.22f * (k), 0.18f * (k) + 0.18f, 0.5f, S_SMALL)
#define NSPOT 13u
static const spot_t SPOT[NROOM][NSPOT] = {
    {SP(0.42f, 4.2f, 0, 0.75f, 7), SP(0.42f, 5.6f, 0, 0.75f, 7), SP(2.58f, 4.9f, 0, 0.25f, 7), SP(2.58f, 3.5f, 0, 0.25f, 7), SP(2.55f, 6.2f, 0, 0.3f, 7), SP(0.45f, 3.1f, 0, 0.8f, 7), SP(1.5f, 5.3f, 0, 0.5f, 3), SP(1.5f, 3.6f, 0, 0.5f, 3),
     SP(1.0f, 6.3f, 0, 0.5f, 1), SP(1.9f, 4.4f, 0, 0.5f, 1), SP(1.2f, 2.8f, 0, 0.5f, 1), SP(2.0f, 5.9f, 0, 0.5f, 1), SP(0.8f, 4.9f, 0, 0.7f, 1)},
    {SP(1.95f, 4.8f, 0, 0.5f, 7), SP(2.6f, 4.3f, 0, 0.35f, 7), SP(0.42f, 3.6f, 0, 0.75f, 7), SP(0.42f, 2.5f, 0, 0.75f, 7), SP(1.6f, 3.4f, 0, 0.5f, 3), SP(2.5f, 2.6f, 0, 0.35f, 3), SP(2.4f, 1.5f, 0, 0.3f, 3),
     ONSTEP(0), ONSTEP(2), ONSTEP(4), ONSTEP(6), ONSTEP(9), ONSTEP(13)},
    {SP(2.15f, 1.25f, 0, 0.0f, 3), SP(2.95f, 1.9f, 0, 0.25f, 3), SP(1.35f, 2.0f, 0, 0.75f, 3), SP(2.2f, 2.65f, 0, 0.5f, 3), SP(0.55f, 2.6f, 0, 0.7f, 7), SP(3.6f, 1.2f, 0, 0.3f, 7), SP(3.55f, 2.0f, 0, 0.25f, 3),
     SP(1.4f, 3.45f, 0.92f, 0.5f, 1), SP(1.85f, 3.45f, 0.92f, 0.5f, 1), SP(2.15f, 1.9f, 0.75f, 0.4f, 1), SP(3.15f, 3.6f, 0.93f, 0.5f, 1), SP(1.0f, 1.9f, 0, 0.6f, 1), SP(3.65f, 2.75f, 1.77f, 0.3f, 1)},
    {SP(2.2f, 1.45f, 0, 0.0f, 3), SP(3.3f, 1.45f, 0, 0.0f, 3), SP(4.4f, 1.45f, 0, 0.0f, 3), SP(2.2f, 3.35f, 0, 0.5f, 3), SP(3.3f, 3.35f, 0, 0.5f, 3), SP(4.4f, 3.35f, 0, 0.5f, 3), SP(5.5f, 2.4f, 0, 0.25f, 3), SP(5.7f, 0.5f, 0, 0.15f, 7), SP(5.75f, 4.3f, 0, 0.4f, 7),
     SP(3.3f, 2.4f, 0.77f, 0.25f, 3), SP(4.5f, 2.3f, 0.77f, 0.25f, 1), SP(2.4f, 2.5f, 0.77f, 0.25f, 1), SP(5.0f, 0.8f, 0, 0.2f, 7)},
    {SP(1.45f, 2.35f, 0, 0.0f, 3), SP(2.6f, 2.3f, 0, 0.6f, 3), SP(0.5f, 2.45f, 0, 0.8f, 3), SP(3.3f, 3.0f, 0, 0.25f, 7), SP(2.75f, 3.8f, 0, 0.5f, 7), SP(1.7f, 1.5f, 0, 0.7f, 3), SP(3.45f, 3.85f, 0, 0.4f, 7), SP(0.38f, 1.05f, 0, 0.75f, 7),
     SP(2.0f, 3.15f, 0.75f, 0.55f, 1), SP(0.95f, 3.1f, 0.75f, 0.6f, 1), SP(2.3f, 3.0f, 0, 0.6f, 1), SP(1.0f, 1.6f, 0, 0.7f, 1), SP(2.4f, 1.6f, 0, 0.7f, 1)},
    {SP(3.70f, 3.1f, 0, 0.25f, 3), SP(3.10f, 4.14f, 0, 0.417f, 3), SP(1.90f, 4.14f, 0, 0.583f, 3), SP(1.30f, 3.1f, 0, 0.75f, 3), SP(1.90f, 2.06f, 0, 0.917f, 3), SP(3.10f, 2.06f, 0, 0.083f, 3), SP(2.5f, 3.1f, 0, 0.5f, 3),
     SP(0.55f, 4.7f, 0, 0.62f, 7), SP(2.6f, 4.8f, 0, 0.5f, 7), SP(4.5f, 3.2f, 0, 0.3f, 7), SP(0.6f, 2.3f, 0, 0.75f, 7), SP(4.4f, 1.9f, 0, 0.2f, 1), SP(1.9f, 3.0f, 0, 0.6f, 1)},
};

static uint32_t wdice(uint32_t n) { return (rnd() >> 9) % n; }
static wob_t *put_in(wroom_t *r, uint32_t kind, float x, float y, float z, float turn_, uint32_t flags)
{
    uint32_t i;
    for (i = 0; i < NOB; i++)
        if (!r->ob[i].kind) {
            wob_t *o = &r->ob[i];
            o->kind = (uint8_t)kind;
            o->x = (uint8_t)(int32_t)(x * 20.0f + 0.5f);
            o->y = (uint8_t)(int32_t)(y * 20.0f + 0.5f);
            o->z = (uint8_t)(int32_t)(z * 20.0f + 0.5f);
            o->turn = (uint8_t)(uint32_t)(int32_t)((turn_ - fm_floorf(turn_)) * 256.0f);
            o->flags = (uint8_t)flags;
            return o;
        }
    return 0;
}
static void put_at(uint32_t n, uint32_t kind, uint32_t spot)
{
    const spot_t *s = &SPOT[n][spot];
    wob_t *o = put_in(&V_.room[n], kind, 0.0f, 0.0f, 0.0f, 0.0f, 0u);
    if (!o)
        return;
    o->x = s->x;
    o->y = s->y;
    o->z = s->z;
    o->turn = (uint8_t)(s->turn + (kind == X_CHAIR ? wdice(9u) - 4u : 0u));
}
/* the rooms, as they are to begin with */
static COLD_FN void rooms_new(void)
{
    uint32_t i, k;
    for (i = 0; i < sizeof V_.room; i++)
        ((uint8_t *)V_.room)[i] = 0u;
    for (i = 0; i < NROOM; i++) {
        wroom_t *r = &V_.room[i];
        r->kind = (uint8_t)i;
        r->flip = (uint8_t)wdice(2u);
        r->lights = 11u;                             /* (8: the lamp, the television, whatever else there is) */
        if (i == R_ENTRY) {
            put_in(r, X_MAT, 1.5f, 6.35f, 0.0f, 0.0f, OB_FIX);
            put_in(r, X_FRAME, 2.98f, 4.2f, 0.0f, 0.25f, OB_WALL);
            put_in(r, X_FRAME, 0.02f, 5.0f, 0.0f, 0.75f, OB_WALL);
            put_at(i, X_COATS, 4u);
            put_at(i, X_PHONE, 3u);
            put_at(i, X_CHAIR, 0u);
            put_in(r, X_BIN, 0.32f, 6.6f, 0.0f, 0.0f, 0u);
        } else if (i == R_STAIRS) {
            put_in(r, X_STAIRS, 3.6f, 3.04f, 0.0f, 0.0f, OB_FIX);
            put_in(r, X_FRAME, 4.18f, 2.3f, 1.05f, 0.25f, OB_WALL);
            put_in(r, X_FRAME, 4.18f, 3.4f, 1.95f, 0.25f, OB_WALL);
            put_in(r, X_FRAME, 2.1f, 5.18f, 0.1f, 0.5f, OB_WALL);
            put_at(i, X_CHAIR, 0u);
            put_at(i, X_PHONE, 2u);
            put_at(i, X_BALL, 11u);
        } else if (i == R_KITCHEN) {
            put_in(r, X_COUNTER, 2.05f, 3.48f, 0.0f, 0.5f, OB_FIX);
            put_in(r, X_UPPERS, 2.05f, 3.48f, 0.0f, 0.5f, OB_FIX);
            put_in(r, X_COOKER, 3.32f, 3.48f, 0.0f, 0.5f, OB_FIX);
            put_in(r, X_FRIDGE, 3.66f, 2.75f, 0.0f, 0.25f, OB_FIX);
            put_in(r, X_TABLE, 2.15f, 1.95f, 0.0f, 0.0f, OB_FIX);
            put_at(i, X_CHAIR, 0u);
            put_at(i, X_CHAIR, 1u);
            put_at(i, X_POT, 10u);
            put_at(i, X_BIN, 4u);
        } else if (i == R_MEETING) {
            put_in(r, X_LONG, 3.3f, 2.4f, 0.0f, 0.25f, OB_FIX);
            put_in(r, X_BOARD, 6.17f, 2.4f, 0.0f, 0.25f, OB_FIX);
            for (k = 0; k < 7u; k++)
                put_at(i, X_CHAIR, k);
            r->marks = 3u;
        } else if (i == R_OFFICE) {
            put_in(r, X_DESK, 1.45f, 3.15f, 0.0f, 0.0f, OB_FIX);
            put_in(r, X_CABINET, 0.31f, 3.85f, 0.0f, 0.75f, OB_FIX);
            put_in(r, X_CABINET, 0.31f, 3.30f, 0.0f, 0.75f, OB_FIX);
            put_in(r, X_FRAME, 0.02f, 2.75f, 0.0f, 0.75f, OB_WALL);
            put_at(i, X_CHAIR, 0u);
            put_at(i, X_COATS, 6u);
            put_at(i, X_BIN, 10u);
            put_at(i, X_CARTON, 7u);
        } else {
            for (k = 0; k < 6u; k++)
                if (k != 5u)
                    put_at(i, X_CHAIR, k);
            put_at(i, X_BALL, 6u);
            put_at(i, X_TV, 7u);
            put_at(i, X_DOLL, 9u);
        }
    }
}
static uint32_t whash(int32_t x, int32_t y, uint32_t k)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + k * 2246822519u;
    h = (h ^ h >> 13) * 1274126177u;
    return h ^ h >> 16;
}
/* how big each thing is, all round: from what it is made of */
static void sizes(void)
{
    uint32_t i, j, k;
    for (i = 1u; i < NTHING; i++) {
        float lo = 999.0f, hi = -999.0f, r = 0.0f, mid;
        for (k = 0; k < 2u; k++)
            for (j = FROM[i], mid = 0.5f * (lo + hi); j < FROM[i + 1u]; j++) {
                const int8_t *a = THING[j].a;
                const float up = THING[j].what == P_SLOPE ? RISE * 77.0f : 0.0f;
                float x = 0.0f, y = 0.0f, z0, z1;
                if (THING[j].what == P_BALL) {
                    x = fm_fabsf((float)a[0]) + (float)a[3];
                    y = fm_fabsf((float)a[1]) + (float)a[3];
                    z0 = (float)(a[2] - a[3]);
                    z1 = (float)(a[2] + a[3]);
                } else if (THING[j].what == P_DRUM) {
                    x = fm_fabsf((float)a[0]) + (float)a[4];
                    y = fm_fabsf((float)a[1]) + (float)a[4];
                    z0 = (float)a[2];
                    z1 = (float)a[3];
                } else {
                    x = fm_maxf(fm_fabsf((float)a[0]), fm_fabsf((float)a[3]));
                    y = fm_maxf(fm_fabsf((float)a[1]), fm_fabsf((float)a[4]));
                    z0 = (float)a[2] - up;
                    z1 = (float)a[5] + up;
                }
                if (!k) {
                    lo = fm_minf(lo, z0);
                    hi = fm_maxf(hi, z1);
                } else {
                    const float z = fm_maxf(fm_fabsf(z0 - mid), fm_fabsf(z1 - mid));
                    r = fm_maxf(r, x * x + y * y + z * z);
                }
            }
        V_.tall[i] = (uint8_t)(int32_t)fm_clampf(0.5f * (lo + hi) + 0.5f, 0.0f, 255.0f);
        V_.round[i] = (uint8_t)(int32_t)fm_clampf(fm_sqrtf(r) + 2.0f, 0.0f, 255.0f);
    }
}
/* ------------------------------------------------------------ what it looks like --- */
typedef struct { float o[3], d[3]; } wray_t;
typedef struct { float t, n[3]; uint32_t shade, thing; } whit_t;
/* the nearest thing along a line; or (any) whether there is one at all before h->t */
static OWN_FN int things(const wray_t *y, whit_t *h, int any)
{
    uint32_t i, j;
    int found = 0;
    for (i = 0; i < V_.many_it; i++) {
        const wit_t *o = &V_.it[i];
        const uint32_t kind = o->kind;
        float c, s, b, q, p[3], e[3], v[3];
        p[0] = y->o[0] - o->x;                       /* its own idea of where we are */
        p[1] = y->o[1] - o->y;
        v[2] = y->o[2] - o->mid;
        b = p[0] * y->d[0] + p[1] * y->d[1] + v[2] * y->d[2];
        q = p[0] * p[0] + p[1] * p[1] + v[2] * v[2] - o->big * o->big;
        if (q > 0.0f && (b > 0.0f || b * b < q))     /* (it goes by) */
            continue;
        if (q > 0.0f && -b - o->big > h->t)
            continue;
        c = o->c;
        s = o->s;
        e[0] = c * y->d[0] + s * y->d[1];
        e[1] = c * y->d[1] - s * y->d[0];
        e[2] = o->over ? -y->d[2] : y->d[2];         /* (or it stands on the ceiling) */
        b = c * p[0] + s * p[1];
        p[1] = (c * p[1] - s * p[0]) * 50.0f;
        p[0] = b * 50.0f;
        p[2] = 50.0f * (o->over ? o->z - y->o[2] : y->o[2] - o->z);
        for (j = 0; j < 3u; j++)
            v[j] = 0.02f / (fm_fabsf(e[j]) < 1e-5f ? (e[j] < 0.0f ? -1e-5f : 1e-5f) : e[j]);
        for (j = FROM[kind]; j < FROM[kind + 1u]; j++) {
            const prim_t *m = &THING[j];
            const int8_t *a = m->a;
            float t, n0, n1, n2;
            if (any && m->shade == X_GLOW)
                continue;
            if (m->what == P_BOX || m->what == P_SLOPE) {
                const int lean = m->what == P_SLOPE;
                const float pz = lean ? p[2] - RISE * p[1] : p[2], ez = lean ? e[2] - RISE * e[1] : e[2], vz = lean ? 0.02f / (fm_fabsf(ez) < 1e-5f ? 1e-5f : ez) : v[2];
                float x0 = ((float)a[0] - p[0]) * v[0], x1 = ((float)a[3] - p[0]) * v[0], y0 = ((float)a[1] - p[1]) * v[1], y1 = ((float)a[4] - p[1]) * v[1], z0 = ((float)a[2] - pz) * vz, z1 = ((float)a[5] - pz) * vz, in_x = fm_minf(x0, x1), in_y = fm_minf(y0, y1), in_z = fm_minf(z0, z1), out;
                t = fm_maxf(in_x, fm_maxf(in_y, in_z));
                out = fm_minf(fm_maxf(x0, x1), fm_minf(fm_maxf(y0, y1), fm_maxf(z0, z1)));
                if (t > out || t < 0.001f || t >= h->t)
                    continue;
                n0 = t == in_x ? (e[0] > 0.0f ? -1.0f : 1.0f) : 0.0f;
                n1 = t != in_x && t == in_y ? (e[1] > 0.0f ? -1.0f : 1.0f) : 0.0f;
                n2 = t != in_x && t != in_y ? (ez > 0.0f ? -1.0f : 1.0f) : 0.0f;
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
            h->n[2] = o->over ? -n2 : n2;
            h->shade = m->shade;
            h->thing = o->who;
        }
    }
    return found;
}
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
static float wpart(float x) { return x - fm_floorf(x); }
static float worn(float x, float y)                /* damp, wear: soft patches, 0..1 */
{
    const float fx = fm_floorf(x), fy = fm_floorf(y), u = smooth_(x - fx), v = smooth_(y - fy);
    const int32_t i = (int32_t)fx, j = (int32_t)fy;
    const float a = (float)(whash(i, j, 5u) & 255u), b = (float)(whash(i + 1, j, 5u) & 255u), c = (float)(whash(i, j + 1, 5u) & 255u), d = (float)(whash(i + 1, j + 1, 5u) & 255u);
    return ((a + (b - a) * u) * (1.0f - v) + (c + (d - c) * u) * v) * (1.0f / 255.0f);
}
/* what a wall is like at a place on it: how light it is; or, less than nothing, a light of its own (-1 - so much) */
static float wall_is(const wroom_t *r, const place_t *q, uint32_t wall, float x, float z)
{
    float l, e;
    if (wall == q->door_wall) {
        e = fm_fabsf(x - q->door_at);
        if (q->door == D_FRONT) {                    /* two leaves, with frosted glass in them, and the lamp outside */
            if (e < 0.90f && z < 2.66f) {
                const float s = x - q->door_at;
                if (e > 0.80f || (z > 2.26f && z < 2.34f) || z > 2.60f)
                    return 0.13f;
                if (z > 2.34f)
                    return e < 0.03f || fm_fabsf(e - 0.4f) < 0.02f ? 0.13f : -1.34f - 0.05f * worn(x * 9.0f, z * 9.0f);
                if (r->open && s > 0.0f)             /* (one of them stands open) */
                    return r->open == 2u ? -1.10f - 0.10f * z * 0.5f : -1.004f;
                if (e < 0.012f)
                    return 0.03f;
                if (e > 0.14f && e < 0.68f && z > 0.98f && z < 2.12f) {
                    float g = 0.26f + 0.12f * (z - 1.0f) + 0.10f * worn(x * 26.0f, z * 26.0f);
                    if (V_.sil) {                    /* there is somebody on the other side of it */
                        const float a = s - 0.40f, b = z - 1.80f, head = fm_sqrtf(a * a + b * b * 0.72f) - 0.10f, neck = fm_fabsf(a) - (z < 1.56f ? 0.225f - 0.5f * fm_maxf(0.0f, z - 1.44f) : 0.055f), in_ = fm_minf(head, z < 1.72f ? neck : 1.0f);
                        g *= 0.10f + 0.90f * smooth_(fm_clampf(in_ * 9.0f + 0.45f, 0.0f, 1.0f));
                    }
                    return -1.0f - g;
                }
                if (fm_fabsf(e - 0.08f) < 0.02f && fm_fabsf(z - 0.95f) < 0.10f)
                    return 0.55f;
                return 0.17f * (e > 0.18f && e < 0.64f && z > 0.22f && z < 0.80f ? 0.78f : 1.0f);
            }
        } else if (e < q->door_wide + 0.06f && z < 2.12f) {
            if (e >= q->door_wide || z >= 2.06f)
                return 0.24f;
            if (r->open == 1u)                       /* open, and no light in there at all */
                return -1.002f;
            if (r->open == 2u)                       /* open, and a light on somewhere beyond it */
                return -1.30f - 0.16f * z - 0.12f * (x - q->door_at);
            l = 0.40f * (e > q->door_wide - 0.13f || z < 0.25f || z > 1.85f || fm_fabsf(z - 1.05f) < 0.08f ? 1.0f : 0.88f);
            return x - q->door_at > q->door_wide - 0.12f && x - q->door_at < q->door_wide - 0.03f && fm_fabsf(z - 1.0f) < 0.03f ? 0.8f : l;
        }
    }
    if (r->kind == R_STAIRS && wall == 0u) {         /* where the stairs go: there is no light up there */
        e = fm_fabsf(x - 3.6f);
        if (e < 0.52f && z > 2.52f && z < 4.62f)
            return e < 0.46f && z < 4.56f ? -1.002f : 0.24f;
        if (z > 2.36f && z < 2.52f && x > 3.0f)
            return 0.2f;
    }
    if (wall == q->win_wall) {
        const float a = x - q->win_at;
        e = fm_fabsf(a);
        if (e < q->win_wide + 0.05f && z > q->win_lo - 0.06f && z < q->win_hi + 0.05f) {
            if (e > q->win_wide || z < q->win_lo || z > q->win_hi)
                return 0.62f;
            if (q->blinds)
                return wpart(z * 15.0f) < 0.72f ? (fm_fabsf(e - q->win_wide * 0.6f) < 0.012f ? 0.3f : 0.46f + 0.16f * wpart(z * 15.0f)) : -1.006f;
            if (e < 0.022f || fm_fabsf(z - 0.5f * (q->win_lo + q->win_hi)) < 0.02f)
                return 0.55f;
            return -1.008f - 0.020f * fm_maxf(0.0f, 1.0f - 9.0f * (fm_fabsf(a - 0.22f) + fm_fabsf(z - q->win_hi + 0.22f)));      /* the night; and something small and bright in it */
        }
    }
    l = 1.0f - 0.22f * worn(x * 1.3f + 7.0f * (float)wall, z * 1.1f) * worn(x * 4.0f, z * 3.0f + 9.0f);
    if (z < 0.09f)
        return 0.18f;
    if (q->wall_ == 0u)                              /* paint: dark to the height of a chair */
        return l * (z < 1.10f ? 0.34f : z < 1.14f ? 0.16f : 0.60f);
    if (q->wall_ == 1u) {                            /* boards; paper over them */
        if (z < 1.16f)
            return l * (z > 1.10f ? 0.30f : wpart(x * 5.0f) < 0.07f ? 0.07f : 0.15f + 0.02f * (float)(whash((int32_t)(x * 5.0f), 1, 9u) & 3u));
        return l * (wpart(x * 3.4f) < 0.5f ? 0.46f : 0.38f);
    }
    if (q->wall_ == 2u) {                            /* tiles */
        if (z < 1.62f)
            return l * (wpart(x * 6.6667f) < 0.06f || wpart(z * 6.6667f) < 0.06f ? 0.40f : 0.70f + 0.02f * (float)(whash((int32_t)(x * 6.6667f), (int32_t)(z * 6.6667f), 2u) & 3u));
        return l * 0.52f;
    }
    if (q->wall_ == 3u)
        return l * 0.56f;
    if (q->wall_ == 4u)                              /* plain; a rail */
        return l * (fm_fabsf(z - 0.92f) < 0.03f ? 0.26f : z < 0.92f ? 0.44f : 0.50f);
    if (fm_fabsf(z - 1.0f) < 0.07f)                  /* where the small chairs are: a row of shapes, and spots over it */
        return wpart(x * 3.0f) + fm_fabsf(z - 1.0f) * 6.0f < 0.75f ? 0.22f : 0.62f;
    if (z > 1.1f) {
        const float a = wpart(x * 3.6f + ((int32_t)(z * 3.6f) & 1 ? 0.5f : 0.0f)) - 0.5f, b = wpart(z * 3.6f) - 0.5f;
        return l * (a * a + b * b < 0.022f ? 0.34f : 0.60f);
    }
    return l * 0.42f;
}
static float floor_is(const place_t *q, float x, float y)
{
    float l = 1.0f - 0.25f * worn(x * 1.7f, y * 1.7f);
    if (q->floor_ == 0u) {                           /* black and white */
        const float a = wpart(x * 2.0f + 0.5f), b = wpart(y * 2.0f);
        return ((int32_t)(x * 2.0f + 0.5f) ^ (int32_t)(y * 2.0f)) & 1 ? 0.56f * l : fm_minf(a, b) < 0.02f ? 0.2f : 0.07f;
    }
    if (q->floor_ == 1u) {                           /* boards */
        const int32_t n = (int32_t)(x * 7.5f);
        const float e = wpart(y * 0.45f + (float)(whash(n, 0, 4u) & 255u) * (1.0f / 256.0f));
        return wpart(x * 7.5f) < 0.06f || e < 0.008f ? 0.07f : l * (0.20f + 0.025f * (float)(whash(n, (int32_t)(y * 0.45f + (float)(whash(n, 0, 4u) & 255u) * (1.0f / 256.0f)), 6u) & 7u) * 0.6f);
    }
    if (q->floor_ == 2u)
        return l * (0.17f + 0.006f * (float)(whash((int32_t)(x * 50.0f), (int32_t)(y * 50.0f), 8u) & 7u));
    if (q->floor_ == 3u)
        return wpart(x * 4.0f) < 0.05f || wpart(y * 4.0f) < 0.05f ? 0.12f : l * (((int32_t)(x * 4.0f) & (int32_t)(y * 4.0f) & 1) ? 0.16f : 0.40f);
    if (q->floor_ == 4u)
        return l * ((whash((int32_t)(x * 36.0f), (int32_t)(y * 36.0f), 3u) & 7u) < 2u ? 0.20f : 0.33f);
    {   /* a round rug, in rings */
        const float a = x - 2.5f, b = y - 3.1f, e = fm_sqrtf(a * a + b * b);
        if (e < 1.55f)
            return l * (e > 1.48f ? 0.16f : (int32_t)(e * 3.6f) & 1 ? 0.44f : 0.19f);
        return l * 0.25f;
    }
}
/* one line of sight into the next room, 0..63 */
static uint32_t wsight(int32_t px, int32_t py, float ax, float ay)
{
    const wroom_t *r = &V_.room[V_.next];
    const place_t *q = &PLACE[r->kind];
    const float w = q->w, d = q->d, roof = q->h;
    wray_t y;
    whit_t h;
    float u = ((float)px - 120.0f + ax) * (1.0f / 120.0f), v = ((float)py - 120.0f + ay) * (1.0f / 120.0f), rr = u * u + v * v, k = q->zoom * (0.88f + 0.15f * rr), len, p[3], l, a, lamp[3];
    uint32_t g = whash(px, py, 7u + V_.turns + (ax > 0.5f ? 99u : 0u)), i, on = r->lights, wall = 9u;
    if (r->flip)
        u = -u;
    u *= k;
    v *= k;
    y.d[0] = V_.fx + V_.rx * u - V_.ux * v;
    y.d[1] = V_.fy + V_.ry * u - V_.uy * v;
    y.d[2] = V_.fz - v * V_.uz;
    len = 1.0f / fm_sqrtf(y.d[0] * y.d[0] + y.d[1] * y.d[1] + y.d[2] * y.d[2]);
    for (i = 0; i < 3u; i++) {
        y.d[i] *= len;
        y.o[i] = q->cam[i];
    }
    /* the room itself: which of its sides */
    h.n[0] = h.n[1] = h.n[2] = 0.0f;
    h.shade = 0u;
    h.thing = 99u;
    h.t = y.d[2] < 0.0f ? -y.o[2] / fm_minf(y.d[2], -1e-5f) : (roof - y.o[2]) / fm_maxf(y.d[2], 1e-5f);
    h.n[2] = y.d[2] < 0.0f ? 1.0f : -1.0f;
    a = y.d[0] > 0.0f ? (w - y.o[0]) / fm_maxf(y.d[0], 1e-5f) : -y.o[0] / fm_minf(y.d[0], -1e-5f);
    if (a < h.t) {
        h.t = a;
        h.n[2] = 0.0f;
        h.n[0] = y.d[0] > 0.0f ? -1.0f : 1.0f;
        wall = y.d[0] > 0.0f ? 1u : 2u;
    }
    a = y.d[1] > 0.0f ? (d - y.o[1]) / fm_maxf(y.d[1], 1e-5f) : -y.o[1] / fm_minf(y.d[1], -1e-5f);
    if (a < h.t) {
        h.t = a;
        h.n[0] = h.n[2] = 0.0f;
        h.n[1] = y.d[1] > 0.0f ? -1.0f : 1.0f;
        wall = y.d[1] > 0.0f ? 0u : 3u;
    }
    things(&y, &h, 0);
    for (i = 0; i < 3u; i++)
        p[i] = y.o[i] + h.t * y.d[i];
    if (h.shade == X_GLOW) {
        const wob_t *o = &r->ob[h.thing < NOB ? h.thing : 0u];
        if (o->kind == X_TV || o->kind == X_DESK) {  /* on, and nothing on it */
            if (!(on & 8u))
                return 3u;
            return o->kind == X_TV ? 30u + (whash(px, py, 11u) & 15u) + (py & 1 ? 0u : 7u) : 40u - (whash((int32_t)(p[0] * 60.0f), (int32_t)(p[2] * 30.0f), 4u) & 1u) * 14u;
        }
        if (o->kind == X_FRIDGE_OPEN)
            return 52u + (uint32_t)(int32_t)(p[2] * 5.0f);
        if (on & 8u)
            return 60u;
        l = 0.55f;
    } else if (h.shade) {
        l = (float)h.shade * (1.0f / 255.0f);
        if (h.shade == 235u && r->kind == R_MEETING && V_.show && fm_fabsf(p[1] - 2.4f) < 0.49f && fm_fabsf(p[2] - 1.46f) < 0.49f) {              /* (or somebody has left on it what there was before) */
            const float s = (p[1] - 2.4f) * (1.0f / 0.98f);
            const uint32_t c = still_dot(&still, 0.5f + (r->flip ? s : -s), 0.5f - (p[2] - 1.46f) * (1.0f / 0.98f));
            return (uint32_t)clamp_((int32_t)(6.0f + 2.1f * (float)shade_of(c)), 0, 63);
        }
        if (h.shade == 235u && r->kind == R_MEETING) {           /* what is on the board: somebody is counting */
            const float s = p[1] - 1.62f, z = p[2] - 1.62f;
            const int32_t n = (int32_t)fm_floorf(s * 11.0f), row = z < 0.0f ? 1 : 0;
            const float zz = row ? z + 0.36f : z;
            const int32_t at = n - n / 6 + row * 12;
            if (n >= 0 && n < 14 && zz > -0.0f && zz < 0.22f) {
                if (n % 6 < 4 && at < (int32_t)r->marks - (at / 5) * 0 && fm_fabsf(wpart(s * 11.0f) - 0.5f + 0.25f * (zz - 0.1f)) < 0.13f)
                    l = 0.06f;
                if (n % 6 < 5 && (n / 6 + 1) * 5 + row * 12 <= (int32_t)r->marks && fm_fabsf(zz - 0.03f - 0.034f * (s * 11.0f - (float)(n / 6 * 6))) < 0.012f)
                    l = 0.06f;
            }
        }
    } else if (wall != 9u) {
        l = wall_is(r, q, wall, wall == 1u || wall == 2u ? p[1] : p[0], p[2]);
        if (l < 0.0f)
            return (uint32_t)clamp_((int32_t)(63.0f * fm_sqrtf(fm_maxf(-1.0f - l, 0.0f)) + 0.5f), 0, 63);
    } else if (h.n[2] > 0.0f)
        l = floor_is(q, p[0], p[1]);
    else {                                           /* overhead; and the lights */
        const float ex = wpart(p[0] * (1.0f / 0.6f)), ey = wpart(p[1] * (1.0f / 0.6f));
        const int office = r->kind == R_MEETING || r->kind == R_OFFICE;
        l = !office ? 0.52f : fm_minf(fm_minf(ex, 1.0f - ex), fm_minf(ey, 1.0f - ey)) < 0.02f ? 0.40f : 0.64f;
        if (r->kind == R_ENTRY && wpart(p[1] * 0.8f) < 0.13f)
            l = 0.15f;                               /* (beams) */
        for (i = 0; i < q->nlight; i++) {
            const float dx = fm_fabsf(p[0] - q->light[i][0]), dy = fm_fabsf(p[1] - q->light[i][1]);
            if (office ? dx < 0.62f && dy < 0.28f : dx * dx + dy * dy < (r->kind == R_STAIRS ? 0.09f : 0.045f)) {
                if (on >> i & 1u)
                    return 63u;
                l = 0.30f;
            }
        }
    }
    /* the light on it */
    a = 0.0f;
    for (i = 0; i < q->nlight; i++)
        if (on >> i & 1u) {
            lamp[0] = q->light[i][0];
            lamp[1] = q->light[i][1];
            lamp[2] = roof - 0.06f;
            a += lit_by(p, h.n, lamp, q->gain, q->nlight > 1u ? 0.34f : 0.20f, 2u, &g);
        }
    if (on & 8u && V_.glow[2] > 0.0f)
        a += lit_by(p, h.n, V_.glow, V_.glows, 0.10f, 2u, &g);
    if (V_.way_in[3] > 0.0f)                         /* and what comes in at the door, or the window */
        a += lit_by(p, h.n, V_.way_in, V_.way_in[3], 0.24f, 2u, &g);
    {   /* what comes off the walls; less in the corners */
        float e = fm_minf(fm_minf(p[0], w - p[0]), fm_minf(p[1], d - p[1])), f = fm_minf(p[2], roof - p[2]), z = h.n[2] == 0.0f ? f : e, eye = -(y.d[0] * h.n[0] + y.d[1] * h.n[1] + y.d[2] * h.n[2]);
        a += (0.012f + 0.050f * V_.many) * (0.45f + 0.55f * fm_minf(1.0f, z * 2.2f)) * (h.n[2] > 0.0f ? 1.0f : 0.8f);
        /* the camera has a small light of its own that nobody in the room can see: when the others are out it is all there is */
        a += (V_.many > 0.0f || r->open == 2u ? 0.05f : 0.85f) * eye / (0.8f + 0.55f * h.t * h.t);
    }
    l *= a;
    l *= 1.0f - 0.34f * fm_minf(rr, 1.9f);           /* (the glass is darker at its edge) */
    if (h.thing == NOB && V_.eyes) {                 /* (it comes back from the back of an eye) */
        const float ex = p[0] - V_.eye[0], ey = p[1] - V_.eye[1], ez = p[2] - V_.eye[2], side = fm_fabsf(-V_.look[1] * ex + V_.look[0] * ey);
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
    const place_t *q = &PLACE[r->kind];
    float a, c = cosine(q->yaw), s = sine(q->yaw);
    uint32_t i;
    for (i = 0, V_.many = 0.0f; i < q->nlight; i++)
        V_.many += (float)(r->lights >> i & 1u) / (float)q->nlight;
    for (i = 0, V_.many_it = 0u; i <= NOB; i++) {    /* (what is in it, ready to be looked for) */
        const wob_t *o = i < NOB ? &r->ob[i] : &V_.who;
        const float t = (float)o->turn * (1.0f / 256.0f), up = 0.02f * (float)V_.tall[o->kind];
        wit_t *z = &V_.it[V_.many_it];
        if (!o->kind)
            continue;
        z->kind = o->kind;
        z->who = (uint8_t)i;
        z->over = o->flags & OB_CEIL;
        z->x = (float)o->x * 0.05f;
        z->y = (float)o->y * 0.05f;
        z->z = z->over ? q->h : (float)o->z * 0.05f;
        z->mid = z->over ? z->z - up : z->z + up;
        z->big = 0.02f * (float)V_.round[o->kind];
        z->c = cosine(t);
        z->s = sine(t);
        V_.many_it++;
    }
    V_.glow[2] = 0.0f;
    for (i = 0; i < NOB; i++) {
        const uint32_t k = r->ob[i].kind;
        if (k == X_LAMP || k == X_TV || k == X_DESK || k == X_FRIDGE_OPEN) {
            const float t = (float)r->ob[i].turn * (1.0f / 256.0f), f = k == X_TV ? 0.36f : k == X_DESK ? -0.24f : k == X_FRIDGE_OPEN ? 0.34f : 0.0f;
            if (V_.glow[2] > 0.0f && k == X_LAMP)
                continue;
            V_.glow[0] = (float)r->ob[i].x * 0.05f - f * sine(t);
            V_.glow[1] = (float)r->ob[i].y * 0.05f + f * cosine(t);
            V_.glow[2] = k == X_TV ? 0.76f : k == X_DESK ? 0.98f : k == X_FRIDGE_OPEN ? 1.45f : 1.42f;
            V_.glows = k == X_FRIDGE_OPEN ? 0.95f : k == X_DESK ? 0.22f : 0.42f;
        }
    }
    V_.way_in[3] = 0.0f;
    if (r->open == 2u || q->door == D_FRONT || (V_.many <= 0.0f && q->win_wall != 9u)) {
        const int by_door = r->open == 2u || q->door == D_FRONT;
        const uint32_t wall = by_door ? q->door_wall : q->win_wall;
        const float at = by_door ? q->door_at : q->win_at;
        V_.way_in[0] = wall == 0u || wall == 3u ? at : wall == 1u ? q->w - 0.14f : 0.14f;
        V_.way_in[1] = wall == 1u || wall == 2u ? at : wall == 0u ? q->d - 0.14f : 0.14f;
        V_.way_in[2] = by_door ? 1.4f : 1.6f;
        V_.way_in[3] = !by_door ? 0.16f : r->open == 2u ? (V_.many > 0.0f ? 0.30f : 0.80f) : V_.sil ? 0.10f : 0.26f;
    }
    a = 1.0f / fm_sqrtf(1.0f + q->dip * q->dip);
    V_.fx = c * a;
    V_.fy = s * a;
    V_.fz = q->dip * a;
    V_.uz = a;                                       /* (up, for it) */
    V_.ux = -c * q->dip * a;
    V_.uy = -s * q->dip * a;
    V_.rx = s;
    V_.ry = -c;
    if (V_.who.kind) {
        V_.eye[0] = (float)V_.who.x * 0.05f;
        V_.eye[1] = (float)V_.who.y * 0.05f;
        V_.eye[2] = (float)V_.who.z * 0.05f + 1.95f;
        V_.look[0] = q->cam[0] - V_.eye[0];
        V_.look[1] = q->cam[1] - V_.eye[1];
        a = 1.0f / fm_sqrtf(V_.look[0] * V_.look[0] + V_.look[1] * V_.look[1] + 1e-4f);
        V_.look[0] *= a;
        V_.look[1] *= a;
    }
}
/* ------------------------------------------------------------ what is different --- */
static uint8_t facing(const wob_t *o, float x, float y)        /* which way it would have to be turned, to look there */
{
    const float dx = x - (float)o->x * 0.05f, dy = y - (float)o->y * 0.05f;
    float best = -99.0f;
    uint32_t t, a = 0u;
    for (t = 0u; t < 256u; t += 8u) {
        const float f = (float)t * (1.0f / 256.0f), q = cosine(f) * dy - sine(f) * dx;
        if (q > best) {
            best = q;
            a = t;
        }
    }
    return (uint8_t)a;
}
static uint8_t at_us(const wroom_t *r, const wob_t *o) { return facing(o, PLACE[r->kind].cam[0], PLACE[r->kind].cam[1]); }
static uint32_t sort_of(uint32_t kind) { return kind == X_BALL || kind == X_DOLL || kind == X_POT ? S_SMALL : kind == X_CHAIR || kind == X_STOOL ? S_CHAIR : S_BIG; }
static float odd_(void) { return fm_clampf(((float)V_.turns - 6.0f) * (1.0f / 48.0f), 0.0f, 1.0f); }           /* how odd it has got */
/* somewhere it may stand where nothing does; or NSPOT */
static uint32_t free_spot(const wroom_t *r, const wob_t *o)
{
    uint32_t n, i, k;
    for (n = 0; n < 24u; n++) {
        const uint32_t s = wdice(NSPOT);
        const spot_t *p = &SPOT[r->kind][s];
        if (!(p->what & sort_of(o->kind)))
            continue;
        if (r->kind == R_MEETING && s == 9u && odd_() < 0.6f)    /* (a chair on the table is for later) */
            continue;
        for (i = 0, k = 0u; i < NOB; i++) {
            const wob_t *b = &r->ob[i];
            const int32_t dx = (int32_t)b->x - p->x, dy = (int32_t)b->y - p->y;
            if (b->kind && !(b->flags & (OB_FIX | OB_WALL | OB_CEIL)) && dx * dx + dy * dy < (b == o ? 200 : sort_of(b->kind) == S_SMALL && sort_of(o->kind) == S_SMALL ? 40 : 150))
                k = 1u;
        }
        if (!k)
            return s;
    }
    return NSPOT;
}
static COLD_FN int moved(wroom_t *r, wob_t *o)
{
    uint32_t s = free_spot(r, o);
    if (s >= NSPOT)
        return 0;
    if (r->kind == R_STAIRS && o->kind == X_BALL) {              /* (it comes down the stairs, a few at a time) */
        for (s = NSPOT - 1u; s > 7u; s--)
            if (SPOT[R_STAIRS][s].z == o->z)
                break;
        s = s > 7u ? s - 1u : 12u;
    }
    o->x = SPOT[r->kind][s].x;
    o->y = SPOT[r->kind][s].y;
    o->z = SPOT[r->kind][s].z;
    o->turn = (uint8_t)(SPOT[r->kind][s].turn + (wdice(3u) ? 0u : wdice(80u)));
    return 1;
}
static int looks(uint32_t kind) { return kind == X_CHAIR || kind == X_DOLL || kind == X_TV || kind == X_PHONE; }            /* (it has a front) */
static int becomes(wroom_t *r, uint32_t a, uint32_t b)           /* one of the things that are always there */
{
    uint32_t i;
    for (i = 0; i < NOB; i++)
        if (r->ob[i].kind == a || r->ob[i].kind == b) {
            r->ob[i].kind = (uint8_t)(r->ob[i].kind == a ? b : a);
            return 1;
        }
    return 0;
}
/* one thing about a room is changed. How odd it may be goes by how long this has been going on: 0..1 */
static void change(wroom_t *r, float odd)
{
    uint32_t n, i, k, many = 0u, loose = 0u;
    for (i = 0; i < NOB; i++) {
        many += r->ob[i].kind != 0u;
        loose += r->ob[i].kind && !(r->ob[i].flags & OB_FIX);
    }
    for (n = 0; n < 24u; n++) {
        const uint32_t what = wdice(odd < 0.25f ? 7u : odd < 0.5f ? 11u : 14u);
        wob_t *o;
        for (k = 0, i = wdice(NOB); k < NOB && (!r->ob[i].kind || r->ob[i].flags & OB_FIX); k++)
            i = (i + 1u) % NOB;
        o = &r->ob[i];
        if (!o->kind || o->flags & OB_FIX)
            return;
        if (what < 2u) {                             /* it stands somewhere else */
            if (!(o->flags & (OB_WALL | OB_CEIL)) && moved(r, o))
                return;
        } else if (what == 2u || what == 7u) {       /* it is gone; and may turn up in another room */
            if (loose > 2u) {
                if (V_.nbag < 6u && !(o->flags & OB_WALL))
                    V_.bag[V_.nbag++] = o->kind;
                o->kind = X_NONE;
                return;
            }
        } else if (what == 3u) {                     /* it is turned */
            if ((looks(o->kind) || o->kind == X_CARTON) && !(o->flags & OB_CEIL)) {
                o->turn = (uint8_t)(o->turn + 56u + wdice(144u));
                return;
            }
        } else if (what == 4u) {                     /* something is here that was in another room */
            if (V_.nbag && many < NOB) {
                o = put_in(r, V_.bag[V_.nbag - 1u], 0.0f, 0.0f, 0.0f, 0.0f, 0u);
                if (o && moved(r, o)) {
                    V_.nbag--;
                    return;
                }
                if (o)
                    o->kind = X_NONE;
            }
        } else if (what == 5u) {                     /* the door */
            r->open = (uint8_t)(r->open ? 0u : odd < 0.3f && r->kind != R_ENTRY ? 2u : 1u + wdice(2u));
            return;
        } else if (what == 6u) {                     /* whatever only this room has */
            if (r->kind == R_MEETING) {
                r->marks = (uint8_t)(r->marks < 19u ? r->marks + 1u : 0u);
                return;
            }
            if (r->kind == R_KITCHEN && becomes(r, wdice(2u) ? X_UPPERS : X_FRIDGE, 0xFFu)) {
                for (i = 0; i < NOB; i++)
                    if (r->ob[i].kind == 0xFFu)
                        r->ob[i].kind = r->ob[i].x > 60u ? X_FRIDGE_OPEN : X_UPPERS_OPEN;
                return;
            }
            if (r->kind == R_KITCHEN && (becomes(r, X_UPPERS_OPEN, X_UPPERS) || becomes(r, X_FRIDGE_OPEN, X_FRIDGE)))
                return;
            if (r->kind == R_OFFICE || r->kind == R_CHILDREN) {
                r->lights ^= 8u;
                return;
            }
        } else if (what < 10u) {                     /* it faces the camera */
            if (looks(o->kind) && !(o->flags & OB_CEIL)) {
                o->turn = at_us(r, o);
                if (odd > 0.55f)                     /* they all do */
                    for (k = 0; k < NOB; k++)
                        if (r->ob[k].kind == o->kind && !(r->ob[k].flags & OB_CEIL))
                            r->ob[k].turn = at_us(r, &r->ob[k]);
                return;
            }
        } else if (what == 10u || what == 11u) {     /* a light has failed; or is on again */
            for (k = 0, many = 0u; k < NROOM; k++)
                many += !(V_.room[k].lights & 3u);
            if (r->lights & 3u ? many < 2u : 1) {
                r->lights = (uint8_t)(!(r->lights & 3u) ? r->lights | 3u : r->kind == R_MEETING && (r->lights & 3u) == 3u ? r->lights & ~1u : r->lights & ~3u);
                return;
            }
        } else if (what == 12u) {                    /* it is on the ceiling */
            if ((o->kind == X_CHAIR || o->kind == X_STOOL || o->kind == X_DOLL) && r->kind != R_STAIRS && !o->z) {
                o->flags ^= OB_CEIL;
                return;
            }
        } else if (many < NOB && o->kind == X_CHAIR) {           /* and there is one more than there was */
            wob_t *q = put_in(r, X_CHAIR, 0.0f, 0.0f, 0.0f, 0.0f, 0u);
            if (q && moved(r, q)) {
                q->turn = at_us(r, q);
                return;
            }
            if (q)
                q->kind = X_NONE;
        }
    }
}
/* somebody: the way in. A place, where in it, how high; whether the lights are out, whether we see eyes */
typedef struct { uint8_t room, x, y, z, dark, eyes; } step_t;
#define NWAY 7u
static const step_t WAY[NWAY] = {
    {R_ENTRY, 0, 0, 0, 0, 0},                        /* behind the glass of the front door */
    {R_ENTRY, 0, 0, 0, 0, 0},                        /* and then the door is open */
    {R_STAIRS, 72, 99, 51, 0, 0},                    /* at the top of the stairs */
    {R_STAIRS, 72, 54, 22, 1, 1},                    /* on them */
    {R_MEETING, 110, 48, 0, 0, 0},                   /* at the head of the table, and the chairs have all turned to look */
    {R_CHILDREN, 50, 62, 0, 1, 1},                   /* in the middle of the ring */
    {R_OFFICE, 53, 29, 0, 1, 1},                     /* here */
};
static void somebody(wroom_t *r)
{
    const step_t *s = &WAY[V_.come];
    uint32_t i;
    if (V_.come == 0u) {
        V_.sil = 1u;
        r->open = 0u;
    } else if (V_.come == 1u)
        r->open = 1u;
    else {
        V_.who.kind = X_WHO;
        V_.who.x = s->x;
        V_.who.y = s->y;
        V_.who.z = s->z;
        V_.who.turn = at_us(r, &V_.who);
        for (i = 0; i < NOB; i++) {                  /* (nothing stands where they do; what can look at them does) */
            wob_t *o = &r->ob[i];
            const int32_t dx = (int32_t)o->x - s->x, dy = (int32_t)o->y - s->y;
            if (o->kind && !(o->flags & (OB_FIX | OB_WALL)) && dx * dx + dy * dy < 120)
                o->kind = X_NONE;
            else if (o->kind == X_CHAIR && s->room == R_MEETING)
                o->turn = facing(o, V_.who.x * 0.05f, V_.who.y * 0.05f);
            else if (o->kind == X_CHAIR && s->room == R_CHILDREN)
                o->turn = (uint8_t)(facing(o, V_.who.x * 0.05f, V_.who.y * 0.05f) + 128u);
        }
    }
    if (s->dark)
        r->lights &= (uint8_t)~11u;
    V_.eyes = s->eyes;
    r->been = 1u;
    V_.wait = 3u;
    if (++V_.come == NWAY)
        V_.end = 6u;
}
/* which room is next, and what has been done to it since; then it is begun */
static void next_room(void)
{
    uint32_t i, best = 0u, most = 0u, k;
    float odd = odd_();
    wroom_t *r;
    V_.who.kind = X_NONE;
    V_.eyes = V_.sil = 0u;
    if (V_.end && --V_.end == 0u) {                  /* and in the end everything is as it was */
        rooms_new();
        V_.turns = V_.nbag = V_.come = 0u;
    }
    V_.wait -= V_.wait != 0u;
    if (V_.at != -1)
        V_.show = 0u;
    if (V_.show)                                     /* (we have come out of what is on the board in there) */
        best = R_MEETING;
    else if (V_.turns < NROOM)                       /* first they are all shown */
        best = (V_.turns + V_.from) % NROOM;         /* (from any of them on) */
    else if (!V_.end && V_.turns > 19u && !V_.wait && V_.come < NWAY && WAY[V_.come].room != V_.now)
        best = WAY[V_.come].room;
    else {
        const uint32_t soon = wdice(3u) == 0u;       /* (one that was here a moment ago; or the one that hasn't been seen for longest, more or less) */
        for (i = 0; i < NROOM; i++) {
            const uint32_t ago = (V_.turns - V_.room[i].last) & 255u, score = soon && ago == 2u ? 999u : ago * 4u + wdice(7u);
            if (i != V_.now && score > most) {
                most = score;
                best = i;
            }
        }
    }
    r = &V_.room[best];
    V_.next = best;
    if (V_.turns >= NROOM) {
        if (r->been) {                               /* (where they were they aren't; the lights are on) */
            r->been = 0u;
            r->lights = 11u;
            r->open = 0u;
        }
        k = V_.owed > 2u ? 2u : V_.owed;
        k = !k && V_.since > 1u ? 1u : k;
        V_.since = k ? 0u : V_.since + 1u;
        if (odd < 0.3f && k > 1u)
            k = 1u;
        if (odd > 0.55f && k && unit() < 0.6f)
            k++;
        while (k--) {
            change(r, odd);
            V_.owed -= V_.owed != 0u;
        }
        if (!V_.end && V_.turns > 19u && !V_.wait && V_.come < NWAY && WAY[V_.come].room == best)
            somebody(r);
    }
    r->last = (uint8_t)V_.turns;
    V_.at = 0;
    room_light();
}
/* where on the screen something in that room is: 0, a window, or a door, or what hangs there; 1, what may be on the board. How large its half is; 0, it isn't to be seen */
static COLD_FN float watch_place(uint32_t n, uint32_t board, float *x, float *y)
{
    static const float AT[NROOM][4] = {{1.5f, 6.95f, 1.45f, 0.55f}, {2.1f, 5.15f, 1.84f, 0.36f}, {4.0f, 1.45f, 1.52f, 0.42f}, {6.13f, 2.4f, 1.46f, 0.49f}, {2.0f, 4.2f, 1.45f, 0.50f}, {0.0f, 3.4f, 1.5f, 0.50f}};
    const uint32_t k = n < NROOM ? V_.room[n].kind : 0u;
    const place_t *q = &PLACE[k];
    const float *p = AT[k], c = cosine(q->yaw), s = sine(q->yaw), a = 1.0f / fm_sqrtf(1.0f + q->dip * q->dip), dx = p[0] - q->cam[0], dy = p[1] - q->cam[1], dz = p[2] - q->cam[2];
    const float on = (c * dx + s * dy + q->dip * dz) * a, u = (s * dx - c * dy) / fm_maxf(on, 0.1f), v = (-dz + q->dip * (c * dx + s * dy)) * a / fm_maxf(on, 0.1f);
    float z = q->zoom;
    uint32_t i;
    if (n >= NROOM || on < 0.3f || (board && k != R_MEETING))
        return 0.0f;
    for (i = 0; i < 6u; i++)                         /* (the glass bends it: how much goes by where it is) */
        z = q->zoom * (0.88f + 0.15f * (u * u + v * v) / (z * z));
    *x = 120.0f + 120.0f * (V_.room[n].flip ? -u : u) / z;
    *y = 120.0f + 120.0f * v / z;
    if (*x < 14.0f || *x > 226.0f || *y < 14.0f || *y > 226.0f)
        return 0.0f;
    return 120.0f * p[3] / (on * z);
}
/* ------------------------------------------------------------------- the picture --- */
/* gone from for a while (the film): the rooms are as they were left. Or nearly */
static COLD_FN void watch_keep(void)
{
    uint32_t i;
    if (V_.turns < NROOM && V_.now > 5u)
        return;
    for (i = 0; i < NROOM; i++)
        F.kept.room[i] = V_.room[i];
    F.kept.turns = V_.turns;
    F.kept.come = V_.come;
    F.kept.wait = V_.wait;
    F.kept.tone = V_.tone;
    F.kept.ok = 1u;
}
static COLD_FN void watch_born(void)
{
    uint32_t i;
    for (i = 0; i < sizeof V_; i++)
        ((uint8_t *)&V_)[i] = 0u;
    V_.now = 99u;
    V_.from = wdice(NROOM);
    V_.tone = wdice(3u);
    V_.first = 1u;
    sizes();
    rooms_new();
    if (F.kept.ok) {
        for (i = 0; i < NROOM; i++)
            V_.room[i] = F.kept.room[i];
        V_.turns = F.kept.turns;
        V_.come = F.kept.come;
        V_.wait = F.kept.wait;
        V_.tone = F.kept.tone;
        V_.owed = 2u;                                /* (while nobody was looking) */
    }
    V_.show = F.hold && still.ok;
    V_.at = V_.show ? -1 : 0;
    next_room();
    V_.left = 0.0f;
    V_.heard = 0xFFFFFFFFu;
    for (i = 0; i < LOOK_W * LOOK_W; i++)
        fb[i] = 6u;
}
static void keep(uint32_t i, uint32_t v)             /* six bits of it */
{
    uint8_t *p = V_.pix + (i >> 2) * 3u;
    const uint32_t k = i & 3u;
    if (k == 0u) p[0] = (uint8_t)((p[0] & 0xC0u) | v);
    else if (k == 1u) { p[0] = (uint8_t)((p[0] & 63u) | v << 6); p[1] = (uint8_t)((p[1] & 0xF0u) | v >> 2); }
    else if (k == 2u) { p[1] = (uint8_t)((p[1] & 15u) | v << 4); p[2] = (uint8_t)((p[2] & 0xFCu) | v >> 4); }
    else p[2] = (uint8_t)((p[2] & 3u) | v << 2);
}
static OWN_FN void watch(const view_t *v, float dt)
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
    n = (int32_t)(57600.0f * dt * pace * ((F.phase == F_HOLD || F.phase == F_DARK) && V_.first ? (F.quick ? 3.0f : 0.9f) : V_.first ? 0.36f : 0.145f)) + 1;
    for (; n > 0 && V_.at < W * W; n--, V_.at++)
        keep((uint32_t)V_.at, wdot(V_.at % W, V_.at / W));
    V_.left -= dt * pace;
    if (V_.at >= W * W && (V_.first || (F.phase != F_TAKE && F.phase != F_MELT)) && (v->sound == SOUND_NIGHT && !V_.first ? v->turns != V_.told : V_.left <= 0.0f)) {
        /* it is time. (The owner's, seeing it dissolve: "it needs to flick visuals over to the next room not fade") */
        V_.told = v->turns;
        V_.first = 0u;
        for (i = 0; i < LOOK_W * LOOK_W; i += 4u) {
            const uint8_t *p = V_.pix + (i >> 2) * 3u;
            fb[i] = (uint8_t)((p[0] & 63) << 2);
            fb[i + 1u] = (uint8_t)(((p[0] >> 6) | (p[1] & 15) << 2) << 2);
            fb[i + 2u] = (uint8_t)(((p[1] >> 4) | (p[2] & 3) << 4) << 2);
            fb[i + 3u] = (uint8_t)(p[2] >> 2 << 2);
        }
        V_.flick = 1.0f;
        V_.now = V_.next;
        V_.turns++;
        V_.left = 9.5f;
        V_.dealt = 0u;
        if (v->sound != SOUND_NIGHT)
            V_.owed += wdice(3u) != 0u;
        next_room();
        V_.dealt = 1u;
    }
    V_.flick = fm_maxf(0.0f, V_.flick - dt * 4.0f);  /* the picture catches itself: a quarter of a second */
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
}
static OWN_FN void watch_band(uint16_t *px, int32_t y0, int32_t rows)
{
    int32_t y, x;
    uint32_t g = V_.grain ^ (uint32_t)y0 * 2654435761u;
    const int32_t slip = (int32_t)(11.0f * V_.flick * V_.flick);
    for (y = y0; y < y0 + rows; y++, px += W) {
        /* the tape: a few rows are a dot or two aside, where it is pulled; a band goes slowly up it that is a little lighter; every other row is a little darker */
        const float at = (float)y * (1.0f / 240.0f) - 1.0f + V_.roll, band_ = at - fm_floorf(at), w = (V_.pull + 2.2f * V_.flick * V_.flick) * (0.25f + fm_expf(-60.0f * (band_ - 0.5f) * (band_ - 0.5f))) * 1.5f * sine((float)y * 0.021f + K.t * 0.6f);
        const int32_t off = (int32_t)(w + 100.5f) - 100, more = (band_ > 0.42f && band_ < 0.58f ? (int32_t)(9.0f * smooth_(1.0f - fm_fabsf(band_ - 0.5f) * 12.5f)) : 0) - (y & 1 ? 5 : 0);
        const uint8_t *p = fb + ((y + slip) % W) * W;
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
#undef RL
#undef STEP
#undef SP
#undef ONSTEP
