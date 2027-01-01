/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the picture. Eight small worlds, one to a shell; each is a thing that behaves, not a pattern that repeats, so
 * nobody (its maker included) knows what it will do next.
 *   TRAILS  snails, each a voice of the drone, writing it down as they go: the width of a trail is how loud that voice
 *           was as it passed. They follow one another's trails, as snails do. The old ones dry
 *   SAND    a screen full of it, heaped round something that never keeps its shape
 *   LIDS    what is there with the eyes shut: a murk of grain, and faces that nearly come out of it and blur apart
 *   MAZE    corridors and halls, from inside, for ever, in the dark; smoke, and neon somewhere in it that is heard where it stands
 *   RAIN    water, from above, in the dark, and neon paint falling into it; each note is a drop
 *   WOOD    a path through a wood at night, walked, and cut in lino (wood.h)
 *   SUNKEN  a city at the bottom of the sea, drifted through (sunken.h)
 *   ALOFT   the ground, from under an aeroplane (aloft.h)
 *   TILES   triangles that mix and cancel (tiles.h)
 *   WATCH   six rooms, a camera in each (watch.h)
 * All but the maze, the rain, the sea and the ground in flat inks on the dark, those four in full colour. Nothing strobes, and the beat is never shown in time (docs/SCIENCE.md). */
/* a function by itself. (Everything that is only called from one place ends up in one place; past 128 KB the FM-1's compiler can't jump across it, and gives up) */
#define OWN_FN __attribute__((noinline))
#ifdef __clang__                                  /* and one that is only wanted once in a while: small rather than quick (at -O2 the program was 2 KB short of all the room there is) */
#define COLD_FN __attribute__((noinline, minsize))
#else
#define COLD_FN __attribute__((noinline))
#endif
#include "look.h"
#include "fastmath.h"
#if defined(PLAT_HOST) || defined(SNAIL_TOOL) || defined(SNAIL_WEB)
#define LK_POOL
#else
#define LK_POOL __attribute__((section(".pool")))
#endif
#define W ((int32_t)LOOK_W)
#define WF ((float)LOOK_W)

static LK_POOL uint8_t fb[LOOK_W * LOOK_W] __attribute__((aligned(4)));         /* 0 the ground; 1..127 the first ink, 129..255 the second */
/* the worlds' own memory: one lives at a time */
#define NSNAIL 7
#define NLOOP 6u                                    /* the bodies the sand lies round */
#define LG 88                                       /* the lids' */
#define NFEAT 22                                    /* what a face is made of */
#define MZ 32                                       /* so many blocks round; what goes out at one side comes in at the other */
#define GX 31u                                      /* its light, worked out every eight dots */
#define GY 17u
#define NTROD 24u                                   /* how many rooms back we remember */
#define NCORNER 14u
#define NPLAN 8                                     /* and how many blocks ahead it is settled where we go */
typedef struct { float x, y, cx, cy, hue, ph, lit; uint8_t kind, on, near_, n; int8_t at[NCORNER][2]; } lamp_t;
typedef struct { int16_t light[5][3], half; uint8_t ink, edge, doors, part, old; struct { int16_t under, low, high, rgb[3]; uint8_t punder, phigh, plow; } door[2]; float at[2]; } col_t;            /* a column of wall; and over what doorways it is seen through */
#define DOOR 0.21f                                  /* the top of a doorway, above the eye (the ceiling: 0.5) */
#define NODD 3u                                     /* things that have no business to be there, at once */
#define NBOX 9u
#define DG 116                                      /* the rain's paint: so many dots across, */
#define DROWS 8                                     /* and so many rows of it kept aside while it is stirred */
#define SG 60                                       /* the sand: its lie, every four dots */
#define RG 120                                      /* the water: so many cells across, two dots each. Its height, now and just before, lies in fb */
#define NDROP 12u
#define USNOW 110u                                  /* the drowned city's: what is always coming down */
#define NTRUNK 72                                   /* the wood's: so many trees at once */
typedef struct { float x, y, lit, hue; uint8_t n, on, kind, glow, turn; int8_t box[NBOX][7]; int16_t rgb[3], from, to; } odd_t;      /* a thing of boxes: x0 y0 x1 y1, 1/128 of a block; from, to, 1/100 up from the eye; what it is made of */
typedef struct { int16_t x, y; uint8_t r, lit; } candle_t;      /* 1/8 dots */
#define NCANDLE 84u
typedef struct { float x, z, lean, r, tall; uint32_t id; } trunk_t;
#define NSTROKE 1100u                               /* its boughs and grass */
typedef struct { int16_t x, y, dx, dy, sag; uint8_t w0, w1, lo, hi, v, pad; } stroke_t;                /* 1/16 dots */
#define WATCH_NOB 12u
typedef struct { uint8_t kind, x, y, z, turn, flags; } wob_t;             /* something in one of the rooms that are watched: where, in 5 cm; which way, in 256ths of a turn */
typedef struct { wob_t ob[WATCH_NOB]; uint8_t kind, flip, lights, open, last, marks, been, spare; } wroom_t;
typedef struct { float x, y, r, turn, age, g, under; uint8_t on, kind, hue, left, gone; } shell_t_;             /* SHORE: something the water left: where, how large, which way */
typedef struct { float x, y, g, dir; uint8_t on, side, wet; } step_t_;
typedef struct { float u, z, v, l; uint32_t far_; } rspark_t;               /* RUSH: a light on it: how far along the line, how far down, how fast */
typedef struct { float x, y, z, mid, big, c, s; uint8_t kind, who, over; } wit_t;
typedef struct { float x, y, tx, ty, px, py, way, side, pace, next, wait, size, fresh; uint8_t state, coat, kind; } walker_t;       /* TUBE: somebody; where the last foot fell */
#define NLEAF 5u                                    /* BOOK: so many pages in the air at once */
#define NPLATE 16u                                  /* and what may be printed in it: the pictures there were before it */
#define NWALK 18u
#define FLOOR 122u
#define NCAR 14u                                    /* ALOFT: at night, on the roads */
#define TUBE_AT (-130.0f)                           /* where its train stands */
static LK_POOL union {
    struct { int16_t z[SG + 1][SG + 1]; int8_t lean[SG + 1][SG + 1], in[2][512]; float band[512], wave[2][SG + 1]; int8_t grain[128][128]; int16_t slope[256], hollow[256]; uint32_t odd; int32_t out; } sand;
    struct { uint16_t f[LG * LG], tired[LG * LG]; uint8_t tone[(LG + 1) * (LG + 1)], to[LG * LG]; } lids;
    struct { uint8_t under[23 * 23]; int32_t x, y, w, h; } cap[NSNAIL];        /* the trails': a snail's round front, and what it lies on */
    struct {
        uint8_t smoke[64 * 64], map[MZ * MZ], round[MZ * MZ][3], pale[MZ * MZ], panel[(MZ / 2) * (MZ / 2)], sill[MZ * MZ];                 /* round: the light that comes round the corners */
        lamp_t lamp[NPLACE];
        odd_t odd[NODD];
        col_t col[LOOK_W];
        int16_t air[GY][GX][3], ground[GY][GX][3], bot[LOOK_W];
        uint16_t lie[GY][GX][3];
        float z[LOOK_W];
        int32_t row[LOOK_W];
        uint16_t flat[376];
        uint8_t bright[LOOK_W];
        uint32_t old[MZ], ncandle;                                 /* which blocks are the old house */
        candle_t candle[NCANDLE];
        struct { int32_t cell; uint16_t c[4][3]; } last[LOOK_W / 2];            /* the colours at both ends of the stretch that each other column was in when the band before ended */
    } maze;
    struct { uint8_t dye[DG][DG * 3], keep[DROWS][DG * 3]; uint32_t row[2][RG + 1];
        struct { float x, y, r, a, f, t, wet, load; uint8_t left, hue; } drop[NDROP];
        struct { float x, y, more, reach; const uint8_t *ink; } in[NDROP]; uint32_t nin; int32_t at, have; float amp, lasts, was[18][3]; uint8_t wash[18]; } rain;              /* falling (t < 0), or ringing the water. In cells */
    struct { uint8_t n[128 * 128], thin[60 * 60], dark[60]; float kap[52]; uint32_t id[52]; trunk_t t[NTRUNK]; stroke_t s[NSTROKE]; uint16_t upto[NTRUNK]; float px[52], pz[52], ph[52], hor, moon, tan_; int32_t turn, many, top, end; uint32_t ns; } wood;
    struct { uint8_t h[64 * 64][4], kind[64 * 64], brk[6][120], shade[65], fleck[USNOW][4]; uint16_t snow[USNOW][3]; float sea[96][3], tone[4][3];
        struct { float x, y, r, a, nx, ny; uint32_t id; } wave[3]; /* a blow, going out */
        uint16_t t[30 * 120];                                      /* a band of it, half as wide as the screen */
        int16_t first[120], cur[120];                              /* each column's stretches: the first, and the one we are at */
        struct { uint8_t a, b; int16_t mid; uint16_t inv; } body[120];
        struct { uint8_t x, y; uint16_t v; } lamp[8];
        struct { int16_t y0, y1, x[9]; uint16_t step; uint8_t k, wide, pale; } strand[24];
        float x, y, z, a, va, vz, to, look_t, deep, deep_t, go, roll, foc, ifoc, hor, gap, tx, ty, big_t, big_x, big_y, big_z, big_a, big_d, big_side;
        uint32_t hues, weed, nseg, npane, nlamp, nweed; int32_t big, tower_ok, bx0, bx1; } sunk;
    struct { uint8_t next[LOOK_W], cloud[63][63]; uint16_t lut[256]; float under[LOOK_W], left, side, at, day, open, cx, cy, thick, thick_to, thick_t; int32_t row, top, done; uint32_t fill, white, dark, puff[8];
        struct { float x, y, a, t; } glint[8];
        struct acar { float x, y, turn, v, a, to; } car[14]; uint32_t night, odd, wide[256]; } aloft;
    struct { grid_t g; float p[3], way, white, f, hold, px, py, ox, oy, age[NLIT]; uint32_t pal, to, now; uint8_t tog[LOOK_W] __attribute__((aligned(4))), part[LOOK_W], seen[NLIT]; uint16_t lut[5], row[LOOK_W]; } tiles;
    struct { uint8_t tex[128][64], fine[64], dim[64], glow[64], lit[32][64]; uint16_t round_[76][76], out[76][76], lut[2048]; rspark_t spark[64]; int16_t at[64][6][2]; uint8_t wide[64][6], much[64][6]; int32_t cx, cy; uint32_t next, head, left; float own[64], shade[64], soft[64], soft2[64], gone, way, hue, speed, bend; } rush;
    struct { uint32_t was[7], now[7], ph, heard, due, rides, floor, last, of, lit, up, passed, grain; int32_t n; float t, left, next, fade, open, speed, light; uint16_t lut[256]; } lift;
    struct { uint8_t cell[64][64], dot[4][16][64]; float out[128], edge[128], reach[128], line[128], age[128], sun[6], fx, foot, ftall, lean, damp, let, turn_, x, way, t, day, q, top, step_t, sx, sy, sdir; int32_t col[128], ix; uint32_t n, fell, nput, nstep, nft, fig, fwait, over; int8_t put[8]; shell_t_ sh[16]; step_t_ ft[14]; } shore;
    struct { uint8_t tooth[64 * 64]; int8_t wob[64]; uint16_t lut[256]; walker_t walk[NWALK]; uint8_t poster[4], floor[FLOOR * LOOK_W]; float t, wait, come, x, v, open, boil, curl, curl_to, turn, loose, wear; uint32_t phase, hand, odd, quiet, busy, row, even; } tube;
    struct { uint8_t tex[64 * 64], rk[LOOK_W], door[LOOK_W]; float rz[LOOK_W], cz[LOOK_W], up[LOOK_W], mote[30][3]; uint16_t gx[2][LOOK_W], gy[2][LOOK_W], ca[LOOK_W], ra[LOOK_W], lut[64]; int32_t cu[LOOK_W], ru[LOOK_W];
        float lw, h, e, s, slope, bend, bend_to, bx, by, turn_t, left, dim, way, last, foot, len, t, fear, wide; uint32_t room, heard, odd, kind, grain, first; } hole;
    struct { int8_t pressed[64][64]; uint16_t lut[256]; struct { float t, len, p; uint32_t nth; uint8_t on, front, faint; } leaf[NLEAF]; float through, zoom, since, rest, warm, was, gap, pale; uint32_t want, fast, due, shown, turns, till, hue, up, plate; uint8_t right, behind; uint32_t from; float shut, off; uint8_t table[240][60], cover[192][118]; } book;
    struct { uint8_t pix[43200]; wroom_t room[6]; wob_t who; wit_t it[WATCH_NOB + 1u]; uint32_t many_it; uint8_t bag[6], round[28], tall[28]; uint16_t lut[64]; float left, flick, pull, roll, many, fx, fy, fz, rx, ry, ux, uy, uz, glow[3], glows, way_in[4], eye[3], look[2]; int32_t at;
        uint32_t now, next, turns, owed, since, heard, told, nbag, come, wait, sil, end, eyes, first, dealt, tone, grain, show, from; } watch;
} M;
static struct {
    uint16_t lut[256];
    uint32_t seed, own, world, rng, row, inks, ink_to;             /* (seed: the sound's, which may become another while we look. own: what this picture was made from, and stays) */
    float ink_f, ink_t;
    float lit, rest, tide, fresh, t, dry;
    struct { float x, y, h, turn, sat, w, v, gone; } s[NSNAIL];       /* a creature: where, heading, its turning, tired of trails */
    struct { float turn, loud, a[4], ph[4]; } lp[NLOOP];        /* the sand's bodies */
    struct { float t, rise, hold, melt, gap, z, x, y, turn, tip, lean, wide, jaw, brow, mouth, seed, veil, stray, half; float d[NFEAT][2], late[NFEAT], own[NFEAT][3]; int on; } face[2];
    uint32_t lrow;                                              /* the lids' next row */
    int32_t bx, by, din, dout;                                  /* the maze: the block we are in, the way we came and are going (0 along x, 1 y, 2 back, 3 up) */
    float along, head, tilt, pan, mx, my, drag, hue, foc, cs, sn;
    float tint[3], dr[2][2];                                    /* the strip lights' colour; the doorways a look has just gone through */
    uint32_t ndoor;
    float wash, washed, calm, since, who, wx, wy;               /* the screen filled with a colour: how much, which, how long ago; and somebody */
    float blur, gone, wdx, wdy, bounced;
    int32_t plan[NPLAN], gx, gy;
    int16_t trod[NTROD][2];
    uint32_t burst, there, nth;
    int16_t core[NPLACE][3], whiten;
    float blow[1], out;                                         /* the sand's: what is sliding, and how far the lines have gone */
    float gap, step, shower;                                    /* the rain: until the next, and how far the water is behind */
    uint32_t flip, hues, hue_was;
    float curl[4], stir;
    float w_s, w_kap, w_to, w_turn, w_look, w_face, w_bear, w_moon, w_who, w_whos, w_whoside, w_whoz;      /* the wood */
    uint32_t w_at, w_left, w_sea;
    int32_t w_sky0, w_sky1;
    int32_t make;                                               /* so many rows (or moments) of it are still to be made, before there is anything to see */
    int32_t pick;                                               /* the picture chosen (GLO), or -1: the shell's own */
} K;

/* ------------------------------------------------------------- small things --- */
#define MAZY(w_) ((w_) == W_MAZE || (w_) == W_HOUSE)            /* the one, or what it is instead */
static uint32_t rnd(void)
{
    uint32_t x = K.rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return K.rng = x;
}
static float unit(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static float span_(float a, float b) { return a + (b - a) * unit(); }
static float both(void) { return 2.0f * unit() - 1.0f; }
static float sine(float t) { t -= fm_floorf(t); return sn_sin[(uint32_t)(int32_t)(t * 511.99f) & 511u]; }   /* t in turns */
static float cosine(float t) { return sine(t + 0.25f); }
static float ease(float *v, float to, float k) { return *v += (to - *v) * fm_minf(k, 1.0f); }
static float smooth_(float t) { return t * t * (3.0f - 2.0f * t); }
static int32_t clamp_(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static uint32_t swap(uint32_t c) { return ((c >> 8) | (c << 8)) & 0xFFFFu; }

static inline uint32_t mix565(uint32_t a, uint32_t b, uint32_t t)      /* t 0..32 of b */
{
    uint32_t p = (a | a << 16) & 0x07E0F81Fu, q = (b | b << 16) & 0x07E0F81Fu;
    p = (p + (((q - p) * t) >> 5)) & 0x07E0F81Fu;
    return (p | p >> 16) & 0xFFFFu;
}

/* ------------------------------------------------------------------- inks --- */
/* a ground and two inks, chosen by hand: earth, slate, lichen, bone, rust, chalk */
#define NINK 18u
static const uint8_t INK[NINK][9] = {
    {14, 12, 11, 226, 214, 190, 178, 74, 44},       /* bone, rust */
    {12, 16, 14, 176, 184, 132, 206, 150, 58},      /* lichen, mustard */
    {11, 17, 26, 214, 220, 214, 196, 128, 74},      /* chalk on slate, clay */
    {24, 13, 11, 214, 112, 66, 236, 208, 164},      /* oxide, sand */
    {13, 14, 16, 188, 190, 192, 112, 118, 126},     /* graphite */
    {10, 18, 20, 122, 162, 158, 222, 206, 172},     /* verdigris, shell */
    {20, 16, 9, 218, 178, 92, 134, 92, 52},         /* straw, bark */
    {17, 13, 17, 214, 176, 168, 122, 60, 58},       /* skin, liver */
    {8, 15, 24, 98, 138, 176, 226, 220, 200},       /* rain, paper */
    {15, 18, 11, 126, 146, 84, 220, 214, 186},      /* moss, milk */
    {8, 13, 28, 236, 170, 84, 62, 128, 188},        /* night, amber, sea */
    {22, 10, 26, 232, 146, 166, 108, 96, 198},      /* plum, rose, violet */
    {6, 21, 19, 118, 218, 174, 228, 108, 82},       /* deep green, jade, coral */
    {22, 8, 12, 240, 118, 84, 152, 62, 134},        /* wine, coral, magenta */
    {10, 12, 32, 156, 166, 242, 234, 108, 148},     /* indigo, periwinkle, pink */
    {19, 18, 8, 222, 206, 112, 68, 158, 138},       /* olive, straw, teal */
    {4, 19, 30, 88, 202, 226, 228, 188, 118},       /* petrol, ice, sand */
    {25, 14, 5, 240, 162, 62, 92, 150, 92},         /* umber, orange, leaf */
};
/* the ground stays as it is, whatever the light: so dark, the screen has few colours, and a ground that dimmed would
 * change its tint. Only the inks brighten and fade */
static uint32_t mix3(const uint8_t *a, const uint8_t *b, float t)
{
    float r = (float)a[0] + ((float)b[0] - (float)a[0]) * t, g = (float)a[1] + ((float)b[1] - (float)a[1]) * t,
          l = (float)a[2] + ((float)b[2] - (float)a[2]) * t;
    return (uint32_t)(int32_t)(r * (31.0f / 255.0f) + 0.5f) << 11 | (uint32_t)(int32_t)(g * (63.0f / 255.0f) + 0.5f) << 5
           | (uint32_t)(int32_t)(l * (31.0f / 255.0f) + 0.5f);
}
/* the colours aren't a picture's for good (the owner's: "the sand and the lids and the trails and the wood should change colour"): every half a minute or so
 * they melt, over a quarter of one, into others */
static void inks_now(uint8_t *o)
{
    int32_t f = (int32_t)(256.0f * smooth_(fm_clampf(K.ink_f, 0.0f, 1.0f)));
    uint32_t i;
    for (i = 0; i < 9u; i++)
        o[i] = (uint8_t)((INK[K.inks][i] * (256 - f) + INK[K.ink_to][i] * f) >> 8);
}
static void inks_on(float dt)
{
    K.ink_t -= dt;
    if (K.ink_t > 0.0f)
        return;
    K.ink_f += dt * (1.0f / 15.0f);
    if (K.ink_f >= 1.0f) {
        K.inks = K.ink_to;
        K.ink_f = 0.0f;
        K.ink_t = 26.0f + 1.0f * (float)(rnd() >> 24 & 15u);
        K.ink_to = (K.inks + 1u + (rnd() >> 9) % (NINK - 1u)) % NINK;
    }
}
static void ink(void)                               /* the whole table, each frame: the picture's light is the breath's */
{
    uint8_t p[9];
    uint32_t i;
    inks_now(p);
    if (K.lit < 0.25f)                               /* (dark is dark, for the ground too: it was left showing, and then it was gone) */
        for (i = 0; i < 9u; i++)
            p[i] = (uint8_t)(int32_t)((float)p[i] * smooth_(fm_clampf((K.lit - 0.02f) * (1.0f / 0.23f), 0.0f, 1.0f)));
    for (i = 0; i < 128u; i++) {
        float t = (float)i * (1.0f / 127.0f);
        K.lut[i] = (uint16_t)swap(mix3(p, p + 3, t * K.lit));
        K.lut[128u + i] = (uint16_t)swap(mix3(p, p + 6, t * K.lit));
    }
}
uint32_t look_text(float bright)
{
    uint8_t p[9];
    inks_now(p);
    return mix3(p, p + 3, fm_clampf(bright, 0.0f, 1.0f));
}

/* -------------------------------------------------------------------- pen --- */
static inline void dot(int32_t x, int32_t y, uint32_t v, uint32_t second)        /* the stronger mark stays */
{
    if ((uint32_t)x < LOOK_W && (uint32_t)y < LOOK_W) {
        uint8_t *p = fb + y * W + x;
        if (v > (*p & 127u))
            *p = (uint8_t)(v | second);
    }
}
static void wipe(void)
{
    uint32_t *p = (uint32_t *)(void *)fb, i;
    for (i = 0; i < LOOK_W * LOOK_W / 4u; i++)
        p[i] = 0u;
}

#include "film.h"
static float part_hz[96], part_amp[96];              /* what sounds now */
/* -------------------------------------------------------------- creatures --- */
static void wander(uint32_t i, float dt, float speed, float edge)
{
    float dx, dy, c, s;
    K.s[i].turn += (both() * 0.9f - K.s[i].turn * 0.35f) * dt;
    K.s[i].h += K.s[i].turn * dt * 0.35f;
    c = cosine(K.s[i].h);
    s = sine(K.s[i].h);
    dx = WF * 0.5f - K.s[i].x;
    dy = WF * 0.5f - K.s[i].y;
    if (dx * dx + dy * dy > edge * edge)            /* near the rim it bears round, the shorter way */
        K.s[i].h += (c * dy - s * dx > 0.0f ? 0.11f : -0.11f) * dt;
    K.s[i].x += c * speed * dt;
    K.s[i].y += s * speed * dt;
}

/* ----------------------------------------------------------------- TRAILS --- */
static uint32_t smell(float x, float y)
{
    int32_t i = (int32_t)x, j = (int32_t)y;
    if (i < 2 || j < 2 || i >= W - 2 || j >= W - 2)
        return 0;
    return (uint32_t)(fb[j * W + i] & 127u) + (fb[j * W + i + 2] & 127u) + (fb[(j + 2) * W + i] & 127u);
}
/* A snail is round in front. The front is laid over the picture and lifted off again before it moves, so what it leaves
 * behind is only the trail */
static void caps_off(void)
{
    int32_t k, x, y;
    for (k = NSNAIL - 1; k >= 0; k--) {
        for (y = 0; y < M.cap[k].h; y++)
            for (x = 0; x < M.cap[k].w; x++)
                fb[(M.cap[k].y + y) * W + M.cap[k].x + x] = M.cap[k].under[y * 23 + x];
        M.cap[k].w = M.cap[k].h = 0;
    }
}
/* slime: round across, wet, and lit low from one side. at: -1 .. 1 across it; nx ny: which way across is; e: how far in from its edge */
#define LX (-0.62f)
#define LY (-0.78f)
static uint32_t wet(float at, float nx, float ny, float e, float beat, int32_t x, int32_t y)
{
    float up, l, tone;
    if (e < 0.0f)
        return 2u;
    at = fm_clampf(at, -1.0f, 1.0f);
    up = fm_sqrtf(1.0f - at * at);
    l = at * (nx * LX + ny * LY) * 0.80f + up * 0.55f;
    tone = 15.0f + 62.0f * fm_maxf(l, 0.0f) + 13.0f * beat;
    if (l > 0.80f)                                          /* where it shines */
        tone += (l - 0.80f) * 260.0f;
    tone += (float)((((uint32_t)x * 7u + (uint32_t)y * 13u) ^ ((uint32_t)x * (uint32_t)y)) & 7u) - 3.5f;      /* and is not quite smooth */
    return (uint32_t)(int32_t)fm_clampf(e < 1.0f ? tone * 0.75f : tone, 6.0f, 126.0f);
}
static void cap_on(uint32_t i, float w, uint32_t second)
{
    float c = cosine(K.s[i].h), s = sine(K.s[i].h), r = fm_minf(w + 1.6f, 10.5f), cx = K.s[i].x, cy = K.s[i].y;
    int32_t x0 = (int32_t)(cx - r), y0 = (int32_t)(cy - r), x1 = (int32_t)(cx + r) + 1, y1 = (int32_t)(cy + r) + 1, x, y;
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > W ? W : x1;
    y1 = y1 > W ? W : y1;
    if (x1 <= x0 || y1 <= y0 || x1 - x0 > 23 || y1 - y0 > 23)
        return;
    M.cap[i].x = x0;
    M.cap[i].y = y0;
    M.cap[i].w = x1 - x0;
    M.cap[i].h = y1 - y0;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) {
            uint8_t *p = fb + y * W + x;
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, a = dx * c + dy * s, e = w - fm_sqrtf(dx * dx + dy * dy + 1e-6f);
            M.cap[i].under[(y - y0) * 23 + x - x0] = *p;
            if (a > -0.6f && e > -1.6f)
            {
                float q = fm_sqrtf(dx * dx + dy * dy + 1e-6f);
                *p = (uint8_t)(wet(q / w, dx / q, dy / q, e, 1.0f, x, y) | second);
            }
        }
}
static OWN_FN void trails(const view_t *v, float dt)
{
    float *hz = part_hz, *amp = part_amp;
    float each[NSNAIL], full[NSNAIL], beat = 0.5f + 0.5f * cosine(K.t * v->beat);
    uint32_t n = snail_partials(hz, amp, 96), i, k;
    int32_t j;
    for (i = 0; i < NSNAIL; i++)
        each[i] = 0.0f;
    for (i = 0; i < n; i++) {                       /* who hears what: a snail to an octave or so */
        float o = 1.15f * fm_log2f(hz[i] / v->shell->root) + 0.3f;
        k = o < 0.0f ? 0u : (uint32_t)(int32_t)o;
        each[k < NSNAIL ? k : NSNAIL - 1u] += amp[i];
    }
    caps_off();
    /* drying: a few rows a frame; quick at first, and the last of it hardly ever */
    K.dry += dt * 36.0f;
    while (K.dry >= 1.0f) {
        uint8_t *p = fb + K.row * LOOK_W;
        K.dry -= 1.0f;
        for (j = 0; j < W; j++) {
            uint32_t c = p[j] & 127u;
            if (c > 60u || (c > 9u && (rnd() & 7u) < (c > 26u ? 5u : 2u)))
                p[j] = (uint8_t)(p[j] - (c > 60u ? 1u + (c >> 5) : 1u));
        }
        K.row = K.row + 1u >= LOOK_W ? 0u : K.row + 1u;
    }
    for (i = 0; i < NSNAIL; i++) {
        float sp = (6.0f + 1.3f * (float)i) * (0.45f + 0.9f * (1.0f - K.tide)) * v->vol, c, s, w, step, q;
        /* it smells ahead, to one side and the other: a trail draws it, until it has had enough of trails */
        float l, r, a = K.s[i].h - 0.09f, b = K.s[i].h + 0.09f, reach = 11.0f;
        l = (float)smell(K.s[i].x + cosine(a) * reach, K.s[i].y + sine(a) * reach);
        r = (float)smell(K.s[i].x + cosine(b) * reach, K.s[i].y + sine(b) * reach);
        K.s[i].sat += dt * (K.s[i].sat > 0.0f ? -1.0f : (l + r > 90.0f ? 1.0f : 0.0f));
        if (K.s[i].v > 14.0f) { K.s[i].sat = 9.0f + 9.0f * unit(); K.s[i].v = 0.0f; }
        if (l + r > 90.0f && K.s[i].sat <= 0.0f)
            K.s[i].v += dt;
        q = (r - l) * (1.0f / 300.0f) * (K.s[i].sat > 0.0f ? -0.6f : 1.0f);
        K.s[i].h += fm_clampf(q, -1.0f, 1.0f) * 0.16f * dt * (0.2f + sp * 0.12f);
        wander(i, dt * v->vol, sp, 74.0f + 9.0f * (float)i);
        /* and writes: across its path, as wide as its voice is loud, notched by the beat (in space, never in time) */
        ease(&K.s[i].w, fm_sqrtf(each[i]) * (8.0f + 3.0f * (float)(i & 1u)), dt * 3.0f);
        c = cosine(K.s[i].h);
        s = sine(K.s[i].h);
        w = fm_minf(1.4f + K.s[i].w, 8.0f);
        full[i] = w;
        K.s[i].gone += sp * dt * v->vol;
        if (K.s[i].gone < w) {                           /* and round where it set out */
            q = 1.0f - K.s[i].gone / w;
            w *= fm_sqrtf(fm_maxf(1.0f - q * q, 0.02f));
        }
        w *= 0.55f + 0.45f * beat;
        for (step = 1.0f; step < 4.5f; step += 0.7f) {       /* its shadow, on whatever lies there, away from the light */
            float far_ = w * (fm_fabsf(s * LX - c * LY)) + step, x = K.s[i].x - LX * far_, y = K.s[i].y - LY * far_;
            int32_t ix = (int32_t)x, iy = (int32_t)y;
            if (x >= 0.0f && y >= 0.0f && ix < W && iy < W) {
                uint8_t *p = fb + iy * W + ix;
                uint32_t v_ = *p & 127u;
                if (v_ > 12u)
                    *p = (uint8_t)((*p & 128u) | (v_ - ((v_ - 8u) >> (step < 2.6f ? 2 : 3))));
            }
        }
        for (step = -w - 1.6f; step <= w + 1.6f; step += 0.5f) {       /* laid over what is there, a dark line down each side */
            float e = w - fm_fabsf(step), x = K.s[i].x - s * step, y = K.s[i].y + c * step;
            int32_t ix = (int32_t)x, iy = (int32_t)y;
            if (x >= 0.0f && y >= 0.0f && ix < W && iy < W) {
                uint8_t *p = fb + iy * W + ix;
                if (e >= 0.0f || (*p & 127u) < 100u || *p >> 7 != ((i % 3u) == 1u))
                    *p = (uint8_t)(wet(step / w, -s, c, e, beat, ix, iy) | ((i % 3u) == 1u ? 128u : 0u));
            }
        }
    }
    for (i = 0; i < NSNAIL; i++)
        if (K.s[i].gone > 1.0f)
            cap_on(i, fm_minf(full[i], 1.0f + K.s[i].gone), (i % 3u) == 1u ? 128u : 0u);
}

/* ------------------------------------------------------------------- SAND --- */
/* The whole screen is sand, with a low light across it and a wind over it. What the wind heaps up are the outlines of something that never keeps
 * its shape: a few soft bodies that drift, swell with what is sounding, run together and part; the ridges are the lines of equal depth round them,
 * always moving outward, so that a line is born, joins its neighbour's, and leaves. Round each runs the wave of the sound itself, the left ear's
 * round half of them, the right's round the others. Over the ridges go the wind's own small ripples; and over everything, grains, blown. (The owner's: "full screen sand
 * being blown but ... the shapes appearing to be morphing more"; before that, "waveforms in the shapes") */
static void sand_grains(void);
static void sand_born(void)
{
    uint32_t i, k;
    sand_grains();
    for (i = 0; i < NLOOP; i++) {
        K.lp[i].turn = unit();
        K.lp[i].loud = 0.0f;
        for (k = 0; k < 4u; k++) {
            K.lp[i].a[k] = 0.3f;
            K.lp[i].ph[k] = unit();
        }
    }
    for (i = 0; i <= SG; i++)
        M.sand.wave[0][i] = M.sand.wave[1][i] = 0.0f;
    K.blow[0] = 0.0f;
    K.out = 0.0f;
}
static OWN_FN void sand(const view_t *v, float dt)
{
    float *amp = part_amp, cx[NLOOP], cy[NLOOP], big[NLOOP];
    uint32_t n = snail_partials(part_hz, amp, 96), i, e;
    int32_t x, y;
    snail_wave(M.sand.in[0], M.sand.in[1]);
    for (e = 0; e < 2u; e++) {                       /* the wave of each ear, from where it rises through nothing: so it stands */
        float a = 0.0f, all = 0.0f;
        uint32_t at = 60u;
        for (i = 0; i < 512u; i++) {
            a += ((float)M.sand.in[e][i] - a) * 0.22f;
            M.sand.band[i] = a;
            all += a * a;
        }
        all = 0.10f * v->vol / (fm_sqrtf(all * (1.0f / 512.0f)) + 1.0f);
        for (i = 60u; i < 200u; i++)
            if (M.sand.band[i - 1u] < 0.0f && M.sand.band[i] >= 0.0f) {
                at = i;
                break;
            }
        for (i = 0; i <= SG; i++)
            M.sand.wave[e][i] += (fm_clampf(M.sand.band[at + i * 4u] * all, -0.30f, 0.30f) - M.sand.wave[e][i]) * fm_minf(1.0f, dt * 1.3f);
    }
    /* the bodies: each goes its own slow way about, and is as big as something that sounds is loud */
    for (i = 0; i < NLOOP; i++) {
        float to = n ? 0.45f + 1.0f * fm_sqrtf(fm_minf(1.0f, amp[(i * 5u) % n] * 2.0f)) : 0.5f;
        ease(&K.lp[i].loud, to, dt * 0.5f);
        K.lp[i].ph[0] += dt * (0.013f + 0.0030f * (float)i);
        K.lp[i].ph[1] -= dt * (0.010f + 0.0037f * (float)i);
        K.lp[i].ph[2] += dt * (0.021f + 0.0020f * (float)i);
        cx[i] = 0.5f + 0.40f * sine(K.lp[i].ph[0]) + 0.10f * sine(K.lp[i].ph[2] * 1.7f);
        cy[i] = 0.5f + 0.40f * cosine(K.lp[i].ph[1]) + 0.10f * cosine(K.lp[i].ph[2]);
        big[i] = (0.010f + 0.017f * K.lp[i].loud * (0.75f + 0.25f * sine(K.lp[i].ph[2]))) * (i % 3u == 2u ? -0.7f : 1.0f);        /* (one in three is a hollow) */
    }
    K.out += dt * (0.035f + 0.035f * K.tide);        /* the lines move out */
    M.sand.out = (int32_t)(K.out * 256.0f);
    M.sand.odd ^= 1u;
    for (y = M.sand.odd & 1u && K.fresh < 2.9f ? 1 : 0; y <= SG; y += K.fresh < 2.9f ? 2 : 1) {         /* (every other row of it at a time: they move slowly, and a lean is measured between rows of the same turn) */
        float fy = (float)y * (1.0f / (float)SG);
        for (x = 0; x <= SG; x++) {
            float fx = (float)x * (1.0f / (float)SG), z = 0.0f, wx = fx + 0.050f * sine(fy * 1.3f + K.t * 0.017f), wy = fy + 0.050f * sine(fx * 1.1f - K.t * 0.013f);
            for (i = 0; i < NLOOP; i++) {
                float ax = wx - cx[i], ay = wy - cy[i], d2 = ax * ax + ay * ay, q = big[i] / (d2 + 0.016f), aa = fm_fabsf(ax), bb = fm_fabsf(ay), way;
                way = aa > bb ? 0.5f * bb / (aa + 0.001f) : 1.0f - 0.5f * aa / (bb + 0.001f);          /* (how far round, 0..1 in a quarter, and back: so it joins up) */
                way = (ax < 0.0f ? 2.0f - way : way) * 0.5f;
                way = (ay < 0.0f ? 2.0f - way : way) * 0.5f * (float)(SG - 1);
                z += q * (1.0f + M.sand.wave[i & 1u][(int32_t)way] + (M.sand.wave[i & 1u][(int32_t)way + 1] - M.sand.wave[i & 1u][(int32_t)way]) * (way - (float)(int32_t)way));
            }
            z = 2.6f * z / (1.0f + 0.14f * fm_fabsf(z));
            M.sand.z[y][x] = (int16_t)(int32_t)(z * 256.0f);     /* (in ridges: 256 to one; how far they have moved out is taken off as it is drawn) */
        }
    }
    for (y = M.sand.odd & 1u && K.fresh < 2.9f ? 1 : 0; y <= SG; y += K.fresh < 2.9f ? 2 : 1)                        /* which way it leans to the light, there: -127 .. 127 */
        for (x = 0; x <= SG; x++) {
            int32_t x0 = x ? x - 1 : 0, x1 = x < SG ? x + 1 : SG, y0 = y ? y - 1 : 0, y1 = y < SG ? y + 1 : SG;
            float gx = (float)(int16_t)(M.sand.z[y][x1] - M.sand.z[y][x0]), gy = (float)(int16_t)(M.sand.z[y1][x] - M.sand.z[y0][x]), l = fm_sqrtf(gx * gx + gy * gy);
            M.sand.lean[y][x] = (int8_t)(int32_t)(-127.0f * (gx * LX + gy * LY) / (l + 26.0f));
        }
    K.blow[0] += dt * 7.0f;                          /* (the grains that are sliding: seven moves a second) */
    if (K.blow[0] > 4096.0f)
        K.blow[0] -= 4096.0f;
}
/* Sand, seen by its grains: each has a face of its own, that has the light or hasn't, so that a slope is so many bright ones and so many dark, not a shade. It
 * was blown over once, by a wind: "remove the wind over the surface and just have the blobs moving and looking more sandlike". Only where it is too steep
 * to lie do grains move, and that is downhill */
static void sand_grains(void)                        /* (worked out once: it was three hashes and a hill to every dot of every picture) */
{
    int32_t x, y;
    for (y = 0; y < 128; y++)
        for (x = 0; x < 128; x++) {
            uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u, c = ((uint32_t)x >> 1) * 3266489917u + (uint32_t)(y >> 1) * 2246822519u;          /* (they lie in twos and fours) */
            h = (h ^ (h >> 13)) * 1274126177u;
            h ^= h >> 16;
            c = (c ^ (c >> 15)) * 668265263u;
            M.sand.grain[y][x] = (h >> 6 & 255u) == 0u ? (int8_t)127 : (int8_t)((int32_t)(h & 63u) - 32 + ((int32_t)(c >> 27) - 16));        /* (127: a crystal, turned just so) */
        }
    for (x = 0; x < 256; x++) {                      /* a ridge: a long soft rise, a round top, a short fall, as steep as sand will lie, and a foot where it runs out; and it is darker in the hollow */
        M.sand.slope[x] = (int16_t)(x < 150 ? 14 + (x * x >> 9) : x < 194 ? 58 - (x - 150) * 3 : x < 226 ? -74 - (x - 194) * 2 : -138 + (x - 226) * 5);
        M.sand.hollow[x] = (int16_t)(50 + ((x > 226 ? x - 256 : x < 22 ? x - 22 : 0) >> 1));
    }
}
static void sand_band(int32_t top, int32_t rows)
{
    int32_t x, y;
    const uint32_t slid = (uint32_t)(int32_t)K.blow[0] * 97u;
    const int32_t out = M.sand.out * 4;
    for (y = top; y < top + rows; y++) {
        const int16_t *z0 = M.sand.z[y >> 2], *z1 = M.sand.z[(y >> 2) + 1];
        const int8_t *l0 = M.sand.lean[y >> 2], *l1 = M.sand.lean[(y >> 2) + 1], *g0 = M.sand.grain[(uint32_t)(y + (y >> 7) * 37) & 127u], *g1 = M.sand.grain[(uint32_t)(y + 61) & 127u];
        uint8_t *p = fb + y * W;
        const int32_t f = y & 3;
        int32_t a1 = z0[0] * 4 + (int16_t)(z1[0] - z0[0]) * f, m1 = l0[0] * 4 + (l1[0] - l0[0]) * f;
        for (x = 0; x < W; x += 4) {
            const int32_t k = x >> 2, l_ = m1, a_ = a1;
            int32_t a = a_ - out, b, l = l_, m, q;
            a1 = z0[k + 1] * 4 + (int16_t)(z1[k + 1] - z0[k + 1]) * f;
            m1 = l0[k + 1] * 4 + (l1[k + 1] - l0[k + 1]) * f;
            b = (int16_t)((a1 - a_) >> 2);                        /* (quarter steps, across) */
            m = (m1 - l_) >> 2;
            for (q = 0; q < 4; q++, a += b, l += m) {
                const uint32_t at = (uint32_t)(a >> 2) & 255u;
                const int32_t face = at - 195u < 45u ? g1[((uint32_t)(x + q) + slid) & 127u] : g0[(uint32_t)(x + q + (x >> 7) * 53) & 127u];
                int32_t tone = M.sand.hollow[at] + (M.sand.slope[at] * l >> 8);
                tone += face == 127 ? (tone > 40 ? 60 : 16) : face * (22 + (tone > 0 ? tone : 0)) >> 6;
                *p++ = (uint8_t)(tone >= 30 ? (tone > 127 ? 127 : tone) : 128 + (tone < 0 ? 0 : tone));
            }
        }
    }
}

/* ------------------------------------------------------------------- LIDS --- */
/* A face is a landscape: soft hills and hollows on a skull, and one low light across them. No outline is ever drawn; it is
 * there only where the light catches it. x, y, how wide, how tall, how high (- a hollow), how far forward it stands */
static const int8_t FEAT[NFEAT][6] = {
    {0, -8, 35, 46, 62, 0}, {0, 42, 23, 25, 24, 4},                             /* the skull, the jaw */
    {-25, -27, 14, 6, 11, 16}, {25, -27, 14, 6, 11, 16},                        /* the brows */
    {-25, -13, 12, 9, -25, 10}, {25, -13, 12, 9, -25, 10},                      /* the sockets */
    {-25, -11, 8, 5, 10, 14}, {25, -11, 8, 5, 10, 14},                          /* the lids, shut */
    {0, -8, 5, 18, 15, 24}, {0, 13, 8, 7, 19, 30}, {-7, 17, 4, 4, 6, 22}, {7, 17, 4, 4, 6, 22},      /* the nose */
    {-34, 9, 13, 11, 12, 8}, {34, 9, 13, 11, 12, 8}, {-28, 35, 9, 13, -11, 6}, {28, 35, 9, 13, -11, 6},      /* the cheeks */
    {0, 25, 7, 5, -6, 22}, {0, 32, 14, 5, 12, 22}, {0, 40, 17, 4, -24, 20}, {0, 48, 12, 5, 14, 20},   /* the mouth */
    {0, 56, 10, 4, -7, 16}, {0, 66, 12, 9, 16, 16},                             /* and the chin */
};
static COLD_FN void face_new(uint32_t k, float gap)
{
    uint32_t i;
    K.face[k].on = 1;
    K.face[k].t = -gap;
    K.face[k].rise = 9.0f + 6.0f * unit();
    K.face[k].hold = 2.5f + 4.0f * unit();
    K.face[k].melt = 10.0f + 8.0f * unit();
    K.face[k].z = 1.05f + 0.85f * unit() * unit();             /* how near: some fill the dark, and don't fit it */
    K.face[k].x = both() * (22.0f + 34.0f * (K.face[k].z - 1.0f));
    K.face[k].y = both() * (14.0f + 30.0f * (K.face[k].z - 1.0f));
    K.face[k].turn = both() * 0.95f;                          /* looking past you, one way or the other */
    K.face[k].tip = both() * 0.095f;
    K.face[k].wide = 0.88f + 0.24f * unit();
    K.face[k].jaw = 0.86f + 0.30f * unit();
    K.face[k].brow = 0.6f + 0.8f * unit();
    K.face[k].mouth = 0.6f + 0.9f * unit();
    K.face[k].lean = both();
    K.face[k].seed = unit();
    K.face[k].veil = unit() * unit() + 0.12f;                                  /* how far from clear it stays, even at its clearest */
    /* It is a shape first, and a face only nearly: its parts never quite find their places, some are missing, and one side of
     * it is hardly there. One in four strays so far that it is only a shape */
    K.face[k].stray = unit() < 0.25f ? 1.6f : 0.75f + 0.45f * unit();
    K.face[k].half = both();
    for (i = 0; i < NFEAT; i++) {
        float side = (float)FEAT[i][0] * (1.0f / 34.0f) * (K.face[k].half < 0.0f ? -1.0f : 1.0f), there = i < 2u ? 1.0f : 1.15f - 0.75f * unit();
        K.face[k].own[i][0] = both() * (i < 2u ? 9.0f : 11.0f) * K.face[k].stray;
        K.face[k].own[i][1] = both() * (i < 2u ? 8.0f : 9.0f) * K.face[k].stray;
        K.face[k].own[i][2] = there * (1.0f - 0.55f * fm_clampf(side, 0.0f, 1.0f)) * (i > 1u && unit() < 0.16f * K.face[k].stray ? 0.1f : 1.0f);
    }
    for (i = 0; i < NFEAT; i++) {                             /* where each part goes when it comes apart, and when */
        K.face[k].d[i][0] = both() * 46.0f + K.face[k].lean * 26.0f;
        K.face[k].d[i][1] = both() * 34.0f + 12.0f;
        K.face[k].late[i] = unit();
    }
}
static void lids_born(void)
{
    uint32_t i;
    for (i = 0; i < LG * LG; i++) {
        M.lids.f[i] = M.lids.tired[i] = 60u << 8;
        M.lids.to[i] = 60u;
    }
    K.lrow = 0;
    face_new(0, 3.0f);
    face_new(1, 24.0f);
    K.face[0].t = K.face[0].rise * (0.95f * unit() - 0.15f);         /* (we come upon one that is just appearing, or is nearly there, or not yet) */
}
/* a face as it is this moment: every part of it placed, spread and weighed, ready for the light. 0: nothing of it to see */
typedef struct { float x, y, ax, ay, h, rx; } part_t;
static float face_now(uint32_t k, part_t *p)
{
    float t = K.face[k].t, up_ = fm_clampf(t / K.face[k].rise, 0.0f, 1.0f),
          off = fm_clampf((t - K.face[k].rise - K.face[k].hold) / K.face[k].melt, 0.0f, 1.0f);
    float ca = cosine(K.face[k].tip + 0.012f * sine(K.t * 0.019f + K.face[k].seed)), sa = sine(K.face[k].tip + 0.012f * sine(K.t * 0.019f + K.face[k].seed));
    float turn = K.face[k].turn + 0.22f * sine(K.t * 0.014f + K.face[k].seed), z = K.face[k].z * (1.0f + 0.04f * K.tide + 0.10f * off);
    uint32_t i;
    if (t <= 0.0f || off >= 1.0f)
        return 0.0f;
    for (i = 0; i < NFEAT; i++) {
        const int8_t *f = FEAT[i];
        /* each part comes into focus in its own time, and goes out of it in its own time */
        float in = fm_clampf(up_ * 1.7f - 0.7f * K.face[k].late[i], 0.0f, 1.0f), out = fm_clampf(off * 1.6f - 0.6f * (1.0f - K.face[k].late[i]), 0.0f, 1.0f);
        float blur, x = (float)f[0] * K.face[k].wide, y = (float)f[1], rx = (float)f[2], ry = (float)f[3], h = (float)f[4], bx, by, px;
        in = in * in * (3.0f - 2.0f * in);
        out *= out * (2.0f - out);
        blur = 4.6f + 5.0f * K.face[k].veil + 34.0f * (1.0f - in) + 40.0f * out;
        if (i == 1u || i > 19u)
            y = 20.0f + (y - 20.0f) * K.face[k].jaw;
        if (i == 2u || i == 3u)
            h *= K.face[k].brow;
        if (i > 15u && i < 20u)
            rx *= 0.7f + 0.3f * K.face[k].mouth;
        if (i == 18u)
            ry *= 0.7f + 0.8f * K.face[k].mouth;
        x = x * (1.0f - 0.16f * turn * turn) + turn * (float)f[5] * 0.62f;          /* turned: what stands forward goes further */
        h *= K.face[k].own[i][2];
        x += K.face[k].own[i][0];
        y += K.face[k].own[i][1];
        x += K.face[k].d[i][0] * out + (1.0f - in) * K.face[k].d[i][0] * -0.35f;
        y += K.face[k].d[i][1] * out + (1.0f - in) * 10.0f;
        bx = fm_sqrtf(rx * rx + blur * blur);
        by = fm_sqrtf(ry * ry + blur * blur * (1.0f + 1.2f * out));                  /* (it runs downwards as it goes) */
        h *= rx * ry / (bx * by) * (1.0f + 0.5f * out);
        px = x * ca - y * sa;
        p[i].x = WF * 0.5f + K.face[k].x + px * z;
        p[i].y = WF * 0.5f + K.face[k].y + (x * sa + y * ca) * z;
        p[i].ax = 1.0f / (bx * bx * z * z);
        p[i].ay = 1.0f / (by * by * z * z);
        p[i].h = h * z;
        p[i].rx = 2.0f * by * z;
    }
    return up_ * up_ * (3.0f - 2.0f * up_) * (1.0f - off * off * off) * (0.88f - 0.20f * K.face[k].veil);
}
static OWN_FN void lids(const view_t *v, float dt)
{
    static part_t part[2][NFEAT];
    float show[2], lx, ly, spread[2];
    int32_t x, y, k, i, row;
    uint32_t r, n;
    for (k = 0; k < 2; k++) {
        K.face[k].t += dt;
        if (K.face[k].t > K.face[k].rise + K.face[k].hold + K.face[k].melt)
            face_new((uint32_t)k, 2.0f + 11.0f * unit());    /* nothing for a while; or the other, coming up through it */
        show[k] = face_now((uint32_t)k, part[k]);
        spread[k] = 6.0f + 8.0f * K.face[k].veil + 2.0f * sine(K.t * 0.037f + K.face[k].seed) + 40.0f * fm_clampf((K.face[k].t - K.face[k].rise - K.face[k].hold) / K.face[k].melt, 0.0f, 1.0f)
                    + 16.0f * (1.0f - fm_clampf(K.face[k].t / K.face[k].rise, 0.0f, 1.0f));
    }
    for (k = 0; k < 4; k++)
        wander((uint32_t)k, dt, 8.0f, 84.0f);
    lx = cosine(0.56f + 0.10f * sine(K.t * 0.0113f));         /* the light goes slowly from one side to over the brow */
    ly = sine(0.56f + 0.10f * sine(K.t * 0.0113f));
    for (row = 0; row < 6; row++) {                          /* a few rows a frame: all of it moves slowly */
        y = (int32_t)K.lrow;
        K.lrow = K.lrow + 1u >= LG ? 0u : K.lrow + 1u;
        for (x = 0; x < LG; x++) {
            float px = ((float)x + 0.5f) * (WF / LG), py = ((float)y + 0.5f) * (WF / LG), z = 0.0f, tone;
            for (k = 0; k < 4; k++) {                        /* the murk: long soft things, turning as they go */
                float dx = px - K.s[k].x, dy = py - K.s[k].y, c = cosine(K.s[k].h), s = sine(K.s[k].h);
                float u = dx * c + dy * s, w = dy * c - dx * s + 0.006f * u * u * (k & 1 ? 1.0f : -1.0f);
                float q = u * u * 0.00020f + w * w * (k & 1 ? 0.0026f : 0.0011f);
                z += q < 4.0f ? (1.0f - q * 0.25f) * (1.0f - q * 0.25f) * (k == 2 ? -0.7f : 1.0f) : 0.0f;
            }
            tone = 0.25f + 0.17f * z;
            for (k = 0; k < 2; k++) {
                float h = 0.0f, gx = 0.0f, gy = 0.0f, m, l, wx, wy, e;
                if (show[k] <= 0.004f)
                    continue;
                /* seen as through moving water; the more it goes, the more it runs. And seen twice, the two drawing apart */
                wx = px + spread[k] * sine(py * 0.0061f + K.t * 0.031f + K.face[k].seed) * 0.8f;
                wy = py + spread[k] * sine(px * 0.0052f - K.t * 0.024f + K.face[k].seed * 2.0f) * 0.6f;
                for (e = -1.0f; e < 2.0f; e += 2.0f) {
                    float ex = wx + e * spread[k] * 0.52f, ey = wy + e * spread[k] * 0.20f * K.face[k].lean;
                    for (i = 0; i < NFEAT; i++) {
                        const part_t *p = &part[k][i];
                        float dy = ey - p->y, dx, q;
                        if (dy > p->rx || dy < -p->rx)
                            continue;
                        dx = ex - p->x;
                        q = 1.0f - 0.25f * (dx * dx * p->ax + dy * dy * p->ay);
                        if (q > 0.0f) {
                            h += q * q * p->h;
                            gx -= q * dx * p->ax * p->h;
                            gy -= q * dy * p->ay * p->h;
                        }
                    }
                }
                h *= 0.5f;
                gx *= 0.5f;
                gy *= 0.5f;
                l = (gx * lx + gy * ly) * -1.0f;             /* turned to the light, or from it */
                l = 0.35f + 0.56f * l / fm_sqrtf(1.0f + 0.75f * l * l) + 0.0032f * (h - 40.0f);
                m = fm_clampf(h * 0.032f - 0.12f, 0.0f, 1.0f);
                m = m * m * (3.0f - 2.0f * m) * show[k];
                tone += (fm_clampf(l, 0.04f, 0.98f) - tone) * m * 0.88f;
            }
            M.lids.to[y * LG + x] = (uint8_t)(int32_t)(fm_clampf(tone, 0.0f, 1.0f) * 255.0f);
        }
    }
    r = (uint32_t)(int32_t)(fm_minf(dt * 2.2f, 1.0f) * 256.0f);
    n = (uint32_t)(int32_t)(fm_minf(dt * 0.13f, 1.0f) * 65536.0f);
    for (i = 0; i < LG * LG; i++) {
        int32_t f = (int32_t)M.lids.f[i], g = (int32_t)M.lids.tired[i], a;
        f += (((int32_t)M.lids.to[i] << 8) - f) * (int32_t)r >> 8;
        g += ((f - g) >> 2) * (int32_t)(n >> 2) >> 12;       /* an eye tires of what it looks at: then sees its ghost */
        M.lids.f[i] = (uint16_t)f;
        M.lids.tired[i] = (uint16_t)g;
        a = (f - ((g - (62 << 8)) * 3 >> 3)) >> 8;
        M.lids.tone[(i / LG) * (LG + 1) + i % LG] = (uint8_t)clamp_(a, 0, 255);
    }
    for (y = 0; y < LG; y++)
        M.lids.tone[y * (LG + 1) + LG] = M.lids.tone[y * (LG + 1) + LG - 1];
    for (x = 0; x <= LG; x++)
        M.lids.tone[LG * (LG + 1) + x] = M.lids.tone[(LG - 1) * (LG + 1) + x];
    /* the grain: each speck comes or goes by itself, now and then, by how light it is there: nothing moves, all of it does */
    r = rnd() | 1u;
    for (k = 0; k < (int32_t)(220000.0f * dt); k++) {
        uint32_t at, gx, gy, g, tx, ty, t;
        r = r * 1664525u + 1013904223u;
        at = ((r >> 16) * (LOOK_W * LOOK_W)) >> 16;
        gy = at / LOOK_W;
        gx = at - gy * LOOK_W;
        tx = gx * LG * 256u / LOOK_W;
        ty = gy * LG * 256u / LOOK_W;
        g = (ty >> 8) * (LG + 1) + (tx >> 8);
        tx &= 255u;
        ty &= 255u;
        t = (M.lids.tone[g] * (256u - tx) + M.lids.tone[g + 1u] * tx) * (256u - ty)
            + (M.lids.tone[g + LG + 1u] * (256u - tx) + M.lids.tone[g + LG + 2u] * tx) * ty;
        t >>= 16;                                    /* 0..255 */
        {
            uint32_t q = rnd(), dark = (q >> 5) & 255u, d = (dark * dark) >> 8;          /* (more dark than light) */
            /* (no two flecks quite one shade: the screen has so few this dark that they would all change tint at once) */
            uint32_t val = (d < t ? 9u + ((t * t * (30u + (dark >> 2))) >> 14) : 0u) + ((q >> 22) & 7u);
            fb[at] = (uint8_t)((val > 127u ? 127u : val) | (t + ((q >> 14) & 63u) < 124u ? 128u : 0u));
        }
    }
    (void)v;
}

/* ------------------------------------------------------------------- MAZE --- */
/* A maze to be lost in, in the dark, full of smoke; a new one with each shell. Nobody steers but the music: where the way divides, it goes
 * to the side the last note was on. The only light is neon, a few pieces of it standing about, each its own colour: it is seen in the
 * smoke round a corner before it is seen, throws shadows, and lies in the wet on the floor. Each also hums, where it is (snail.c, places).
 * What is on a wall is a map: the way we have just come. And somebody is always a little ahead, going round the next corner: only the back of
 * them is ever seen.
 * Drawn in full colour, a band at a time, as the screen takes it (maze_band): what is worked out here beforehand is the light. */
static const int8_t DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};
#define POOL 132                                     /* where the smoke's own pattern is thicker than this, the floor is wet */
#define PALE 11.0f
#define AT(x, y) M.maze.map[((uint32_t)(y) & (MZ - 1u)) * MZ + ((uint32_t)(x) & (MZ - 1u))]          /* 0: open */
static float round_(float d) { return d - (float)MZ * fm_floorf(d / (float)MZ + 0.5f); }        /* the shorter way round */
static float turn_to(float from, float to)           /* the shorter way round, in turns */
{
    float d = to - from;
    return d - fm_floorf(d + 0.5f);
}
/* magenta, violet, blue, cyan, acid, amber (never a pure red: that is the worst of colours to have come and go) */
static const float NEON[6][3] = {{1.0f, 0.10f, 0.62f}, {0.52f, 0.13f, 1.0f}, {0.10f, 0.30f, 1.0f}, {0.04f, 0.80f, 0.78f}, {0.34f, 0.86f, 0.10f}, {1.0f, 0.46f, 0.08f}};
static void neon(float h, float *c)                  /* h in turns round the six */
{
    float f = (h - fm_floorf(h)) * 6.0f;
    uint32_t i = (uint32_t)(int32_t)f % 6u, j = (i + 1u) % 6u, k;
    f = smooth_(f - (float)(int32_t)f);
    for (k = 0; k < 3u; k++)
        c[k] = NEON[i][k] + (NEON[j][k] - NEON[i][k]) * f;
}
static float noise(const uint8_t *t, float x, float y)       /* out of a 64 x 64 of it, between the dots; x, y in dots. 0..1 */
{
    int32_t ix = (int32_t)fm_floorf(x), iy = (int32_t)fm_floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy, a, b;
    const uint8_t *p = t + (iy & 63) * 64, *q = t + ((iy + 1) & 63) * 64;
    a = (float)p[ix & 63] + ((float)p[(ix + 1) & 63] - (float)p[ix & 63]) * fx;
    b = (float)q[ix & 63] + ((float)q[(ix + 1) & 63] - (float)q[ix & 63]) * fx;
    return (a + (b - a) * fy) * (1.0f / 255.0f);
}
/* The maps, that were square-cornered, curl a little more like a shell the further in we are, or the nearer it is ("the shell needs to be subtle though in the maze it could be the lights
 * become more shell like") */
static void shelled(lamp_t *t)
{
    const float q = F.curl * unit() * 1.35f, turn = unit(), way = unit() < 0.5f ? -1.0f : 1.0f, most = (float)(t->n > 1u ? t->n - 1u : 0u);
    int8_t was[NCORNER][2];
    uint32_t i;
    if (q < 0.08f || t->n < 2u)
        return;
    for (i = 0; i < t->n; i++) {
        was[i][0] = t->at[i][0];
        was[i][1] = t->at[i][1];
    }
    for (i = 0; i < NCORNER; i++) {
        const float a = (float)i * (1.0f / (float)(NCORNER - 1u)), e = a * most, r = 60.0f * fm_exp2f(-2.6f * (1.0f - a)), g = fm_minf(1.0f, q);
        const uint32_t k = (uint32_t)(int32_t)fm_minf(e, most - 0.001f);
        const float f = e - (float)k, x = (float)was[k][0] + (float)(was[k + 1u][0] - was[k][0]) * f, y = (float)was[k][1] + (float)(was[k + 1u][1] - was[k][1]) * f;
        t->at[i][0] = (int8_t)(int32_t)(x + (r * cosine(turn + way * a * 1.75f) - x) * g);
        t->at[i][1] = (int8_t)(int32_t)(y + (r * sine(turn + way * a * 1.75f) - y) * g);
    }
    t->n = (uint8_t)NCORNER;
}
static OWN_FN void lamp_put(uint32_t i, float near_, float far_)              /* it stands somewhere between so near and so far, where we may well come */
{
    lamp_t *t = &M.maze.lamp[i];
    uint32_t n, k, d;
    t->on = 0u;
    for (n = 0; n < 40u; n++) {
        int32_t x = K.bx, y = K.by, far = 3 + (int32_t)((rnd() >> 9) % 8u);
        float r = 1e9f, dx, dy;
        for (d = (uint32_t)K.dout; far > 0 || !(x & 1) || !(y & 1); far--) {
            uint32_t w = (d + 3u + (rnd() >> 9) % 3u) & 3u;
            for (k = 0; k < 4u && (AT(x + DX[w], y + DY[w]) || (w == ((d + 2u) & 3u) && k < 3u)); k++)
                w = (w + 1u) & 3u;
            if (k == 4u)
                w = (d + 2u) & 3u;
            d = w;
            x = (x + DX[d]) & (MZ - 1);
            y = (y + DY[d]) & (MZ - 1);
        }
        dx = round_((float)x + 0.5f - K.mx);
        dy = round_((float)y + 0.5f - K.my);
        if (dx * dx + dy * dy < near_ * near_ || dx * dx + dy * dy > far_ * far_)
            continue;
        for (k = 0; k < NPLACE; k++)                 /* (not two together: each lights its own stretch) */
            if (k != i && M.maze.lamp[k].on) {
                dx = round_(M.maze.lamp[k].x - (float)x - 0.5f);
                dy = round_(M.maze.lamp[k].y - (float)y - 0.5f);
                r = fm_minf(r, dx * dx + dy * dy);
            }
        if (r < (n < 26u ? 6.5f : 2.5f))
            continue;
        t->kind = (uint8_t)((rnd() >> 9) % 5u ? 1u : 0u);
        t->x = (float)x + 0.5f;
        t->y = (float)y + 0.5f;
        t->cx = 0.0f;
        t->cy = 0.0f;
        for (k = 0; k < 4u && AT(x + DX[d], y + DY[d]); k++)
            d = (d + 1u) & 3u;
        if (t->kind == 0u) {                         /* a gate: the way itself, outlined; we go through it */
            t->x += 0.75f * (float)DX[d];
            t->y += 0.75f * (float)DY[d];
            t->cx = -(float)DY[d];
            t->cy = (float)DX[d];
        } else {                                     /* or by a wall */
            for (k = 0; k < 4u && !AT(x + DX[d], y + DY[d]); k++)
                d = (d + 1u) & 3u;
            t->x += 0.33f * (float)DX[d];
            t->y += 0.33f * (float)DY[d];
            t->cx = -(float)DY[d];
            t->cy = (float)DX[d];
        }
        {   /* on a wall, a map: the way we have come, as far back as some room or other; the dot is where we were when it was drawn */
            int32_t m = 7 + (int32_t)((rnd() >> 9) % (NTROD - 7u)), x0 = 999, x1 = -999, y0 = 999, y1 = -999, e, big;
            t->n = 0u;
            for (e = 0; e < m; e++) {
                x0 = K.trod[e][0] < x0 ? K.trod[e][0] : x0;
                x1 = K.trod[e][0] > x1 ? K.trod[e][0] : x1;
                y0 = K.trod[e][1] < y0 ? K.trod[e][1] : y0;
                y1 = K.trod[e][1] > y1 ? K.trod[e][1] : y1;
            }
            big = x1 - x0 > y1 - y0 ? x1 - x0 : y1 - y0;
            big = big < 2 ? 2 : big;
            for (e = 0; e < m && t->n < NCORNER; e++) {
                if (e && e < m - 1 && K.trod[e - 1][0] - K.trod[e][0] == K.trod[e][0] - K.trod[e + 1][0] && K.trod[e - 1][1] - K.trod[e][1] == K.trod[e][1] - K.trod[e + 1][1])
                    continue;                        /* (straight on: no corner) */
                t->at[t->n][0] = (int8_t)(((K.trod[e][0] * 2 - x0 - x1) * 60) / big);
                t->at[t->n++][1] = (int8_t)(((K.trod[e][1] * 2 - y0 - y1) * 60) / big);
            }
            shelled(t);
        }
        t->hue = K.hue + (float)i * (1.0f / 6.0f) + 0.05f * both();
        t->ph = unit();
        t->lit = 0.0f;
        t->on = 1u;
        return;
    }
}
static void bake(void)                               /* what the walls and the floor are made of, and the smoke; new with each shell */
{
    uint8_t *s = M.maze.smoke;
    uint32_t i, j, o;
    /* smoke first: noise in four sizes, that joins up with itself */
    for (i = 0; i < 64u; i++)
        for (j = 0; j < 64u; j++) {
            float v = 0.0f, a = 0.5f;
            for (o = 8u; o <= 64u; o <<= 1, a *= 0.55f) {
                float x = (float)j * (float)o / 64.0f, y = (float)i * (float)o / 64.0f, fx, fy, g[4];
                uint32_t ix = (uint32_t)(int32_t)x, iy = (uint32_t)(int32_t)y, k;
                fx = smooth_(x - (float)ix);
                fy = smooth_(y - (float)iy);
                for (k = 0; k < 4u; k++) {
                    uint32_t h = (((ix + (k & 1u)) % o) * 374761393u + ((iy + (k >> 1)) % o) * 668265263u + o * 1442695040u) ^ K.own;
                    h = (h ^ (h >> 13)) * 1274126177u;
                    g[k] = (float)((h ^ (h >> 16)) & 255u) * (1.0f / 255.0f);
                }
                v += a * (g[0] + (g[1] - g[0]) * fx + (g[2] - g[0] + (g[0] - g[1] - g[2] + g[3]) * fx) * fy);
            }
            s[i * 64u + j] = (uint8_t)(int32_t)fm_clampf(v * 1.12f * 255.0f - 24.0f, 0.0f, 255.0f);
        }
}
/* What makes it a building: doorways between some of the rooms, and strip lights let into the ceiling, one to a room, in stretches: here they
 * are on, there they never are. What light they give is worked out once */
static void fittings(void)
{
    static const float TINT[5][3] = {{1.0f, 0.88f, 0.48f}, {0.84f, 1.0f, 0.66f}, {0.74f, 0.92f, 1.0f}, {1.0f, 0.78f, 0.70f}, {0.98f, 0.92f, 0.76f}};
    uint32_t i, j, k, n = (rnd() >> 9) % 7u;
    int32_t x, y;
    n = n > 4u ? 0u : n;                             /* (the yellow of old lights and old wallpaper, oftener than not) */
    for (k = 0; k < 3u; k++)
        F.strip[k] = K.tint[k] = TINT[n][k];
    for (i = 0; i < MZ * MZ; i++) {
        x = (int32_t)(i % MZ);
        y = (int32_t)(i / MZ);
        M.maze.pale[i] = 0u;
        /* a doorway: a way between two rooms with a wall to each side of it */
        M.maze.sill[i] = 0u;
        if (!AT(x, y) && ((x ^ y) & 1) && (rnd() >> 9) % 5u < 3u)
            M.maze.sill[i] = AT(x - 1, y) && AT(x + 1, y) ? 1u : AT(x, y - 1) && AT(x, y + 1) ? 2u : 0u;          /* (1: gone through along y) */
    }
    for (j = 0; j < MZ / 2; j++)
        for (i = 0; i < MZ / 2; i++) {
            float here = noise(M.maze.smoke, (float)i * 4.0f, (float)j * 4.0f);
            uint32_t on = here > 0.33f && (rnd() >> 9) % 7u ? 150u + ((rnd() >> 9) % 106u) : 0u;
            M.maze.panel[j * (MZ / 2) + i] = (uint8_t)on;
            if (!on)
                continue;
            for (y = -2; y <= 2; y++)                /* (as far as two blocks off, if nothing is in the way) */
                for (x = -2; x <= 2; x++) {
                    int32_t ax = (int32_t)i * 2 + 1 + x, ay = (int32_t)j * 2 + 1 + y, mx = (int32_t)i * 2 + 1 + x / 2, my = (int32_t)j * 2 + 1 + y / 2;
                    uint8_t *q = &M.maze.pale[((uint32_t)ay & (MZ - 1u)) * MZ + ((uint32_t)ax & (MZ - 1u))];
                    float v;
                    if (AT(ax, ay) || AT(mx, my))
                        continue;
                    v = (float)*q + (float)on / (1.0f + 0.75f * (float)(x * x + y * y));
                    *q = (uint8_t)(int32_t)fm_minf(v, 255.0f);
                }
        }
}
static int over(int32_t x, int32_t y, float z);
#include "house.h"
/* the next few turnings are settled before we get to them: at the far end of the plan, where the way divides, it goes to the side the last
 * notes were on, and as a moth would towards what light there is */
static COLD_FN void plan_on(void)
{
    int32_t x = K.bx, y = K.by, d = K.dout, i, n = 0, way[3], best = 0;
    float hi = -9.0f;
    for (i = 0; i < NPLAN; i++) {
        x += DX[d];
        y += DY[d];
        if (i < NPLAN - 1)
            d = K.plan[i];
    }
    era_on(x, y, d);
    if ((!(x & 1) || !(y & 1)) && !AT(x + DX[d], y + DY[d])) {        /* (turns only in rooms, so that its maps have square corners) */
        K.plan[NPLAN - 1] = d;
        return;
    }
    if (F.ring) {                                    /* (the owner's: "you keep turning right and the rooms keep changing". Every second room, right; if there is no way there is one now) */
        const int32_t w = (d + (F.leg++ & 1u ? 1 : 0)) & 3;
        F.ring--;
        AT(x + DX[w], y + DY[w]) = 0u;
        M.maze.sill[((uint32_t)y & (MZ - 1u)) * MZ + ((uint32_t)x & (MZ - 1u))] = 0u;
        {
            uint8_t *q = &M.maze.sill[((uint32_t)(y + DY[w]) & (MZ - 1u)) * MZ + ((uint32_t)(x + DX[w]) & (MZ - 1u))];
            *q = !*q && (rnd() >> 9) % 5u < 3u ? (w & 1 ? (AT(x + DX[w] - 1, y + DY[w]) && AT(x + DX[w] + 1, y + DY[w]) ? 1u : 0u) : (AT(x + DX[w], y - 1) && AT(x + DX[w], y + 1) ? 2u : 0u)) : 0u;
        }
        K.plan[NPLAN - 1] = w;
        return;
    }
    for (i = -1; i <= 1; i++)
        if (!AT(x + DX[(d + i) & 3], y + DY[(d + i) & 3]))
            way[n++] = i;
    if (!n) {
        K.plan[NPLAN - 1] = (d + 2) & 3;             /* nowhere on: round, and back */
        return;
    }
    for (i = 0; i < n; i++) {
        uint32_t k, e = (uint32_t)(d + way[i]) & 3u, at = ((uint32_t)(y + 2 * DY[e]) & (MZ - 1u)) * MZ + ((uint32_t)(x + 2 * DX[e]) & (MZ - 1u));
        float good = (float)way[i] * K.pan * 1.3f + unit() - (way[i] == 0 ? -0.15f : 0.0f);
        for (k = 0; k < 3u; k++)
            good += (float)M.maze.round[at][k] * (1.0f / 200.0f);
        if (good > hi) { hi = good; best = i; }
    }
    K.plan[NPLAN - 1] = (d + way[best]) & 3;
}
/* where we have been: room by room, the newest first */
static void trod(void)
{
    uint32_t i;
    K.gx += DX[K.din];
    K.gy += DY[K.din];
    if (!(K.bx & 1) || !(K.by & 1))
        return;
    for (i = NTROD - 1u; i; i--) {
        K.trod[i][0] = K.trod[i - 1u][0];
        K.trod[i][1] = K.trod[i - 1u][1];
    }
    K.trod[0][0] = (int16_t)K.gx;
    K.trod[0][1] = (int16_t)K.gy;
}
static void walk(float by);
static COLD_FN void maze_born(void)
{
    uint32_t i, j, k, d, left = (MZ / 2) * (MZ / 2) - 1;
    int32_t x = 1, y = 1;
    mark_t q;
    /* grown like a root: on until it can't, then back along itself to where it can (a block remembers the way it was come into: 8 + d) */
    for (i = 0; i < MZ * MZ; i++)
        M.maze.map[i] = 1u;
    AT(x, y) = 16u;
    while (left) {
        d = (rnd() >> 9) & 3u;
        for (k = 0; k < 4u && AT(x + 2 * DX[d], y + 2 * DY[d]) != 1u; k++)
            d = (d + 1u) & 3u;
        if (k < 4u) {
            AT(x + DX[d], y + DY[d]) = 0u;
            x = (x + 2 * DX[d]) & (MZ - 1);
            y = (y + 2 * DY[d]) & (MZ - 1);
            AT(x, y) = (uint8_t)(8u + d);
            left--;
        } else {
            d = AT(x, y) & 3u;
            x = (x - 2 * DX[d]) & (MZ - 1);
            y = (y - 2 * DY[d]) & (MZ - 1);
        }
    }
    for (i = 0; i < 34u; i++) {                      /* and ways through, so that there is more than one way anywhere */
        x = (int32_t)((rnd() >> 9) % (MZ / 2u)) * 2 + 1;
        y = (int32_t)((rnd() >> 9) % (MZ / 2u)) * 2 + 1;
        d = (rnd() >> 9) & 3u;
        AT(x + DX[d], y + DY[d]) = 0u;
    }
    for (k = 0; k < 15u; k++) {                      /* halls: the walls gone but for the pillars; some with not even those */
        int32_t w = 3 + 2 * (int32_t)((rnd() >> 9) % 3u), h = 3 + 2 * (int32_t)((rnd() >> 9) % 3u);
        uint32_t bare = (rnd() >> 9) % 3u == 0u;
        x = (int32_t)((rnd() >> 9) % (MZ / 2u)) * 2 + 1;
        y = (int32_t)((rnd() >> 9) % (MZ / 2u)) * 2 + 1;
        for (i = 0; (int32_t)i < h; i++)
            for (j = 0; (int32_t)j < w; j++)
                if ((i & 1u) + (j & 1u) < 2u || bare)
                    AT(x + (int32_t)j, y + (int32_t)i) = 0u;
    }
    for (i = 0; i < MZ * MZ; i++)
        M.maze.map[i] = M.maze.map[i] == 1u;
    bake();
    fittings();
    era_born();
    K.bx = K.by = 1;
    for (d = 0; d < 3u && AT(1 + DX[d], 1 + DY[d]); d++)
        ;
    K.din = K.dout = (int32_t)d;
    K.gx = K.gy = 0;
    K.pan = 0.0f;
    for (i = 0; i < NTROD; i++)
        K.trod[i][0] = K.trod[i][1] = 0;
    for (i = 0; i < MZ * MZ; i++)
        M.maze.round[i][0] = M.maze.round[i][1] = M.maze.round[i][2] = 0u;
    x = K.bx;
    y = K.by;
    for (j = 0; j < NPLAN; j++) {                    /* the plan, to begin with: anywhere that is open */
        x += DX[d];
        y += DY[d];
        for (k = 0; k < 3u && AT(x + DX[(d + k + 3u) & 3u], y + DY[(d + k + 3u) & 3u]); k++)
            ;
        d = (d + (k < 3u ? k + 3u : 2u)) & 3u;
        K.plan[j] = (int32_t)d;
    }
    for (i = 0; i < 56u; i++) {                      /* (and we have come some way already, before it is ever seen) */
        K.bx = (K.bx + DX[K.dout]) & (MZ - 1);
        K.by = (K.by + DY[K.dout]) & (MZ - 1);
        K.din = K.dout;
        trod();
        K.dout = K.plan[0];
        for (j = 0; j + 1u < NPLAN; j++)
            K.plan[j] = K.plan[j + 1u];
        plan_on();
    }
    M.maze.flat[375] = 0u;
    K.along = 0.0f;
    K.blur = 1.0f;
    K.head = K.tilt = 0.25f * (float)K.din;
    K.mx = (float)K.bx + 0.5f - 0.5f * (float)DX[K.din];
    K.my = (float)K.by + 0.5f - 0.5f * (float)DY[K.din];
    K.drag = K.wash = 0.0f;
    K.hue = unit();
    K.since = 0.0f;
    K.calm = 6.0f;                                   /* (not as soon as we are there) */
    K.who = -span_(5.0f, 14.0f);
    K.there = 0u;
    for (i = 0; i < NODD; i++)
        M.maze.odd[i].on = 0u;
    for (i = 0; i < NPLACE; i++)
        M.maze.lamp[i].on = 0u;
    for (i = 0; i < NPLACE; i++)
        lamp_put(i, 1.5f, 5.0f + 0.7f * (float)i);
    while (snail_mark(&q))
        ;
    if (F.hold && F.phase != F_LIVE)                 /* what we come out of hangs on a wall, and we stand before it */
        for (i = 0; i < 240u; i++) {
            const int32_t d_ = K.din, x1 = K.bx + DX[d_], y1 = K.by + DY[d_], t_ = K.plan[0];
            if (K.dout == d_ && t_ != d_ && AT(x1 + DX[d_], y1 + DY[d_]) && !AT(x1, y1) && !M.maze.sill[((uint32_t)y1 & (MZ - 1u)) * MZ + ((uint32_t)x1 & (MZ - 1u))] && !M.maze.sill[((uint32_t)K.by & (MZ - 1u)) * MZ + ((uint32_t)K.bx & (MZ - 1u))]) {
                F.pic = 1;
                F.pic_x = x1 & (MZ - 1);
                F.pic_y = y1 & (MZ - 1);
                F.pic_d = d_;
                F.pic_lit = 1.0f;
                K.along = 0.55f;
                for (j = 0; j < NPLACE; j++)         /* (no light on that wall, or right by it) */
                    if (M.maze.lamp[j].on && fm_fabsf(round_(M.maze.lamp[j].x - (float)x1 - 0.5f)) + fm_fabsf(round_(M.maze.lamp[j].y - (float)y1 - 0.5f)) < 1.3f)
                        M.maze.lamp[j].on = 0u;
                walk(0.0f);
                K.tilt = K.head;
                break;
            }
            K.along = 0.99f;
            walk(0.02f);
        }
}
/* one step of the walk: in at the middle of one side of a block, out at the middle of another, round in a curve if it turns */
static void walk(float by)
{
    float in = 0.25f * (float)K.din, x, y, s;
    K.along += by * (K.dout == K.din ? 1.0f : K.dout == ((K.din + 2) & 3) ? 0.42f : 1.0f + 3.2f * K.along * (1.0f - K.along));          /* (round a corner twice as fast as along: quickest in the middle of it, so that it neither jerks into it nor out. The owner's, of both houses: "can we get the corner turning to be faster") */
    if (K.along >= 1.0f) {
        int32_t i;
        K.along -= 1.0f;
        K.bx = (K.bx + DX[K.dout]) & (MZ - 1);
        K.by = (K.by + DY[K.dout]) & (MZ - 1);
        K.din = K.dout;
        trod();
        K.dout = K.plan[0];
        for (i = 0; i < NPLAN - 1; i++)
            K.plan[i] = K.plan[i + 1];
        plan_on();
        in = 0.25f * (float)K.din;
    }
    s = K.along;
    x = (float)K.bx + 0.5f - 0.5f * (float)DX[K.din];
    y = (float)K.by + 0.5f - 0.5f * (float)DY[K.din];
    if (K.dout == K.din) {
        K.mx = x + (float)DX[K.din] * s;
        K.my = y + (float)DY[K.din] * s;
    } else if (K.dout == ((K.din + 2) & 3)) {        /* as far as the middle, and round, and out again */
        float f = 0.5f * smooth_(s < 0.3f ? s / 0.3f : s > 0.7f ? (1.0f - s) / 0.3f : 1.0f);
        K.mx = x + (float)DX[K.din] * f;
        K.my = y + (float)DY[K.din] * f;
        in += 0.5f * smooth_(fm_clampf((s - 0.22f) * 1.79f, 0.0f, 1.0f));
    } else {                                         /* a quarter of a circle about the corner */
        float a = 0.25f * s, turn = K.dout == ((K.din + 1) & 3) ? 1.0f : -1.0f, cx = x + 0.5f * (float)DX[K.dout], cy = y + 0.5f * (float)DY[K.dout], b = 0.25f * (float)K.dout + 0.5f + turn * a;
        K.mx = cx + 0.5f * cosine(b);
        K.my = cy + 0.5f * sine(b);
        in += turn * a;
    }
    K.head = in;                                     /* (the way the feet point; the eyes follow) */
}
static float reach(float x, float y, float rx, float ry, int32_t *side, float *u, uint32_t *which)      /* how far to the first wall that way */
{
    int32_t ix = (int32_t)x, iy = (int32_t)y, sx = rx < 0.0f ? -1 : 1, sy = ry < 0.0f ? -1 : 1, n;
    float ax = fm_fabsf(rx) < 1e-5f ? 1e5f : fm_fabsf(1.0f / rx), ay = fm_fabsf(ry) < 1e-5f ? 1e5f : fm_fabsf(1.0f / ry), d = 0.0f,
          tx = (rx < 0.0f ? x - (float)ix : (float)ix + 1.0f - x) * ax, ty = (ry < 0.0f ? y - (float)iy : (float)iy + 1.0f - y) * ay;
    *side = 0;
    K.ndoor = 0;
    {   /* the doorway we are just going through: only from the next block on was it looked for, and as one came to it what is over it was gone all at once */
        const uint32_t s_ = M.maze.sill[((uint32_t)iy & (MZ - 1u)) * MZ + ((uint32_t)ix & (MZ - 1u))];
        if (s_) {
            const float r_ = s_ == 1u ? ry : rx, a = ((s_ == 1u ? (float)iy - y : (float)ix - x) + 0.5f) / (fm_fabsf(r_) < 1e-4f ? 1e-4f : r_), b = 0.13f * (s_ == 1u ? ay : ax);
            if (a + b > 0.05f && a < fm_minf(tx, ty)) {
                K.dr[0][0] = fm_maxf(a - b, 0.05f);
                K.dr[0][1] = a + b;
                K.ndoor = 1u;
            }
        }
    }
    for (n = 0; n < 24; n++) {
        if (tx < ty) { d = tx; tx += ax; ix += sx; *side = 0; }
        else { d = ty; ty += ay; iy += sy; *side = 1; }
        if (AT(ix, iy))
            break;
        if (K.ndoor < 2u && M.maze.sill[((uint32_t)iy & (MZ - 1u)) * MZ + ((uint32_t)ix & (MZ - 1u))]) {
            int along_y = M.maze.sill[((uint32_t)iy & (MZ - 1u)) * MZ + ((uint32_t)ix & (MZ - 1u))] == 1u;          /* (a wall a hand thick, across the middle of the block) */
            float a = along_y ? ((float)iy + 0.5f - y) / (fm_fabsf(ry) < 1e-4f ? 1e-4f : ry) : ((float)ix + 0.5f - x) / (fm_fabsf(rx) < 1e-4f ? 1e-4f : rx), b = 0.13f * (along_y ? ay : ax);
            if (a + b > 0.05f && a < 30.0f) {
                K.dr[K.ndoor][0] = fm_maxf(a - b, 0.05f);
                K.dr[K.ndoor++][1] = a + b;
            }
        }
    }
    *u = *side ? x + d * rx : y + d * ry;
    *u -= fm_floorf(*u);
    if (*side ? sy > 0 : sx < 0)
        *u = 1.0f - *u;
    *which = ((uint32_t)((ix & (MZ - 1)) * 73 + (iy & (MZ - 1)) * 151 + (*side ? 2 : 0) + (*side ? sy : sx)) * 2654435761u) >> 24;       /* (which wall it is) */
    return d;
}
static int open_to(const lamp_t *l, float dx, float dy)        /* does its light get there? from the lamp, dx, dy away. (What it ends on may be a wall) */
{
    float x = l->x, y = l->y, ax = fm_fabsf(dx) < 1e-5f ? 1e5f : fm_fabsf(1.0f / dx), ay = fm_fabsf(dy) < 1e-5f ? 1e5f : fm_fabsf(1.0f / dy), tx, ty;
    int32_t ix = (int32_t)x, iy = (int32_t)y, sx = dx < 0.0f ? -1 : 1, sy = dy < 0.0f ? -1 : 1, n;
    tx = (dx < 0.0f ? x - (float)ix : (float)ix + 1.0f - x) * ax;
    ty = (dy < 0.0f ? y - (float)iy : (float)iy + 1.0f - y) * ay;
    for (n = 0; n < 16; n++) {
        if (tx < ty) { if (tx >= 0.985f) return 1; tx += ax; ix += sx; }
        else { if (ty >= 0.985f) return 1; ty += ay; iy += sy; }
        if (AT(ix, iy))
            return 0;
    }
    return 0;
}
/* Things that aren't supposed to be there. Made of a few boxes, put down in a room some way ahead, and gone when it is left behind */
static void odd_put(uint32_t i)
{
    odd_t *t = &M.maze.odd[i];
    uint32_t n, k, d, a, b;
    int32_t x = K.bx, y = K.by, far = 5 + (int32_t)((rnd() >> 9) % 7u);
    int8_t (*o)[7] = t->box;
    t->on = 0u;
    d = (uint32_t)K.dout;
    for (n = 0; n < 24u && (far > 0 || !(x & 1) || !(y & 1)); far--, n++) {          /* (down the way we are going to go, as far as that is settled) */
        x = (x + DX[d]) & (MZ - 1);
        y = (y + DY[d]) & (MZ - 1);
        if (n < NPLAN)
            d = (uint32_t)K.plan[n];
        else {
            for (k = 0; k < 4u && AT(x + DX[d], y + DY[d]); k++)
                d = (d + 1u) & 3u;
        }
    }
    if (!(x & 1) || !(y & 1))
        return;
    for (k = 0; k < NODD; k++)
        if (k != i && M.maze.odd[k].on && fm_fabsf(round_(M.maze.odd[k].x - (float)x - 0.5f)) + fm_fabsf(round_(M.maze.odd[k].y - (float)y - 0.5f)) < 3.0f)
            return;
    a = (rnd() >> 9) & 1u;                           /* which corner of the room */
    b = (rnd() >> 9) & 1u;
    t->kind = (uint8_t)((rnd() >> 9) % 8u);
    if ((rnd() >> 9) % 9u ? OLD(x, y) : !OLD(x, y))           /* (one in nine is in the wrong house) */
        t->kind = (uint8_t)(8u + t->kind);
    t->x = (float)x + (a ? 0.79f : 0.21f);
    t->y = (float)y + (b ? 0.79f : 0.21f);
    t->hue = unit();
    t->lit = 0.0f;
    t->glow = 0u;
    t->n = 0u;
    t->turn = (uint8_t)(a | b << 1);
#define BOX(ax, ay, bx, by, h0, h1, of) do { int8_t *q = o[t->n++]; q[0] = (int8_t)(ax); q[1] = (int8_t)(ay); q[2] = (int8_t)(bx); q[3] = (int8_t)(by); q[4] = (int8_t)(h0); q[5] = (int8_t)(h1); q[6] = (int8_t)(of); } while (0)
    if (t->kind == 9u || t->kind == 14u) {           /* (what hangs on a wall needs one) */
        if (!AT(x + (a ? 1 : -1), y))
            t->kind = 8u;
    }
    if (t->kind >= 8u) {                             /* the old house's (round.h): here only what is a box: what they stand on, and a clock's case */
        if (t->kind == 8u || t->kind == 13u || t->kind == 11u)
            BOX(-15, -15, 15, 15, -50, -47, 1);
        else if (t->kind == 10u) {
            BOX(-12, -10, 12, 10, -48, -30, 0);
            BOX(-8, -7, 8, 7, -30, 8, 0);
            BOX(-12, -9, 12, 9, 8, 30, 0);
        } else if (t->kind == 15u) {
            BOX(-19, -19, 19, 19, -50, -31, 0);
            BOX(-20, -20, 20, 20, -31, -28, 1);
        }
    } else if (t->kind < 2u || t->kind == 5u) {      /* a chair, facing the corner; or standing on the ceiling; or three, one on another */
        int32_t up_, m = t->kind == 5u ? 3 : 1, j, s = b ? -1 : 1;
        for (j = 0; j < m; j++) {
            up_ = -50 + j * 17;
            if (t->kind == 1u) {
                BOX(-12, -12, 12, 12, 30, 33, 0);
                BOX(-12, s > 0 ? 9 : -12, 12, s > 0 ? 12 : -9, 10, 30, 0);
                BOX(-12, -12, -9, 12, 33, 50, 1);
                BOX(9, -12, 12, 12, 33, 50, 1);
            } else {
                BOX(-12, -12, 12, 12, up_ + 16, up_ + 19, 0);
                BOX(-12, s > 0 ? 9 : -12, 12, s > 0 ? 12 : -9, up_ + 19, up_ + 38, 0);
                if (!j) {
                    BOX(-12, -12, -9, 12, up_, up_ + 16, 1);
                    BOX(9, -12, 12, 12, up_, up_ + 16, 1);
                }
            }
        }
    } else if (t->kind == 2u) {                      /* a door, shut, in its frame, in the middle of nothing */
        BOX(-24, -3, -19, 3, -50, 33, 1);
        BOX(19, -3, 24, 3, -50, 33, 1);
        BOX(-24, -3, 24, 3, 28, 33, 1);
        BOX(-19, -1, 19, 1, -49, 28, 0);
        BOX(12, -3, 15, 3, -14, -11, 3);
    } else if (t->kind == 3u) {                      /* stairs, up into the ceiling */
        int32_t j, s = b ? -1 : 1;
        for (j = 0; j < 8; j++)
            BOX(-20, s > 0 ? -24 + j * 10 : 24 - j * 10 - 10, 20, s > 0 ? -24 + j * 10 + 10 : 24 - j * 10, j < 3 ? -50 : -50 + j * 12, -38 + j * 12 > 50 ? 50 : -38 + j * 12, 0);
    } else if (t->kind == 4u) {                      /* a small table with a telephone on it */
        BOX(-14, -14, 14, 14, -24, -21, 0);
        BOX(-3, -3, 3, 3, -50, -24, 1);
        BOX(-10, -10, 10, 10, -50, -48, 1);
        BOX(-6, -5, 6, 5, -21, -17, 2);
        BOX(-8, -2, 8, 2, -17, -14, 2);
    } else if (t->kind == 6u) {                      /* a television, on the floor, left on */
        BOX(-15, -11, 15, 11, -50, -28, 2);
        BOX(-12, -12, 12, 12, -47, -31, 4);
        BOX(-1, -1, 1, 1, -28, -15, 1);
        t->glow = 1u;
    } else {                                         /* a box, and nothing holding it up */
        BOX(-12, -12, 12, 12, -10, 12, 0);
        BOX(-13, -2, 13, 2, -11, 13, 3);
    }
#undef BOX
    /* now and then it is one we have passed before; every time it is not quite as it was */
    if (F.same_ok && F.met && (rnd() >> 9) % 4u == 0u) {
        const float x_ = t->x, y_ = t->y;
        *t = F.same;
        t->x = x_;
        t->y = y_;
        k = (rnd() >> 9) % (F.same.n ? F.same.n : 1u);
        if (F.met++ % 3u == 2u && F.same.n > 3u) {   /* a piece less */
            F.same.n--;
            for (n = 0; n < 7u; n++)
                F.same.box[k][n] = F.same.box[F.same.n][n];
        } else
            F.same.hue += 0.09f;
    } else if (!F.met || (rnd() >> 9) % 7u == 0u) {
        F.same = *t;
        F.same_ok = 1u;
        F.met = 1u;
    }
    t->on = 1u;
}
/* A picture on a wall, at the end of a stretch, where we turn: whatever we saw last ("you could see the triangle picture on the wall of the maze") */
static void picture_put(void)
{
    int32_t x = K.bx, y = K.by, d = K.dout, i;
    uint32_t k;
    for (i = 0; i < NPLAN - 1; i++) {
        x += DX[d];
        y += DY[d];
        if (K.plan[i] != d) {
            if (i >= 3 && AT(x + DX[d], y + DY[d])) {
                const float px_ = (float)x + 0.5f + 0.5f * (float)DX[d], py_ = (float)y + 0.5f + 0.5f * (float)DY[d];
                for (k = 0; k < NPLACE; k++)
                    if (M.maze.lamp[k].on && fm_fabsf(round_(M.maze.lamp[k].x - px_)) + fm_fabsf(round_(M.maze.lamp[k].y - py_)) < 0.8f)
                        return;
                F.pic = 1;
                F.pic_x = x & (MZ - 1);
                F.pic_y = y & (MZ - 1);
                F.pic_d = d;
                F.pic_lit = 0.0f;
                return;
            }
            d = K.plan[i];
        }
    }
}
static void picture_on(float dt)
{
    if (F.ring_t > 0.0f && (F.ring_t -= dt) <= 0.0f) {           /* and stretches where every way is right */
        F.ring = 14u + (rnd() >> 9) % 14u;
        F.leg = 1u;
        F.ring_t = span_(70.0f, 130.0f);
    }
    if (F.pic < 0) {
        F.pic_t -= dt;
        if (F.pic_t <= 0.0f && still.ok && !MAZY(still.world) && F.phase == F_LIVE)
            picture_put();
        return;
    }
    {
        const float dx = round_((float)F.pic_x + 0.5f - K.mx), dy = round_((float)F.pic_y + 0.5f - K.my), r = dx * dx + dy * dy;
        ease(&F.pic_lit, still.ok ? 1.0f : 0.0f, dt * 0.7f);
        if (r > 60.0f || (r > 6.0f && K.din != F.pic_d && dx * (float)DX[K.din] + dy * (float)DY[K.din] < 0.0f) || (!still.ok && F.pic_lit < 0.03f)) {
            F.pic = -1;
            F.pic_t = span_(18.0f, 45.0f);
        }
    }
}
#define PIC 0.29f                                    /* half as wide as it is; so much of a block */
/* where in it this column of wall is: 0 not at all */
static uint8_t picture_at(float px, float py, int32_t side)
{
    float off, u;
    if (F.pic < 0 || side != (F.pic_d & 1))
        return 0u;
    off = side ? round_(py - (float)F.pic_y - 0.5f - 0.5f * (float)DY[F.pic_d]) : round_(px - (float)F.pic_x - 0.5f - 0.5f * (float)DX[F.pic_d]);
    u = -round_(px - (float)F.pic_x - 0.5f) * (float)DY[F.pic_d] + round_(py - (float)F.pic_y - 0.5f) * (float)DX[F.pic_d];
    if (fm_fabsf(off) > 0.05f || fm_fabsf(u) >= PIC)
        return 0u;
    return (uint8_t)(1 + (int32_t)((u + PIC) * (253.0f / (2.0f * PIC))));
}
static void picture_band(uint16_t *px, int32_t y0, int32_t rows)     /* (its colours the right way round still) */
{
    int32_t x, y;
    if (F.pic < 0)
        return;
    for (x = 0; x < W; x++) {
        float s, top, u, l;
        int32_t a, b;
        uint32_t k;
        if (!F.pu[x])
            continue;
        s = K.foc / M.maze.z[x];
        top = 119.5f - (0.05f + PIC) * s;
        a = clamp_((int32_t)top, y0, y0 + rows);
        b = clamp_((int32_t)(top + 2.0f * PIC * s), y0, y0 + rows);
        u = (float)(F.pu[x] - 1u) * (1.0f / 253.0f);
        l = F.pic_lit * fm_clampf(1.15f * fm_expf(-0.17f * M.maze.z[x]), 0.0f, 1.0f);
        for (y = a; y < b; y++) {
            const float v = ((float)y + 0.5f - top) / (2.0f * PIC * s), in = fm_minf(fm_minf(u, 1.0f - u), fm_minf(v, 1.0f - v));
            uint32_t c, m;
            uint16_t *p = &px[(y - y0) * W + x];
            if (v < 0.0f)
                continue;
            for (k = 0; k < M.maze.col[x].doors; k++)
                if (119 - y >= M.maze.col[x].door[k].under && 119 - y < M.maze.col[x].door[k].high)
                    break;
            if (k < M.maze.col[x].doors)
                continue;
            c = in < 0.045f ? 0u : still_dot(&still, (u - 0.045f) * (1.0f / 0.91f), (v - 0.045f) * (1.0f / 0.91f));       /* (in a black frame) */
            m = (uint32_t)(int32_t)(32.0f * l * fm_minf(1.0f, in * 90.0f));
            c = mix565(0u, c, (uint32_t)(int32_t)(32.0f * fm_minf(1.0f, 0.30f + 0.75f * l)));
            *p = (uint16_t)mix565(*p, c, m);
        }
    }
}
/* what falls on a place: from each lamp that can see it, how far off it is squared (across the floor only), or -1 */
static void seen_from(float x, float y, float *d2)
{
    uint32_t i;
    for (i = 0; i < NPLACE; i++) {
        const lamp_t *l = &M.maze.lamp[i];
        float dx, dy, q;
        d2[i] = -1.0f;
        if (l->lit < 0.004f)
            continue;
        dx = round_(x - l->x);
        dy = round_(y - l->y);
        q = dx * dx + dy * dy;
        if (q < 34.0f && open_to(l, dx, dy))
            d2[i] = q;
    }
}
static uint8_t todo[3][130];                         /* (blocks still to be looked at: for the two below, one after the other) */
/* which lamps are near, the way one would have to walk */
static void ways(void)
{
    uint8_t *qx = todo[0], *qy = todo[1], *far_ = todo[2];
    uint32_t head = 0, tail = 1, k;
    qx[0] = (uint8_t)((uint32_t)(int32_t)K.mx & (MZ - 1u));
    qy[0] = (uint8_t)((uint32_t)(int32_t)K.my & (MZ - 1u));
    far_[0] = 0u;
    AT(qx[0], qy[0]) |= 2u;
    while (head < tail) {
        uint32_t x = qx[head], y = qy[head], f = far_[head++];
        if (f < 9u)
            for (k = 0; k < 4u && tail < 130u; k++)
                if (!AT((int32_t)x + DX[k], (int32_t)y + DY[k])) {
                    qx[tail] = (uint8_t)((x + (uint32_t)DX[k]) & (MZ - 1u));
                    qy[tail] = (uint8_t)((y + (uint32_t)DY[k]) & (MZ - 1u));
                    AT(qx[tail], qy[tail]) |= 2u;
                    far_[tail++] = (uint8_t)(f + 1u);
                }
    }
    for (k = 0; k < NPLACE; k++)
        M.maze.lamp[k].near_ = AT((int32_t)M.maze.lamp[k].x, (int32_t)M.maze.lamp[k].y) >> 1;
    for (k = 0; k < MZ * MZ; k++)
        M.maze.map[k] &= 1u;
}
/* and what comes round the corners: from block to block, less with each; so a colour is seen before what throws it */
static void bounce(float col[][3])
{
    uint8_t *qx = todo[0], *qy = todo[1], *far_ = todo[2];
    uint32_t i, k, n;
    for (i = 0; i < MZ * MZ; i++)
        M.maze.round[i][0] = M.maze.round[i][1] = M.maze.round[i][2] = 0u;
    for (i = 0; i < NPLACE; i++) {
        const lamp_t *l = &M.maze.lamp[i];
        uint32_t head = 0, tail = 1;
        if (!l->on || l->lit < 0.004f)
            continue;
        for (k = 0; k < MZ * MZ; k++)
            M.maze.map[k] &= 1u;
        qx[0] = (uint8_t)((uint32_t)(int32_t)l->x & (MZ - 1u));
        qy[0] = (uint8_t)((uint32_t)(int32_t)l->y & (MZ - 1u));
        far_[0] = 0u;
        AT(qx[0], qy[0]) |= 2u;
        while (head < tail) {
            uint32_t x = qx[head], y = qy[head], f = far_[head], at = y * MZ + x;
            float g = 255.0f / (1.0f + 0.07f * (float)(f * f)) - 31.0f, was = (float)M.maze.round[at][0] + (float)M.maze.round[at][1] + (float)M.maze.round[at][2], is = g * (col[i][0] + col[i][1] + col[i][2]);
            head++;
            is = is > 0.0f ? is * is / (is + was + 1.0f) / is : 0.0f;                /* (where two colours meet the stronger has it: neon doesn't make pastels) */
            was = 1.0f - is;
            for (n = 0; n < 3u; n++)
                M.maze.round[at][n] = (uint8_t)(int32_t)fm_clampf((float)M.maze.round[at][n] * (was > 0.5f ? 1.0f : was * 2.0f) + g * col[i][n] * (is > 0.5f ? 1.0f : is * 2.0f), 0.0f, 255.0f);
            if (f < 10u)
                for (k = 0; k < 4u && tail < 110u; k++)
                    if (!AT((int32_t)x + DX[k], (int32_t)y + DY[k])) {
                        qx[tail] = (uint8_t)((x + (uint32_t)DX[k]) & (MZ - 1u));
                        qy[tail] = (uint8_t)((y + (uint32_t)DY[k]) & (MZ - 1u));
                        AT(qx[tail], qy[tail]) |= 2u;
                        far_[tail++] = (uint8_t)(f + 1u);
                    }
        }
    }
    for (k = 0; k < MZ * MZ; k++)
        M.maze.map[k] &= 1u;
}
static void bounced(float x, float y, float *rgb)   /* between the blocks, the open ones only. Three of the neon's, and the strip lights' */
{
    int32_t ix = (int32_t)fm_floorf(x - 0.5f), iy = (int32_t)fm_floorf(y - 0.5f), k;
    float fx = x - 0.5f - (float)ix, fy = y - 0.5f - (float)iy, all = 0.02f;
    rgb[0] = rgb[1] = rgb[2] = rgb[3] = 0.0f;
    for (k = 0; k < 4; k++) {
        int32_t ax = ix + (k & 1), ay = iy + (k >> 1);
        float w = (k & 1 ? fx : 1.0f - fx) * (k >> 1 ? fy : 1.0f - fy);
        const uint8_t *q = M.maze.round[((uint32_t)ay & (MZ - 1u)) * MZ + ((uint32_t)ax & (MZ - 1u))];
        if (AT(ax, ay))
            continue;
        all += w;
        rgb[0] += w * (float)q[0];
        rgb[1] += w * (float)q[1];
        rgb[2] += w * (float)q[2];
        rgb[3] += w * (float)M.maze.pale[((uint32_t)ay & (MZ - 1u)) * MZ + ((uint32_t)ax & (MZ - 1u))];
    }
    all = 1.0f / all;
    rgb[3] *= all;
    rgb[0] *= all;
    rgb[1] *= all;
    rgb[2] *= all;
}
static int32_t most16(const int16_t *c) { return c[0] > c[1] ? c[0] > c[2] ? c[0] : c[2] : c[1] > c[2] ? c[1] : c[2]; }
static int16_t cap_(float v) { return (int16_t)(int32_t)(v < 0.0f ? 0.0f : v > 6000.0f ? 6000.0f : v); }
/* a stroke of light (or of nothing: the one who stands there), a dot of it, soft at the edge, where nothing nearer is in the way.
 * fb: which lamp + 1 in the top three bits (7: nobody's), then 1 if it is only its image in the wet, then how strong, 0..15 */
static int over(int32_t x, int32_t y, float z)       /* is the wall over a doorway in front of it? */
{
    const col_t *o = &M.maze.col[x];
    uint32_t k;
    int32_t up_ = 119 - y;
    if (y < 120)
        for (k = 0; k < o->doors; k++)
            if (o->at[k] < z && up_ >= o->door[k].under && up_ < o->door[k].high)
                return 1;
    return 0;
}
static OWN_FN void glow_dot(float cx, float cy, float r, float z, float strong, uint32_t id, uint32_t image)
{
    int32_t x0 = (int32_t)(cx - r), y0 = (int32_t)(cy - r), x1 = (int32_t)(cx + r) + 1, y1 = (int32_t)(cy + r) + 1, x, y;
    float k = 1.0f / (r * r + 0.01f);
    if (cx < -30.0f || cy < -30.0f || cx > WF + 30.0f || cy > WF + 30.0f)
        return;
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > W - 1 ? W - 1 : x1;
    y1 = y1 > W - 1 ? W - 1 : y1;
    for (x = x0; x <= x1; x++) {
        float dx = (float)x + 0.5f - cx;
        if (M.maze.z[x] < z)
            continue;
        for (y = image && y0 < M.maze.bot[x] ? M.maze.bot[x] : y0; y <= y1; y++) {
            float dy = (float)y + 0.5f - cy, e = 1.0f - (dx * dx + dy * dy) * k;
            if (e > 0.0f) {
                uint8_t *p = fb + y * W + x;
                uint32_t t = (uint32_t)(int32_t)(15.9f * strong * (e > 0.5f ? 1.0f : 2.0f * e));
                if (M.maze.col[x].doors && over(x, y, z))
                    continue;
                if (t > (*p & 15u) || (id == 7u && t && *p >> 5 != 7u))
                    *p = (uint8_t)(t | id << 5 | image << 4);
            }
        }
    }
}
/* a soft dark, laid over what dark is there already: no edge to it anywhere. (Over neon only where it is thick) */
static void smudge(float cx, float cy, float rx, float ry, float z, float strong)
{
    int32_t x0 = (int32_t)(cx - rx), y0 = (int32_t)(cy - ry), x1 = (int32_t)(cx + rx) + 1, y1 = (int32_t)(cy + ry) + 1, x, y;
    float kx = 1.0f / (rx * rx + 0.01f), ky = 1.0f / (ry * ry + 0.01f);
    if (cx < -90.0f || cy < -90.0f || cx > WF + 90.0f || cy > WF + 90.0f || strong < 0.03f)
        return;
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > W - 1 ? W - 1 : x1;
    y1 = y1 > W - 1 ? W - 1 : y1;
    for (x = x0; x <= x1; x++) {
        float dx = (float)x + 0.5f - cx, ex = 1.0f - dx * dx * kx;
        if (M.maze.z[x] < z || ex <= 0.0f)
            continue;
        for (y = y0; y <= y1; y++) {
            float dy = (float)y + 0.5f - cy, e = ex - dy * dy * ky;
            uint8_t *p = fb + y * W + x;
            float was, is;
            if (e <= 0.0f || (M.maze.col[x].doors && over(x, y, z)))
                continue;
            was = *p >> 5 == 7u ? (float)(*p & 15u) : 0.0f;
            is = was + (15.0f - was) * strong * e * e + (float)(rnd() >> 24) * (1.0f / 256.0f);
            if (*p && *p >> 5 != 7u && is < 6.0f)
                continue;
            if (is >= 1.0f)
                *p = (uint8_t)((uint32_t)(int32_t)fm_minf(is, 15.0f) | 7u << 5);
        }
    }
}
/* a line of light in the world: from a point to a point; h: how high above the eye */
static void tube(float ax, float ay, float ah, float bx, float by, float bh, float c, float s, float foc, float hor, float thick, float strong, uint32_t id)
{
    float da = ax * c + ay * s, db = bx * c + by * s, la = ay * c - ax * s, lb = by * c - bx * s, t, n, len;
    if (da < 0.12f && db < 0.12f)
        return;
    len = fm_maxf(fm_fabsf(lb - la), fm_fabsf(bh - ah)) + 0.6f * fm_fabsf(db - da);
    n = fm_clampf(0.7f * thick / fm_maxf(len, 0.01f), 0.004f, 0.5f);
    for (t = 0.0f; t <= 1.0f; t += n) {
        float z = da + (db - da) * t, w, x, y, r;
        if (z < 0.12f)
            continue;
        w = foc / z;
        x = WF * 0.5f + (la + (lb - la) * t) * w;
        y = ah + (bh - ah) * t;
        r = fm_clampf(thick * w, 0.8f, 9.0f);
        glow_dot(x, hor - y * w, r, z, strong, id, 0u);
        glow_dot(x + 1.5f * sine(y * 9.0f + K.t * 0.21f), hor + (1.0f + y) * w, r * 1.3f, z, strong * 0.8f, id, 1u);
    }
}
#define GAIN 372                                     /* its contrast (the owner's: "a bit more contrast"): all of it times GAIN / 256, less BLACK */
#define BLACK (2 * 32768 + 6000)
enum { SMOKE = 190 };
static inline void shade(int32_t *c, const int32_t *l, const int32_t *a, int32_t t)         /* so much light on something so pale, seen through the smoke */
{
    int32_t n, v;
    for (n = 0; n < 3; n++) {
        v = (((l[n] * t >> 4) + a[n]) * (GAIN / 4) - BLACK * 64) >> 10;
        c[n] = v < 16 ? 16 : v > 63472 ? 63472 : v;
    }
}
static inline void stepped(int32_t *l, const uint16_t *flat)
{
    int32_t top = l[0] > l[1] ? l[0] : l[1], m;
    top = l[2] > top ? l[2] : top;
    m = flat[top >> 8];
    l[0] = l[0] * m >> 8;
    l[1] = l[1] * m >> 8;
    l[2] = l[2] * m >> 8;
}
static void flats(void)                              /* the floor, and overhead: finished colours, once a frame, where lines of sight cross them: dry, and damp (or the lines between tiles) */
{
    static const int16_t FLAT[8] = {0, 70, 210, 480, 950, 1700, 2600, 3700};
    uint16_t *flat = M.maze.flat;                    /* a light, by sixteenths: what to multiply it by, to bring it down to its step */
    int32_t i, j, n, l[3], a[3], c[3];
    if (!flat[375])
        for (i = 0; i < 376; i++) {                  /* (from one step to the next: not all at once, or its edge is a staircase) */
            float v = (float)(i * 16 + 8), to = 0.0f;
            for (n = 1; n < 8; n++)
                to += (float)(FLAT[n] - FLAT[n - 1]) * smooth_(fm_clampf((v / (float)FLAT[n] - 0.88f) * (1.0f / 0.24f), 0.0f, 1.0f));
            flat[i] = (uint16_t)(int32_t)(to * 256.0f / v + 1.0f);
        }
    for (i = 0; i < (int32_t)GY; i++)
        for (j = 0; j < (int32_t)GX; j++) {
            for (n = 0; n < 3; n++) {
                l[n] = M.maze.ground[i][j][n] << 4;
                a[n] = M.maze.air[i][j][n] * SMOKE;
            }
            stepped(l, flat);
            shade(c, l, a, 130);
            for (n = 0; n < 3; n++)
                M.maze.ground[i][j][n] = (int16_t)(uint16_t)c[n];
            shade(c, l, a, 86);
            for (n = 0; n < 3; n++)
                M.maze.lie[i][j][n] = (uint16_t)c[n];
        }
}
static OWN_FN void maze(const view_t *v, float dt)
{
    mark_t q;
    float c, s, wide, foc, col[NPLACE][3], cw[3], dark = K.lit;
    int32_t x, hor = 120;
    uint32_t i, j, k, n;
    while (snail_mark(&q))
        K.pan += ((float)q.x * (1.0f / 126.0f) - K.pan) * 0.6f;
    ease(&K.drag, fm_clampf(v->pull, -0.45f, 1.0f), dt * (v->pull > K.drag ? 3.0f : 2.0f));
    walk((F.hold && F.phase != F_LIVE) || F.phase == F_DIVE ? 0.0f : fm_minf(dt * v->pace * (0.38f + 0.20f * K.tide) * (1.0f + 0.5f * fm_maxf(K.drag, 0.0f)), 0.2f));
    if (F.phase == F_DIVE) {                         /* (into the picture on that wall: straight on) */
        const int32_t d_ = F.pic_d & 3;
        const float mx_ = (float)F.pic_x + 0.5f + (0.5f - F.dive) * (float)DX[d_], my_ = (float)F.pic_y + 0.5f + (0.5f - F.dive) * (float)DY[d_];
        K.mx = K.mx + round_(mx_ - K.mx);
        K.my = K.my + round_(my_ - K.my);
        K.head = 0.25f * (float)d_;
    }
    {
        float was = K.tilt, sw;
        K.tilt += turn_to(K.tilt, K.head) * fm_minf(dt * 4.0f * fm_maxf(v->pace, 1.0f), 1.0f);        /* the eyes, a little after the feet */
        sw = fm_fabsf(K.tilt - was) / fm_maxf(dt, 0.001f);                                            /* (turns a second) */
        ease(&K.blur, 1.0f / (1.0f + 420.0f * sw * sw + 0.5f * fm_maxf(v->pace - 1.0f, 0.0f)), dt * 9.0f);
    }
    K.tilt -= fm_floorf(K.tilt);
    {
        static const float CANDLE[3] = {1.0f, 0.70f, 0.36f};
        const uint32_t old_ = OLD((int32_t)K.mx, (int32_t)K.my);
        for (i = 0; i < 3u; i++)
            ease(&K.tint[i], old_ ? CANDLE[i] : F.strip[i], unseen() ? 1.0f : dt * 0.6f);
    }
    K.hue += dt * 0.0045f;
    c = fm_cosf(K.tilt * 6.2831853f);
    s = fm_sinf(K.tilt * 6.2831853f);
    wide = 0.76f * (1.0f + 0.75f * fm_maxf(K.drag, 0.0f) + 0.5f * fm_minf(K.drag, 0.0f));       /* RUNES' knots: the corridors stretch away */
    foc = WF * 0.5f / wide;
    /* the whole screen filled with a colour, now and then, when the music comes to something: up in a third of a second or more and slowly
     * down, and never another for eight seconds */
    if (unseen())
        K.burst = v->burst;
    else
        K.calm += dt;
    K.since += dt;
    if (K.calm > 8.0f && (v->burst != K.burst || (K.since > 34.0f && v->tide > 0.8f && v->vol > 0.9f))) {
        K.calm = K.since = 0.0f;
        K.washed = K.hue + 0.17f * (float)(1u + (rnd() >> 9) % 5u);
    }
    K.burst = v->burst;
    K.wash = K.calm < 0.45f ? smooth_(K.calm * (1.0f / 0.45f)) : fm_expf(-(K.calm - 0.45f) * 0.95f);
    neon(K.washed, cw);
    ways();
    picture_on(dt);
    /* the lamps: each comes up slowly when it has been put somewhere, breathes, and goes slowly round the colours */
    for (i = 0; i < NPLACE; i++) {
        lamp_t *l = &M.maze.lamp[i];
        float dx = round_(l->x - K.mx), dy = round_(l->y - K.my), r = fm_sqrtf(dx * dx + dy * dy + 1e-4f), lit;
        if (!l->on || r > 8.8f) {                    /* left too far behind: it is somewhere else now */
            lamp_put(i, 2.2f, 8.5f);
            snail_place(i, 0.0f, 0.0f, -1.0f);
            col[i][0] = col[i][1] = col[i][2] = 0.0f;
            continue;
        }
        ease(&l->lit, l->near_ ? 1.0f : 0.0f, unseen() ? 0.5f : dt * (l->near_ ? 0.9f : 1.6f));
        if (!l->near_ && l->lit < 0.02f)             /* (a long way round by now: it goes out, and comes on somewhere we may still come to) */
            l->on = 0u;
        lit = l->lit * (0.80f + 0.20f * sine(l->ph + K.t * 0.045f)) * dark;
        neon(l->hue + K.t * 0.004f, col[i]);
        for (k = 0; k < 3u; k++)
            col[i][k] *= lit;
        snail_place(i, (dy * c - dx * s) / r, (dx * c + dy * s) / r, open_to(l, -dx, -dy) ? r : r * 1.35f + 1.2f);        /* (round a corner it sounds further) */
    }
    if (!(K.nth++ & 3u) || unseen() || fm_fabsf(K.lit - K.bounced) > 0.02f) {
        K.bounced = K.lit;                           /* (what comes round the corners changes slowly: one frame in four, unless all of it is coming up or going) */
        bounce(col);
    }
    for (i = 0; i < LOOK_W * LOOK_W / 4u; i++)
        ((uint32_t *)(void *)fb)[i] = 0u;
    /* the walls, a column at a time: how far, which part, and the light on it at five heights */
    for (x = 0; x < W; x++) {
        col_t *o = &M.maze.col[x];
        float cam = ((float)x + 0.5f - WF * 0.5f) / foc, rx = c - s * cam, ry = s + c * cam, u, d, px, py, ease_, d2[NPLACE], b[4], face, fog, see, sq;
        int32_t side, h;
        uint32_t which;
        d = fm_maxf(reach(K.mx, K.my, rx, ry, &side, &u, &which), 0.05f);
        px = K.mx + d * rx;
        py = K.my + d * ry;
        F.pu[x] = picture_at(px, py, side);
        F.oldu[x] = 0u;
        if (side ? OLD((int32_t)fm_floorf(px), (int32_t)fm_floorf(py - (ry > 0.0f ? 0.5f : -0.5f))) : OLD((int32_t)fm_floorf(px - (rx > 0.0f ? 0.5f : -0.5f)), (int32_t)fm_floorf(py))) {
            F.oldu[x] = (uint8_t)(1 + (int32_t)(253.0f * u));
            F.oldw[x] = (uint8_t)which;
        }
        o->doors = (uint8_t)K.ndoor;
        for (k = 0; k < K.ndoor; k++) {
            float e = fm_maxf(K.dr[k][0], 0.06f), f = foc / e, g = 620.0f / (1.0f + 1.6f * e * e) * dark, hi_ = fm_minf(0.5f * f, 2000.0f), un_, lo_, door = DOOR;
            const float ax = K.mx + 0.5f * (K.dr[k][0] + K.dr[k][1]) * rx, ay = K.my + 0.5f * (K.dr[k][0] + K.dr[k][1]) * ry;
            const uint32_t old_ = OLD((int32_t)fm_floorf(ax), (int32_t)fm_floorf(ay));
            if (old_) {                              /* (the flat pointed arch they liked: from its middle hardly down, then all at once) */
                const float across_ = M.maze.sill[((uint32_t)(int32_t)fm_floorf(ay) & (MZ - 1u)) * MZ + ((uint32_t)(int32_t)fm_floorf(ax) & (MZ - 1u))] == 1u ? ax : ay, o1 = fm_minf(1.0f, fm_fabsf(across_ - fm_floorf(across_) - 0.5f) * 2.0f), o3 = o1 * o1 * o1;
                door = 0.315f - 0.070f * o1 - 0.16f * o3 * o3 * o1;
            }
            o->old = (uint8_t)(k ? o->old | old_ << 1 : old_);
            un_ = fm_minf(door * foc / fm_maxf(K.dr[k][1], 0.07f), 2000.0f);
            lo_ = fm_minf(door * f, 2000.0f);
            o->door[k].high = (int16_t)(int32_t)hi_;
            o->door[k].low = (int16_t)(int32_t)lo_;
            o->door[k].under = (int16_t)(int32_t)un_;
            o->door[k].phigh = (uint8_t)(int32_t)((hi_ - (float)o->door[k].high) * 255.0f);          /* (and what part of the next dot: its edge is drawn soft) */
            o->door[k].plow = (uint8_t)(int32_t)((lo_ - (float)o->door[k].low) * 255.0f);
            o->door[k].punder = (uint8_t)(int32_t)((un_ - (float)o->door[k].under) * 255.0f);
            o->at[k] = e;
            if (x & 1) {                             /* (the light on it: as beside it) */
                for (n = 0; n < 3u; n++)
                    o->door[k].rgb[n] = o[-1].doors > k ? o[-1].door[k].rgb[n] : 0;
                if (o[-1].doors > k)
                    continue;
            }
            bounced(K.mx + e * rx, K.my + e * ry, b);
            seen_from(K.mx + (e - 0.03f) * rx, K.my + (e - 0.03f) * ry, d2);
            fog = fm_expf(-0.24f * e);
            for (n = 0; n < 3u; n++)
            {
                float v_ = g * 0.6f + 6.5f * b[n] + PALE * 0.9f * b[3] * dark * K.tint[n];
                for (i = 0; i < NPLACE; i++)
                    if (d2[i] >= 0.0f)
                        v_ += 1000.0f * col[i][n] / (0.45f + d2[i]);
                o->door[k].rgb[n] = cap_(v_ * fog * 4300.0f / (4300.0f + v_) * fm_clampf(0.25f + 0.9f * e, 0.0f, 1.0f) + 800.0f * K.wash * cw[n] * dark);        /* (less, right overhead: it goes by fast) */
            }
        }
        d *= 1.0f + 0.045f * sine(px * 0.23f + py * 0.19f + K.t * 0.05f) * sine(px * 0.11f - py * 0.13f + K.t * 0.031f);          /* (they are not quite still) */
        M.maze.z[x] = d;
        see = fm_clampf(foc / d * 0.5f, 1.0f, 2000.0f);
        h = (int32_t)see;
        o->half = (int16_t)h;
        o->part = (uint8_t)(int32_t)((see - (float)h) * 255.0f);
        M.maze.bot[x] = (int16_t)(hor + h > W ? W : hor + h);
        o->edge = (uint8_t)((side ? 1u : 0u) + (uint32_t)((side ? ry > 0.0f : rx > 0.0f) ? 2 : 0) + ((uint32_t)(int32_t)((side ? py : px) + 64.5f) << 2));

        if (x & 1)                                   /* (the light on it is worked out for every other column: what is between is between) */
            continue;
        if (x >= 4 && !(x & 2) && o->edge != o[-4].edge && o[-2].edge != o->edge) {              /* (its wall ends between: the one before is lit as the last of it was) */
            for (k = 0; k < 5u; k++)
                for (n = 0; n < 3u; n++)
                    o[-2].light[k][n] = o[-4].light[k][n];
        }
        if (x & 2 && x < W - 2)
            continue;
        seen_from(px - 0.03f * rx, py - 0.03f * ry, d2);
        bounced(px - 0.03f * rx, py - 0.03f * ry, b);
        fog = fm_expf(-0.24f * d);
        see = 420.0f / (1.0f + 1.6f * d * d);
        for (k = 0; k < 5u; k++) {
            float z2 = (float)(k * k) * (0.25f / 16.0f), p_ = PALE * b[3] * dark, rgb[3] = {5.0f + 0.7f * see * dark + 7.5f * b[0] + p_ * K.tint[0], 4.0f + 0.6f * see * dark + 7.5f * b[1] + p_ * K.tint[1], 7.0f + 0.8f * see * dark + 7.5f * b[2] + p_ * K.tint[2]};
            for (i = 0; i < NPLACE; i++)
                if (d2[i] >= 0.0f) {
                    const lamp_t *l = &M.maze.lamp[i];
                    float across = fm_fabsf(side ? round_(py - l->y) : round_(px - l->x)), g;        /* (how squarely it falls on it) */
                    sq = d2[i] + z2 + 0.03f;
                    face = (across + 0.12f) * (1.0f / fm_sqrtf(sq));
                    g = 1600.0f * face / (0.16f + sq);
                    rgb[0] += g * col[i][0];
                    rgb[1] += g * col[i][1];
                    rgb[2] += g * col[i][2];
                }
            ease_ = 5600.0f / (5600.0f + fm_maxf(rgb[0], fm_maxf(rgb[1], rgb[2])));        /* (it fills up without turning white) */
            for (n = 0; n < 3u; n++)
                o->light[k][n] = cap_(rgb[n] * fog * ease_ + 900.0f * K.wash * cw[n] * dark);
        }
        if (x >= 4 && !(x & 2) && (o->edge == o[-4].edge || o[-2].edge == o->edge))
            for (k = 0; k < 5u; k++)
                for (n = 0; n < 3u; n++)
                    o[-2].light[k][n] = o->edge == o[-4].edge ? (int16_t)((o->light[k][n] + o[-4].light[k][n]) >> 1) : o->light[k][n];
    }
    {                                                /* ink: wherever a wall ends, or turns, a black line, thicker the nearer */
        int32_t w;
        for (x = 0; x < W; x++)
            M.maze.col[x].ink = 0;
        for (x = 1; x < W; x++) {
            const col_t *a = &M.maze.col[x - 1], *b = &M.maze.col[x];
            float za = M.maze.z[x - 1], zb = M.maze.z[x], near_ = fm_minf(za, zb);
            int32_t e = b->edge != a->edge || fm_fabsf(za - zb) > 0.25f + 0.1f * near_;
            if (e)
                for (w = (int32_t)(-1.0f - 1.3f / near_); w <= (int32_t)(1.3f / near_); w++)
                    if (x + w >= 0 && x + w < W)
                        M.maze.col[x + w].ink = 1;
        }
    }
    /* the smoke: along thirty-one lines of sight, ten places on each; what light there is there is thrown at us by however much of it hangs there */
    for (j = 0; j < GX; j++) {
        float cam = ((float)j * 8.0f - WF * 0.5f) / foc, rx = c - s * cam, ry = s + c * cam, len = fm_sqrtf(1.0f + cam * cam), seen[10][NPLACE], about[10][4], at[10], how[10], far_ = M.maze.z[j * 8u < LOOK_W ? j * 8u : LOOK_W - 1u], was = 0.0f, thick = 0.0f, all_[11][3], haze[3];
        struct { uint32_t k; float g, s, h; const float *col; } pair[10 * NPLACE];
        uint32_t npair = 0;
        for (k = 0; k < 10u; k++) {
            float t = ((float)k + 0.5f) * 0.1f, d;
            t = 0.10f + t * (0.25f + 0.75f * t) * 9.0f;
            d = fm_minf(t, far_ - 0.04f);
            at[k] = d;
            how[k] = 0.0f;
            if (d <= was)
                continue;
            seen_from(K.mx + d * rx, K.my + d * ry, seen[k]);
            bounced(K.mx + d * rx, K.my + d * ry, about[k]);
            {   /* how much smoke: two drifts of it, one through the other. (Where the map meets its other side so must they: it is 32 across, they 64. At 11 and 5 they didn't, and all the light jumped as one went over) */
                float a = noise(M.maze.smoke, (K.mx + d * rx) * 12.0f + K.t * 0.9f, (K.my + d * ry) * 12.0f - K.t * 0.5f), b = noise(M.maze.smoke, (K.mx + d * rx) * 6.0f - K.t * 0.6f, (K.my + d * ry) * 6.0f + K.t * 0.35f), m = a * b * 3.0f;
                m = 0.09f + 0.95f * m * m;
                thick += m * (d - was) * 0.10f;
                how[k] = m * (d - was) * len * fm_expf(-0.13f * d - thick);
            }
            was = d;
        }
        for (n = 0; n < 3u; n++) {                   /* (all that does not depend on the height, once) */
            haze[n] = dark * (n == 2u ? 34.0f : n ? 12.0f : 22.0f) * thick + K.wash * cw[n] * dark * (900.0f + 1400.0f * thick);
            all_[0][n] = 0.0f;
            for (k = 0; k < 10u; k++)
                all_[k + 1u][n] = all_[k][n] + (how[k] > 0.0f ? how[k] * (2.1f * about[k][n] + 0.9f * about[k][3] * dark * K.tint[n]) : 0.0f);
        }
        for (k = 0; k < 10u; k++)
            for (n = 0; n < NPLACE; n++)
                if (how[k] > 0.0f && seen[k][n] >= 0.0f) {
                    pair[npair].k = k;
                    pair[npair].g = 620.0f * how[k];
                    pair[npair].s = 0.05f + seen[k][n];
                    pair[npair].h = 0.6f * at[k] * at[k];
                    pair[npair++].col = col[n];
                }
        for (i = 0; i < GY; i++) {
            float up_ = (float)i * 8.0f / foc, rgb[3], on = up_ > 0.001f ? 0.5f / up_ : 1e3f, h2 = up_ * up_;
            if (!(i & 1u)) {                         /* (every other height: between them it is between) */
                for (k = 0; k < 10u && at[k] <= on + 0.5f; k++)
                    ;
                rgb[0] = all_[k][0];
                rgb[1] = all_[k][1];
                rgb[2] = all_[k][2];
                for (n = 0; n < npair && pair[n].k < k; n++) {
                    float g = pair[n].g / (pair[n].s + pair[n].h * h2);
                    rgb[0] += g * pair[n].col[0];
                    rgb[1] += g * pair[n].col[1];
                    rgb[2] += g * pair[n].col[2];
                }
                up_ = 2200.0f / (2200.0f + fm_maxf(rgb[0], fm_maxf(rgb[1], rgb[2])));
                for (n = 0; n < 3u; n++)
                    M.maze.air[i][j][n] = cap_(rgb[n] * up_ + haze[n]);
            }
            /* and the floor (and overhead) where this line meets it */
            {
                float d = fm_minf(on, 14.0f), d2[NPLACE], part_[NPLACE], fog = fm_expf(-0.24f * d), top, px = K.mx + d * rx, py = K.my + d * ry, see = 330.0f / (1.0f + 1.6f * d * d);
                rgb[0] = 5.0f + 1.0f * see * dark;
                rgb[1] = 3.0f + 0.62f * see * dark;
                rgb[2] = 9.0f + 1.35f * see * dark;
                if (d < 9.0f && d < far_ + 0.8f) {
                    float b[4], m1, m0;
                    uint32_t k1 = 0;                 /* (which lamps it sees: between what the smoke before it and behind it on this line see. It was asked afresh: three thousand times a frame) */
                    while (k1 < 9u && at[k1] < d && how[k1 + 1u] > 0.0f)
                        k1++;
                    k = k1 ? k1 - 1u : 0u;
                    m1 = k1 ? fm_clampf((d - at[k]) / fm_maxf(at[k1] - at[k], 0.01f), 0.0f, 1.0f) : 1.0f;
                    m0 = 1.0f - m1;
                    for (n = 0; n < 4u; n++)
                        b[n] = m0 * about[k][n] + m1 * about[k1][n];
                    for (n = 0; n < NPLACE; n++) {
                        float dx = round_(px - M.maze.lamp[n].x), dy = round_(py - M.maze.lamp[n].y);
                        part_[n] = (seen[k][n] >= 0.0f ? m0 : 0.0f) + (seen[k1][n] >= 0.0f ? m1 : 0.0f);
                        d2[n] = part_[n] > 0.0f ? dx * dx + dy * dy : -1.0f;
                    }
                    rgb[0] += 6.0f * b[0];
                    rgb[1] += 6.0f * b[1];
                    rgb[2] += 6.0f * b[2];
                    for (n = 0; n < 3u; n++)
                        rgb[n] += PALE * 1.1f * b[3] * dark * K.tint[n];
                    for (k = 0; k < NPLACE; k++)
                        if (d2[k] >= 0.0f) {
                            float g = part_[k] * 1500.0f * 0.5f * (1.0f / fm_sqrtf(d2[k] + 0.25f)) / (0.28f + d2[k]);
                            for (n = 0; n < 3u; n++)
                                rgb[n] += g * col[k][n];
                        }
                }
                top = fm_maxf(rgb[0], fm_maxf(rgb[1], rgb[2]));
                for (n = 0; n < 3u; n++)
                    M.maze.ground[i][j][n] = cap_(rgb[n] * fog * 3400.0f / (3400.0f + top) + 700.0f * K.wash * cw[n] * dark);
            }
        }
    }
    for (i = 1; i < GY; i += 2)
        for (j = 0; j < GX; j++)
            for (n = 0; n < 3u; n++)
                M.maze.air[i][j][n] = (int16_t)((M.maze.air[i - 1u][j][n] + M.maze.air[i + 1u][j][n]) >> 1);
    /* (smoke has no edges: each place of it is evened out with those beside it, along, along again, and up and down) */
    for (n = 0; n < 3u; n++) {
        for (i = 0; i < GY * 2u; i++) {
            int16_t (*g)[3] = M.maze.air[i % GY];
            int32_t was = g[0][n], is;
            for (j = 0; j < GX; j++) {
                is = g[j][n];
                g[j][n] = (int16_t)((was + 2 * is + g[j + 1u < GX ? j + 1u : j][n]) >> 2);
                was = is;
            }
        }
        for (j = 0; j < GX; j++) {
            int32_t was = M.maze.air[1][j][n], is;
            for (i = 0; i < GY; i++) {
                is = M.maze.air[i][j][n];
                M.maze.air[i][j][n] = (int16_t)((was + 2 * is + M.maze.air[i + 1u < GY ? i + 1u : i][j][n]) >> 2);
                was = is;
            }
        }
    }
    flats();
    /* the odd things: what light is on each, and between which columns it is */
    for (i = 0; i < NODD; i++) {
        odd_t *t = &M.maze.odd[i];
        float dx = round_(t->x - K.mx), dy = round_(t->y - K.my), z = dx * c + dy * s, r2 = dx * dx + dy * dy, b[4], d2[NPLACE], rgb[3], w, fog;
        t->from = t->to = 0;
        if (!t->on || r2 > 90.0f || (r2 > 6.0f && z < -1.5f)) {
            odd_put(i);
            continue;
        }
        ease(&t->lit, 1.0f, dt * 1.2f);
        if (z < -0.4f)
            continue;
        bounced(t->x, t->y, b);
        seen_from(t->x, t->y, d2);
        w = 520.0f / (1.0f + 1.4f * r2) * dark;
        for (n = 0; n < 3u; n++)
            rgb[n] = 6.0f + w + 7.0f * b[n] + PALE * 1.05f * b[3] * dark * K.tint[n];
        for (k = 0; k < NPLACE; k++)
            if (d2[k] >= 0.0f)
                for (n = 0; n < 3u; n++)
                    rgb[n] += 900.0f * col[k][n] / (0.35f + d2[k]);
        fog = fm_expf(-0.22f * fm_sqrtf(r2)) * 4600.0f / (4600.0f + fm_maxf(rgb[0], fm_maxf(rgb[1], rgb[2])));
        for (n = 0; n < 3u; n++)
            t->rgb[n] = cap_(rgb[n] * fog + 700.0f * K.wash * cw[n] * dark);
        w = foc / fm_maxf(z - 0.3f, 0.12f);
        z = WF * 0.5f + (dy * c - dx * s) * foc / fm_maxf(z, 0.12f);
        t->from = (int16_t)clamp_((int32_t)(z - 0.62f * w), 0, W);
        t->to = (int16_t)clamp_((int32_t)(z + 0.62f * w) + 1, 0, W);
    }
    candles(c, s, foc, dark);
    /* the neon itself */
    for (i = 0; i < NPLACE; i++) {
        const lamp_t *l = &M.maze.lamp[i];
        float dx = round_(l->x - K.mx), dy = round_(l->y - K.my), ux = l->cx, uy = l->cy, r2 = dx * dx + dy * dy, strong = l->lit * fm_clampf(1.15f - 0.012f * r2, 0.0f, 1.0f) * fm_clampf(0.10f + 0.50f * r2, 0.30f, 1.0f) * (0.45f + 0.55f * K.blur), th = 0.013f, h = (float)hor;
        for (k = 0; k < 3u; k++)
            K.core[i][k] = (int16_t)(int32_t)(255.0f * dark * fm_minf(1.0f, col[i][k] / fm_maxf(dark, 0.01f) * 0.92f));
        if (!l->on || r2 > 80.0f || dx * c + dy * s < -0.6f)
            continue;
#define T(a, ha, b, hb) tube(dx + ux * (a), dy + uy * (a), ha, dx + ux * (b), dy + uy * (b), hb, c, s, foc, h, th, strong, i + 1u)
        if (l->kind)                                 /* (seen along the wall its lines crowd together: dimmer, or they would flicker as we walk) */
            strong *= fm_clampf(0.38f + 2.2f * fm_fabsf(dx * uy - dy * ux) / fm_sqrtf(r2 + 0.01f), 0.0f, 1.0f);
        if (l->kind == 0u) {                         /* a gate */
            T(-0.45f, -0.49f, -0.45f, DOOR - 0.03f);
            T(-0.45f, DOOR - 0.03f, 0.45f, DOOR - 0.03f);
            T(0.45f, DOOR - 0.03f, 0.45f, -0.49f);
        } else {                                     /* a map of where we have been, and a dot: here */
            const float z = 0.36f / 60.0f;
            for (k = 0; k + 1u < l->n; k++)
                T((float)l->at[k][0] * z, 0.03f - (float)l->at[k][1] * z, (float)l->at[k + 1u][0] * z, 0.03f - (float)l->at[k + 1u][1] * z);
            th = 0.034f;
            T((float)l->at[0][0] * z, 0.03f - (float)l->at[0][1] * z, (float)l->at[0][0] * z + 0.004f, 0.03f - (float)l->at[0][1] * z);
        }
#undef T
    }
    /* Somebody, always just ahead. As we come round a corner they are already most of the way round the next: a smudge at the edge of the wall,
     * and their shadow along the floor, which goes after them. They are put there while that corner is still out of sight */
    K.who = F.shade > 0.0f || K.there ? K.who + dt : -1.0f;
    if (K.who > 0.0f && !K.there && K.dout != K.din && K.dout != ((K.din + 2) & 3) && K.along < 0.45f) {
        int32_t bx = K.bx, by = K.by, d = K.dout;
        for (i = 0; i < NPLAN - 1u; i++) {
            bx += DX[d];
            by += DY[d];
            if (K.plan[i] != d)
                break;
        }
        if (i < NPLAN - 1u && K.plan[i] != ((d + 2) & 3) && i >= 3u && i <= 6u && AT(bx + DX[K.plan[i]] - DX[d], by + DY[K.plan[i]] - DY[d])) {        /* (a corner with a wall to go behind) */
            const uint8_t *lit_ = M.maze.round[((uint32_t)by & (MZ - 1u)) * MZ + ((uint32_t)bx & (MZ - 1u))];
            float x_ = (float)bx + 0.5f - 0.05f * (float)DX[d], y_ = (float)by + 0.5f - 0.05f * (float)DY[d], ax = round_(x_ - K.mx), ay = round_(y_ - K.my), r = fm_sqrtf(ax * ax + ay * ay + 0.01f), u;
            int32_t side;
            uint32_t which;
            if ((uint32_t)lit_[0] + lit_[1] + lit_[2] > 40u && ((ax * c + ay * s) < 0.72f * r || reach(K.mx, K.my, ax / r, ay / r, &side, &u, &which) < r - 0.3f)) {      /* (lit, and not in view yet) */
                K.there = 1u;
                K.gone = 0.0f;
                K.wdx = (float)DX[K.plan[i]];
                K.wdy = (float)DY[K.plan[i]];
                K.wx = x_;
                K.wy = y_;
            }
        }
    }
    if (K.there) {
        float dx, dy, z, w, sx, on = 0.52f + K.gone, seen = round_(K.wx - K.mx) * c + round_(K.wy - K.my) * s, away = fm_sqrtf(round_(K.wx - K.mx) * round_(K.wx - K.mx) + round_(K.wy - K.my) * round_(K.wy - K.my) + 0.01f);
        /* it waits, out of sight, until we have nearly turned to it; then what there is to see is it going */
        if (seen > 0.80f * away || K.gone > 0.0f)
            K.gone += dt * 0.34f * fm_maxf(1.0f, v->pace);
        dx = round_(K.wx + K.wdx * on - K.mx);
        dy = round_(K.wy + K.wdy * on - K.my);
        z = dx * c + dy * s;
        w = foc / fm_maxf(z, 0.2f);
        sx = WF * 0.5f + (dy * c - dx * s) * w;
        if (on > 1.55f || (z < 0.7f && K.gone > 0.0f)) {
            K.there = 0u;
            K.who = -span_(0.5f, 7.0f);
        } else {
            static const float BLOB[7][4] = {{0.05f, 0.335f, 0.085f, 0.75f}, {0.03f, 0.20f, 0.135f, 0.72f}, {0.02f, 0.06f, 0.130f, 0.72f}, {0.00f, -0.09f, 0.120f, 0.66f}, {-0.02f, -0.24f, 0.110f, 0.56f}, {-0.02f, -0.37f, 0.100f, 0.44f}, {-0.09f, 0.04f, 0.120f, 0.34f}};
            float t, side = K.wdy * c - K.wdx * s > 0.0f ? 1.0f : -1.0f, step = sine(K.gone * 2.2f), last = fm_clampf((1.50f - on) * 2.2f, 0.0f, 1.0f), bx = -K.wdx * 0.45f, by = -K.wdy * 0.45f, tx = round_(K.mx - K.wx), ty = round_(K.my - K.wy);
            /* the shadow: from its feet, back across the floor and towards us, longer and thinner the further */
            tx /= away;
            ty /= away;
            for (t = 0.0f; t < 1.0f; t += 0.07f) {
                float qx = dx + (bx + tx) * 1.55f * t, qy = dy + (by + ty) * 1.55f * t, qz = qx * c + qy * s, qw = foc / fm_maxf(qz, 0.35f), wide_ = 0.085f + 0.075f * t + (t > 0.72f && t < 0.86f ? 0.03f : 0.0f);
                if (qz < 0.4f)
                    break;
                smudge(WF * 0.5f + (qy * c - qx * s) * qw, (float)hor + 0.5f * qw, wide_ * qw * 1.25f, fm_maxf(2.0f, 0.5f * wide_ * qw / qz + 0.10f * qw / qz), qz - 0.05f, 0.13f * (1.0f - 0.55f * t) * last);
            }
            /* and it: no more than a thickening of the dark, taller than it is wide, and some of it left behind */
            if (on < 1.1f)
                for (i = 0; i < 7u; i++) {
                    float drift_ = 0.018f * sine(K.t * 0.13f + (float)i * 0.29f);
                    smudge(sx + side * (BLOB[i][0] - (i == 6u ? 0.10f * step : 0.0f) + drift_) * w, (float)hor - (BLOB[i][1] + 0.010f * step) * w, BLOB[i][2] * 1.25f * w, BLOB[i][2] * 1.75f * w, z, BLOB[i][3] * 0.30f);
                }
        }
    }
    K.whiten = (int16_t)(int32_t)(750.0f * dark);
    K.foc = foc;
    K.cs = c;
    K.sn = s;
}
static inline int32_t noise8(int32_t wx, int32_t wy)       /* the smoke's own pattern, on the floor: 64 dots to a block */
{
    int32_t ux = (wx >> 8) & 15, uy = (wy >> 8) & 15;
    const uint8_t *w = M.maze.smoke + ((uint32_t)(wy >> 12) & 63u) * 64u, *w2 = M.maze.smoke + (((uint32_t)(wy >> 12) + 1u) & 63u) * 64u;
    uint32_t jx = (uint32_t)(wx >> 12) & 63u, kx = (jx + 1u) & 63u;
    return ((w[jx] * (16 - ux) + w[kx] * ux) * (16 - uy) + (w2[jx] * (16 - ux) + w2[kx] * ux) * uy) >> 8;
}
/* one column of an odd thing: the box nearest first, by how far off its near side is and its far; its front, and its top or its underside */
static void odd_draw(uint16_t *px, int32_t x, int32_t y0, int32_t rows, const odd_t *t, float cam, const uint16_t *flat)
{
    float rx = K.cs - K.sn * cam, ry = K.sn + K.cs * cam, ox = round_(K.mx - t->x), oy = round_(K.my - t->y), ix = 1.0f / (fm_fabsf(rx) < 1e-4f ? 1e-4f : rx), iy = 1.0f / (fm_fabsf(ry) < 1e-4f ? 1e-4f : ry), in[NBOX], out[NBOX];
    uint32_t order[NBOX], m = 0, i, j;
    int32_t top = most16(t->rgb), c;
    for (i = 0; i < t->n; i++) {
        const int8_t *b = t->box[i];
        float a0 = ((float)b[0] * (1.0f / 128.0f) - ox) * ix, a1 = ((float)b[2] * (1.0f / 128.0f) - ox) * ix, b0 = ((float)b[1] * (1.0f / 128.0f) - oy) * iy, b1 = ((float)b[3] * (1.0f / 128.0f) - oy) * iy, e, f;
        e = fm_maxf(fm_minf(a0, a1), fm_minf(b0, b1));
        f = fm_minf(fm_maxf(a0, a1), fm_maxf(b0, b1));
        if (f <= e || f < 0.10f || e > M.maze.z[x])
            continue;
        in[i] = fm_minf(a0, a1) > fm_minf(b0, b1) ? e : -e;                /* (the sign: which of its sides is seen) */
        out[i] = f;
        for (j = m++; j && fm_fabsf(in[order[j - 1u]]) < e; j--)            /* the furthest first */
            order[j] = order[j - 1u];
        order[j] = i;
    }
    for (j = 0; j < m; j++) {
        const int8_t *b = t->box[order[j]];
        float e = fm_maxf(fm_fabsf(in[order[j]]), 0.08f), n_ = K.foc / e, f_ = K.foc / out[order[j]];
        float h1_ = 120.0f - (float)b[5] * 0.01f * n_, h0_ = 120.0f - (float)b[4] * 0.01f * n_, g1_ = 120.0f - (float)b[5] * 0.01f * f_, g0_ = 120.0f - (float)b[4] * 0.01f * f_, a_ = fm_clampf(fm_minf(g1_, h1_), -900.0f, 900.0f), z_ = fm_clampf(fm_maxf(g0_, h0_), -900.0f, 900.0f);
        int32_t h1 = (int32_t)(h1_ + 1000.0f) - 1000, h0 = (int32_t)(h0_ + 1000.0f) - 1000, y, a, z, first = (int32_t)(a_ + 1000.0f) - 1000, last = (int32_t)(z_ + 1000.0f) - 1000;       /* (the dots it begins and ends in are only partly it) */
        uint32_t b0 = (uint32_t)(int32_t)(32.0f * ((float)(first + 1) - a_)), b1 = (uint32_t)(int32_t)(32.0f * (z_ - (float)last)), on;
        static const uint8_t MADE[8] = {200, 120, 60, 235, 255, 150, 250, 215};
        static const uint8_t OF[8][3] = {{250, 172, 112}, {235, 160, 110}, {230, 225, 235}, {225, 240, 255}, {255, 255, 255}, {235, 175, 125}, {255, 242, 205}, {255, 140, 70}};
        const uint8_t *of = t->kind >= 8u ? OF[b[6]] : OF[4];
        int32_t made = MADE[b[6]], front = in[order[j]] > 0.0f ? made : made * 3 >> 2;
        a = first - y0;
        z = last + 1 - y0;
        a = a < 0 ? 0 : a;
        z = z > rows ? rows : z;
        for (y = a; y < z; y++) {
            int32_t yy = y + y0, v = yy < h1 ? (made * 5 >> 2) : yy >= h0 ? made >> 1 : yy == h1 || yy == h0 - 1 ? front * 5 >> 3 : front, up_ = yy >= 120 ? yy - 120 : 119 - yy, c3[3];
            const int16_t *g = M.maze.air[up_ >> 3][x >> 3];
            v = v * flat[top >> 4] >> 8;
            for (c = 0; c < 3; c++)
                c3[c] = ((t->rgb[c] * v >> 8) * of[c] + g[c] * 110) * (GAIN / 4) / 64 - BLACK;
            if (b[6] == 4 && yy >= h1 && yy < h0) {                          /* (a screen: a pale light of its own, lines across it) */
                int32_t s_ = (int32_t)(K.lit * (float)((yy & 3) == 0 ? 150 : 205));
                c3[0] = s_ * 2300;
                c3[1] = s_ * 3300;
                c3[2] = s_ * 4100;
            }
            for (c = 0; c < 3; c++)
                c3[c] = c3[c] < 0 ? 0 : c3[c];
            c3[0] = c3[0] >> 15 > 31 ? 31 : c3[0] >> 15;
            c3[1] = c3[1] >> 14 > 63 ? 63 : c3[1] >> 14;
            c3[2] = c3[2] >> 15 > 31 ? 31 : c3[2] >> 15;
            on = (uint32_t)(c3[0] << 11 | c3[1] << 5 | c3[2]);
            px[y * W + x] = (uint16_t)(yy == first ? mix565(px[y * W + x], on, b0) : yy == last ? mix565(px[y * W + x], on, b1) : on);
        }
    }
}
#include "round.h"
/* So many rows of it, in full colour, drawn as a comic is: light in seven steps, ink where there is no light at all, and smoke over it, the one soft
 * thing in there. The colour is worked out every eighth dot down every other column, and nearly all the rest is only added on; then what is between two
 * columns; then the edges, each softly, where it falls within a dot. Red and blue go two to a word, five bits and eleven of fraction each */
static inline void across(int32_t *a, const int16_t (*g)[3], int32_t fx, int32_t by, int32_t sh)
{
    a[0] = (g[0][0] * (8 - fx) + g[1][0] * fx) * by >> sh;
    a[1] = (g[0][1] * (8 - fx) + g[1][1] * fx) * by >> sh;
    a[2] = (g[0][2] * (8 - fx) + g[1][2] * fx) * by >> sh;
}
static void wall_at(int32_t *c, const col_t *o, int32_t per, int32_t up_, int32_t x, int32_t t, const uint16_t *flat)
{
    int32_t l[3], a[3], q = up_ * per >> 8, k, f;
    q = q > 1023 ? 1023 : q;
    k = q >> 8;
    f = q & 255;
    l[0] = (o->light[k][0] * (256 - f) + o->light[k + 1][0] * f) >> 4;
    l[1] = (o->light[k][1] * (256 - f) + o->light[k + 1][1] * f) >> 4;
    l[2] = (o->light[k][2] * (256 - f) + o->light[k + 1][2] * f) >> 4;
    stepped(l, flat);
    across(a, (const int16_t (*)[3])&M.maze.air[up_ >> 3][x >> 3], x & 7, SMOKE, 3);
    shade(c, l, a, t);
}
static inline void flat_at(int32_t *c, int32_t *c2, int32_t up_, int32_t x)
{
    const uint16_t *g = (const uint16_t *)M.maze.ground[up_ >> 3][x >> 3], *h = M.maze.lie[up_ >> 3][x >> 3];
    int32_t f = x & 7, e = 8 - f;
    c[0] = (g[0] * e + g[3] * f) >> 3;
    c[1] = (g[1] * e + g[4] * f) >> 3;
    c[2] = (g[2] * e + g[5] * f) >> 3;
    c2[0] = (h[0] * e + h[3] * f) >> 3;
    c2[1] = (h[1] * e + h[4] * f) >> 3;
    c2[2] = (h[2] * e + h[5] * f) >> 3;
}
#define RB(c_) ((uint32_t)(c_)[0] << 16 | (uint32_t)(c_)[2])
#define DOT(rb_, g_) (uint16_t)(((rb_) >> 16 & 0xF800u) | ((rb_) >> 11 & 31u) | ((g_) * 2u + lo) >> 11 << 5)
#define GRAIN_ gr = gr * 1103515245u + 12345u; lo = gr >> 21;                               /* (a grain, so that the smoke has no edges in it) */
static void dim(uint16_t *px, int32_t r, int32_t x, int32_t y, uint32_t t)                  /* so much darker, of 32 */
{
    if (y >= 0 && y < r)
        px[y * W + x] = (uint16_t)mix565(px[y * W + x], 0u, t);
}
static OWN_FN void maze_band(uint16_t *px, uint32_t y0_, uint32_t rows)
{
    uint32_t gr = 0x5bd1e995u + y0_, lo;
    int32_t *row = M.maze.row;                       /* how far off the floor is in each row: 20.12 */
    uint16_t *flat = M.maze.flat;                    /* a light, by sixteenths: what to multiply it by, to bring it down to its step */
    uint8_t *bright = M.maze.bright;
    int32_t tint[3], x, n, n_, i, hor = 120, r = (int32_t)rows, y0 = (int32_t)y0_;
    int32_t ink = 70 + (int32_t)(95.0f * (1.0f - K.blur));                    /* (the lines are fainter while we turn: they go by fast) */
    const int32_t sp = K.blur < 0.5f && F.phase == F_LIVE ? 4 : 2;          /* (round a corner it all goes by so fast that nobody can see it is less fine; and there it is most wanted that it is quick) */
    const uint32_t beams = (uint32_t)(int32_t)(32.0f * fm_clampf(1.25f * K.blur - 0.15f, 0.0f, 1.0f));
    int32_t mx = (int32_t)(K.mx * 262144.0f), my = (int32_t)(K.my * 262144.0f);
    struct { int32_t x, y, line, by; uint32_t of[4]; } soft[30];     /* overhead: how many parts of a block one dot covers there, each way, and the same for the thin lines */
    for (n = 0; n < 3; n++)
        tint[n] = (int32_t)(20.0f * K.tint[n]);
    for (i = 0; i < r; i++) {
        int32_t y = y0 + i, up_ = y >= hor ? y - hor : hor - 1 - y;
        float d = K.foc * 0.5f / ((float)up_ + 0.5f);
        d = d > 30.0f ? 30.0f : d;
        row[i] = (int32_t)(d * 4096.0f);
        if (y < hor && i < 30) {
            float deep = 131072.0f * d * d / K.foc, wide = 98304.0f * d / K.foc, c = fm_fabsf(K.cs), s_ = fm_fabsf(K.sn), l = fm_maxf(deep, 1024.0f);
            soft[i].x = (int32_t)(256.0f * 256.0f / (c * deep + s_ * wide + 1.0f));
            soft[i].y = (int32_t)(256.0f * 256.0f / (s_ * deep + c * wide + 1.0f));
            soft[i].line = (int32_t)l;
            soft[i].by = (int32_t)(16.0f * 1024.0f * 65536.0f / (l * l));
            {                                        /* the old house's: plaster, a small beam, a large one, and an edge: how much of each colour they give back there. (Right overhead, and while we turn, beams are hardly darker than what is between them: they go by fast) */
                const uint32_t z = (uint32_t)row[i] >> 2, t_ = beams * (z < 1700u ? z < 900u ? 0u : (z - 900u) >> 2 : 200u) / 200u, b8 = beams >> 3;
                if (z > 6u * 1024u)
                    soft[i].of[0] = soft[i].of[1] = soft[i].of[2] = soft[i].of[3] = 21u | 16u << 8 | 12u << 16;
                else {
                    soft[i].of[0] = (25u + b8 * 7u / 4u) | (20u + b8 * 7u / 4u) << 8 | (15u + b8 * 6u / 4u) << 16;
                    soft[i].of[1] = soft[i].of[2] = (25u - (t_ * 12u >> 5)) | (20u - (t_ * 12u >> 5)) << 8 | (15u - (t_ * 9u >> 5)) << 16;
                    soft[i].of[3] = (25u - (t_ * 18u >> 5)) | (20u - (t_ * 15u >> 5)) << 8 | (15u - (t_ * 11u >> 5)) << 16;
                }
            }
            bright[i] = (uint8_t)(int32_t)(215.0f * K.lit * fm_expf(-0.15f * d) * fm_clampf(0.36f + 0.26f * d, 0.0f, 1.0f));      /* (a strip light, so far off; right overhead, less) */
        }
    }
    for (x = 0; x < W; x += sp) {                    /* (every other column; while we turn, every fourth) */
        const col_t *o = &M.maze.col[x];
        int32_t half = o->half, per = 262144 / half, t = o->ink ? ink : 205, kept = -1, cell = y0 ? M.maze.last[x >> 1].cell : -1, a[2][3], b[2][3], wa[2][3], wb[2][3], wood, rx = 0, ry = 0;
        for (i = 0; y0 && i < 3; i++) {
            a[0][i] = M.maze.last[x >> 1].c[0][i];
            a[1][i] = M.maze.last[x >> 1].c[1][i];
            b[0][i] = M.maze.last[x >> 1].c[2][i];
            b[1][i] = M.maze.last[x >> 1].c[3][i];
        }
        uint16_t *p = px + x;
        if (y0 < hor - half || y0 + r > hor + half) {
            float cam = ((float)x + 0.5f - WF * 0.5f) / K.foc;
            rx = (int32_t)((K.cs - K.sn * cam) * 1024.0f);
            ry = (int32_t)((K.sn + K.cs * cam) * 1024.0f);
        }
        for (i = 0; i < r;) {                        /* a stretch: all wall, or none of it, and no further than where the next colour is worked out */
            int32_t y = y0 + i, below = y >= hor, up_ = below ? y - hor : hor - 1 - y, wall = up_ < half, big = wall ? half > 70 : up_ >= 64, sh = big ? 4 : 3, sz = 1 << sh, at = up_ & -sz, in_ = up_ - at, m = below ? sz - in_ : in_ + 1, dr, dg, db, k, me = (below ? at : at + sz) * 4 + below * 2 + wall;       /* (near things are large: sixteen dots at a time will do) */
            uint32_t rb, g, d;
            if (m > r - i)
                m = r - i;
            if (wall && below && half - up_ < m)
                m = half - up_;
            if (!wall && !below && up_ - half + 1 < m)
                m = up_ - half + 1;
            /* a: at the end nearer the horizon; b: eight or sixteen dots further from it. (One of the two is known from the stretch before.) */
            if (cell != at * 8 + big * 4 + below * 2 + wall) {
                if (kept == me) {
                    int32_t (*to)[3] = below ? a : b, (*of)[3] = below ? b : a;
                    for (k = 0; k < 3; k++) {
                        to[0][k] = of[0][k];
                        to[1][k] = of[1][k];
                    }
                }
                for (k = kept == me ? !below ? 0 : 1 : 0; k < (kept == me && !below ? 1 : 2); k++)
                    if (wall)
                        wall_at((k ? b : a)[0], o, per, at + k * sz, x, t, flat);
                    else
                        flat_at((k ? b : a)[0], (k ? b : a)[1], at + k * sz, x);
                cell = at * 8 + big * 4 + below * 2 + wall;
            }
            kept = (below ? at + sz : at) * 4 + below * 2 + wall;
            if (!wall && below) {                    /* (boards: their colour a stretch at a time, where it is all of one house) */
                const int32_t za = row[i] >> 2, zb = row[i + m - 1] >> 2;
#define OLD_AT(z_) (M.maze.old[(uint32_t)((my + (ry * (z_) >> 2)) >> 18) & (MZ - 1u)] >> ((uint32_t)((mx + (rx * (z_) >> 2)) >> 18) & (MZ - 1u)) & 1u)
                wood = OLD_AT(za) && OLD_AT(zb) ? 1 : 0;
#undef OLD_AT
            } else
                wood = 0;
            if (wood)
                for (k = 0; k < 2; k++) {
                    wa[k][0] = a[k][0] * 27 >> 5;
                    wa[k][1] = a[k][1] * 19 >> 5;
                    wa[k][2] = a[k][2] * 14 >> 5;
                    wb[k][0] = b[k][0] * 27 >> 5;
                    wb[k][1] = b[k][1] * 19 >> 5;
                    wb[k][2] = b[k][2] * 14 >> 5;
                }
            {
            int32_t (*at_a)[3] = wood ? wa : a, (*at_b)[3] = wood ? wb : b;
#define a at_a
#define b at_b
            dr = (b[0][0] - a[0][0]) >> sh;
            dg = (b[0][1] - a[0][1]) >> sh;
            db = (b[0][2] - a[0][2]) >> sh;
            rb = RB(a[0]) + (uint32_t)(in_ * dr) * 65536u + (uint32_t)(in_ * db);
            g = (uint32_t)(a[0][1] + in_ * dg);
            if (!below) {
                dr = -dr;
                dg = -dg;
                db = -db;
            }
            d = (uint32_t)dr * 65536u + (uint32_t)db;
            if (wall)
                for (k = m; k; k--, p += W) {
                    uint32_t v;
                    GRAIN_
                    v = rb + lo * 65535u + 2047u;
                    *p = DOT(v, g);
                    rb += d;
                    g += (uint32_t)dg;
                }
            else {                                   /* less: where it is damp, or the lines between the tiles */
                int32_t le[3];
                uint32_t less, lg;
                for (k = 0; k < 3; k++) {            /* (never more than there is, anywhere along it: in the dark it went round past nothing, to yellow and blue sparks) */
                    const int32_t least = (a[0][k] < b[0][k] ? a[0][k] : b[0][k]) - 16;
                    le[k] = a[0][k] - a[1][k];
                    le[k] = le[k] > least ? least : le[k];
                    le[k] = le[k] < 0 ? 0 : le[k] >> 4;
                }
                less = (uint32_t)le[0] << 16 | (uint32_t)le[2];
                lg = (uint32_t)le[1];
                int32_t damp_ = 0;
                if (below)                           /* carpet, and where it is damp */
                    for (k = 0; k < m; k += 2, p += 2 * W) {
                        const int32_t z = row[i + k] >> 2, wx = mx + (rx * z >> 2), wy = my + (ry * z >> 2);
                        int32_t wet = damp_ = big && k & 2 ? damp_ : (noise8(wx >> 2, wy >> 2) - (int32_t)POOL) * 2 + 8;            /* (right at our feet, every fourth row) */
                        uint32_t v, w;
                        const uint32_t old_ = M.maze.old[(uint32_t)(wy >> 18) & (MZ - 1u)] >> ((uint32_t)(wx >> 18) & (MZ - 1u)) & 1u;
                        if (old_ && z < 5 * 1024) {  /* boards, each a shade of its own, and the gaps between them */
                            const uint32_t b_ = (uint32_t)wy >> 15, in = (uint32_t)wy & 32767u;
                            wet = (wet < 0 ? 0 : wet) + (int32_t)((b_ * 2654435769u + (((uint32_t)wx + b_ * 90000u) >> 19) * 40503u) >> 30) * 2 + (in < 2600u ? 6 : 0);
                        }
                        wet = wet < 0 ? 0 : wet > 16 ? 16 : wet;
                        w = g - lg * (uint32_t)wet;
                        GRAIN_
                        v = rb - less * (uint32_t)wet + lo * 65535u + 2047u;
                        p[0] = DOT(v, w);
                        if (old_ && !wood)
                            p[0] = (uint16_t)made_of(p[0], 27u, 19u, 14u);
                        if (k + 1 < m) {
                            GRAIN_
                            v = rb - less * (uint32_t)wet + d + lo * 65535u + 2047u;
                            w += (uint32_t)dg;
                            p[W] = DOT(v, w);
                            if (old_ && !wood)
                                p[W] = (uint16_t)made_of(p[W], 27u, 19u, 14u);
                        } else
                            p -= W;
                        rb += 2u * d;
                        g += (uint32_t)(2 * dg);
                    }
                else                                 /* tiles, two to a block, thin lines between them; and the strip lights */
                    for (k = 0; k < m; k++, p += W) {
                        int32_t z = row[i + k] >> 2, wx = mx + (rx * z >> 2), wy = my + (ry * z >> 2), e, f, shine = 0;
                        uint32_t v = rb, w = g;
                        if (M.maze.old[(uint32_t)(wy >> 18) & (MZ - 1u)] >> ((uint32_t)(wx >> 18) & (MZ - 1u)) & 1u) {               /* beams, and plaster between them; round the candles, the light of them */
                            const uint32_t in = (uint32_t)wx & 65535u, thick = (uint32_t)wy & 262143u;
                            const uint32_t beam = thick < 26000u || thick > 236000u ? 2u : in < 21000u ? (in < 3200u ? 3u : 1u) : 0u;
                            if ((wx >> 18) & (wy >> 18) & 1 && M.maze.panel[(uint32_t)((wy >> 19) & (MZ / 2 - 1)) * (MZ / 2) + (uint32_t)((wx >> 19) & (MZ / 2 - 1))]) {
                                e = ((wx & 262143) - 131072) >> 9;
                                f = ((wy & 262143) - 131072) >> 9;
                                e = 65536 - (e * e + f * f);
                                shine = e <= 0 ? 0 : (e >> 8) * (e >> 8) >> 10;
                                shine = shine * bright[i + k] >> 9;
                            }
                            if (shine) {
                                int32_t c0 = (int32_t)(v >> 16) + shine * tint[0] * 3, c1 = (int32_t)w + shine * tint[1] * 3, c2 = (int32_t)(v & 65535u) + shine * tint[2] * 3;
                                v = (uint32_t)(c0 > 63472 ? 63472 : c0) << 16 | (uint32_t)(c2 > 63472 ? 63472 : c2);
                                w = (uint32_t)(c1 > 63472 ? 63472 : c1);
                            }
                            GRAIN_
                            v += lo * 65535u + 2047u;
                            v = DOT(v, w);
                            {
                                const uint32_t m_ = soft[i + k].of[beam];
                                v = made_of(v, m_ & 255u, m_ >> 8 & 255u, m_ >> 16);
                            }
                            *p = (uint16_t)v;
                            rb += d;
                            g += (uint32_t)dg;
                            if (big && k + 1 < m) {  /* (near by, two rows at a time) */
                                p += W;
                                k++;
                                *p = (uint16_t)v;
                                rb += d;
                                g += (uint32_t)dg;
                            }
                            continue;
                        }
                        if ((wx >> 18) & (wy >> 18) & 1 && (shine = M.maze.panel[(uint32_t)((wy >> 19) & (MZ / 2 - 1)) * (MZ / 2) + (uint32_t)((wx >> 19) & (MZ / 2 - 1))]) != 0) {
                            e = (wx >> 2 & 65535) - 32768;                 /* (from the middle of it) */
                            f = (wy >> 2 & 65535) - 32768;
                            e = ((21000 - (e < 0 ? -e : e)) * soft[i + k].x >> 8) + 128;
                            f = ((6800 - (f < 0 ? -f : f)) * soft[i + k].y >> 8) + 128;
                            e = e < 0 ? 0 : e > 256 ? 256 : e;
                            f = f < 0 ? 0 : f > 256 ? 256 : f;
                            shine = shine * bright[i + k] >> 4;
                            shine = (e * f >> 8) * shine >> 8;
                        }
                        if (shine) {
                            int32_t c0 = (int32_t)(v >> 16) + shine * tint[0], c1 = (int32_t)w + shine * tint[1], c2 = (int32_t)(v & 65535u) + shine * tint[2];
                            c0 = c0 > 63472 ? 63472 : c0;
                            c1 = c1 > 63472 ? 63472 : c1;
                            c2 = c2 > 63472 ? 63472 : c2;
                            v = (uint32_t)c0 << 16 | (uint32_t)c2;
                            w = (uint32_t)c1;
                        } else if (z < 3 * 1024) {
                            e = wx >> 2 & 32767;
                            f = wy >> 2 & 32767;
                            e = e > 16384 ? 32768 - e : e;
                            f = f > 16384 ? 32768 - f : f;
                            e = soft[i + k].line - (e < f ? e : f);
                            if (e > 0) {
                                e = e * soft[i + k].by >> 16;
                                e = e > 16 ? 16 : e;
                                v -= less * (uint32_t)e;
                                w -= lg * (uint32_t)e;
                            }
                        }
                        GRAIN_
                        v += lo * 65535u + 2047u;
                        *p = DOT(v, w);
                        rb += d;
                        g += (uint32_t)dg;
                    }
            }
#undef a
#undef b
            }
            i += m;
        }
        M.maze.last[x >> 1].cell = cell;
        for (i = 0; i < 3; i++) {
            M.maze.last[x >> 1].c[0][i] = (uint16_t)a[0][i];
            M.maze.last[x >> 1].c[1][i] = (uint16_t)a[1][i];
            M.maze.last[x >> 1].c[2][i] = (uint16_t)b[0][i];
            M.maze.last[x >> 1].c[3][i] = (uint16_t)b[1][i];
        }
    }
    if (sp == 4)
        for (i = 0; i < r; i++) {
            uint16_t *p = px + i * W;
            uint32_t a = p[0], c;
            for (x = 0; x < W - 4; x += 4, p += 4, a = c) {
                c = p[4];
                p[2] = (uint16_t)((a & c) + (((a ^ c) & 0xF7DEu) >> 1));
            }
            p[2] = (uint16_t)a;
        }
    old_walls(px, y0, r);
    for (i = 0; i < r; i++) {                        /* what is between two columns is between them */
        uint16_t *p = px + i * W;
        uint32_t a = p[0], c;
#define BETWEEN(k_) c = p[k_ + 2]; p[k_ + 1] = (uint16_t)((a & c) + (((a ^ c) & 0xF7DEu) >> 1)); a = c;
        for (x = 0; x < W - 8; x += 8, p += 8) {
            BETWEEN(0) BETWEEN(2) BETWEEN(4) BETWEEN(6)
        }
        BETWEEN(0) BETWEEN(2) BETWEEN(4)
#undef BETWEEN
        p[7] = (uint16_t)a;
    }
    for (x = 0; x < W; x++) {                        /* but where a wall ends each column has its own end of it, and the dot it ends in is part of each */
        const col_t *o = &M.maze.col[x];
        int32_t h = o->half, part = o->part >> 3, up_, k, e;
        if (x & (sp - 1) && x < W - sp + 1) {
            const int32_t le = -(x & (sp - 1)), ri = le + sp;
            int32_t h0 = o[le].half, h1 = o[ri].half, l0 = h0 < h1 ? h0 : h1, l1 = h0 < h1 ? h1 : h0;
            if (l1 - l0 >= 1 && l1 - l0 <= 40)
                for (up_ = l0; up_ < l1 && up_ < hor; up_++) {
                    int32_t ya = hor - 1 - up_ - y0, yb = hor + up_ - y0, from = (up_ < h) == (h0 > h1) ? le : ri;
                    if (ya >= 0 && ya < r)
                        px[ya * W + x] = px[ya * W + x + from];
                    if (yb >= 0 && yb < r)
                        px[yb * W + x] = px[yb * W + x + from];
                }
        }
        if (h < hor + 16) {
            int32_t ya = hor - 1 - h - y0, yb = hor + h - y0;
            if (h < hor && yb >= 0 && hor + (h * 7 >> 3) < y0 + r) {            /* a skirting board, where it meets the floor */
                e = ((h << 5) + part) * 7 >> 3;
                k = e >> 5;
                dim(px, r, x, hor + k - y0, (uint32_t)(32 - (e & 31)) * 13u >> 5);
                for (k++; k < h; k++)
                    dim(px, r, x, hor + k - y0, 13u);
            } else if (h >= hor && y0 + r > hor + 96)
                for (e = ((h << 5) + part) * 7 >> 3, k = e >> 5; k < hor; k++)
                    dim(px, r, x, hor + k - y0, k == e >> 5 ? (uint32_t)(32 - (e & 31)) * 13u >> 5 : 13u);
            /* the dot it ends in, and a line, above and below */
            if (ya >= 0 && ya + 1 < r)
                px[ya * W + x] = (uint16_t)mix565(px[ya * W + x], mix565(px[(ya + 1) * W + x], 0u, 20u), (uint32_t)part);
            else if (ya == r - 1)                    /* (the dot below it is in the next band) */
                dim(px, r, x, ya, (uint32_t)part * 20u >> 5);
            if (yb >= 1 && yb < r)
                px[yb * W + x] = (uint16_t)mix565(px[yb * W + x], mix565(px[(yb - 1) * W + x], 0u, 20u), (uint32_t)part);
            else if (!yb)
                dim(px, r, x, 0, (uint32_t)part * 20u >> 5);
            if (!o->ink) {
                k = h - 1 - (h >> 6);
                dim(px, r, x, hor - 1 - k - y0, (uint32_t)(32 - part) * 20u >> 5);
                dim(px, r, x, hor + k - y0, (uint32_t)(32 - part) * 20u >> 5);
                for (k++; k < h; k++) {
                    dim(px, r, x, hor - 1 - k - y0, 20u);
                    dim(px, r, x, hor + k - y0, 20u);
                }
            }
        }
    }
    for (n_ = 0; n_ < 2; n_++)                       /* (every other column, and then those between, which mostly are between) */
    for (x = n_; x < W; x += 2) {
        const col_t *o = &M.maze.col[x];
        int32_t up_, k, e;
        for (n = o->doors; n--;) {                   /* the wall over a doorway, and its underside: the further first */
            int32_t lo_ = 999, hi_ = -1, high = o->door[n].high, under = o->door[n].under, low = o->door[n].low, ph = o->door[n].phigh >> 3, pl = o->door[n].plow >> 3, pu = o->door[n].punder >> 3, l[3], a[3], c0[3], c1[3], kept = -1, th;
            up_ = hor - 1 - y0 < high ? hor - 1 - y0 : high;
            e = hor - y0 - r;                        /* (as low as this band goes) */
            e = e < under ? under : e;
            if (up_ < e)
                continue;
            if (n_ && x < W - 1 && o[-1].doors > n && o[1].doors > n && fm_fabsf(o[-1].at[n] - o[1].at[n]) < 0.5f) {
                hi_ = (o[-1].door[n].high < o[1].door[n].high ? o[-1].door[n].high : o[1].door[n].high) - 1;
                lo_ = (o[-1].door[n].low > o[1].door[n].low ? o[-1].door[n].low : o[1].door[n].low) + 2;
                hi_ = hi_ < high ? hi_ : high;
            }
            for (k = 0; k < 3; k++)
                l[k] = o->door[n].rgb[k] << 4;
            stepped(l, flat);
            for (; up_ >= e; up_--) {
                uint16_t *p = px + (hor - 1 - up_ - y0) * W + x;
                if (up_ < hi_ && up_ > lo_) {
                    const uint32_t a_ = p[-1], b_ = p[1];
                    *p = (uint16_t)((a_ & b_) + (((a_ ^ b_) & 0xF7DEu) >> 1));
                    continue;
                }
                {
                uint32_t v, w, f = (uint32_t)up_ & 7u;
                if (kept != up_ >> 3) {
                    kept = up_ >> 3;
                    across(a, (const int16_t (*)[3])&M.maze.air[kept][x >> 3], x & 7, SMOKE * 2 / 3, 3);
                    shade(c0, l, a, o->ink == 2u ? 68 : 205);
                    across(a, (const int16_t (*)[3])&M.maze.air[kept + 1][x >> 3], x & 7, SMOKE * 2 / 3, 3);
                    shade(c1, l, a, o->ink == 2u ? 68 : 205);
                    for (k = 0; k < 3; k++)
                        c1[k] = (c1[k] - c0[k]) >> 3;
                }
                GRAIN_
                v = (uint32_t)(c0[0] + c1[0] * (int32_t)f) << 16 | (uint32_t)(c0[2] + c1[2] * (int32_t)f);
                v += lo * 65535u + 2047u;
                w = (uint32_t)(c0[1] + c1[1] * (int32_t)f);
                v = DOT(v, w);
                if (o->old >> n & 1u)                /* oak round it, plaster over it, and a beam along the top */
                    v = up_ < low + 1 + (high * 3 >> 5) ? made_of(v, 14u, 9u, 6u) : up_ > high - (high * 3 >> 5) ? made_of(v, 9u, 6u, 5u) : made_of(v, 32u, 29u, 24u);
                if (up_ == high)
                    v = mix565(*p, mix565(v, 0u, 20u), (uint32_t)ph);
                else if (up_ == under && under < low)
                    v = mix565(mix565(v, 0u, 18u), *p, (uint32_t)pu);
                *p = (uint16_t)v;
                }
            }
            for (up_ = under + 1; up_ < low; up_++)
                dim(px, r, x, hor - 1 - up_ - y0, 18u);
            if (o->ink != 2u) {                      /* lines, along its top and along its lower edge */
                th = 1 + (high >> 6);
                for (k = high - th; k < high; k++)
                    dim(px, r, x, hor - 1 - k - y0, k == high - th ? (uint32_t)(32 - ph) * 20u >> 5 : 20u);
                th = 1 + (low >> 6);
                for (k = low > under ? low : under + 1; k <= low + th; k++)
                    dim(px, r, x, hor - 1 - k - y0, k == low ? 18u + ((uint32_t)(32 - pl) * 3u >> 5) : k == low + th ? (uint32_t)pl * 20u >> 5 : 20u);
            }
        }
    }
    picture_band(px, (int32_t)y0, r);
    candle_band(px, y0, r);
    for (n = 0; n < (int32_t)NODD; n++) {
        for (x = M.maze.odd[n].from; x < M.maze.odd[n].to; x++)
            odd_draw(px, x, y0, r, &M.maze.odd[n], ((float)x + 0.5f - WF * 0.5f) / K.foc, flat);
        if (M.maze.odd[n].to > M.maze.odd[n].from && M.maze.odd[n].kind >= 8u)
            round_draw(px, y0, r, &M.maze.odd[n], flat);
    }
    {                                                /* (the screen takes its bytes the other way round: two dots at a time) */
        typedef uint32_t __attribute__((may_alias)) two;
        two *p = (two *)(void *)px;
#define TURN(k_) p[k_] = (p[k_] >> 8 & 0x00FF00FFu) | (p[k_] & 0x00FF00FFu) << 8;
        for (i = r * W / 8; i; i--, p += 4) {
            TURN(0) TURN(1) TURN(2) TURN(3)
        }
#undef TURN
    }
    /* what shines, and who stands there */
    for (i = 0; i < r; i++) {
        const uint32_t *w = (const uint32_t *)(const void *)(fb + ((int32_t)y0 + i) * W);
        int32_t c;
        for (c = 0; c < W / 4; c += 4)
            if (w[c] | w[c + 1] | w[c + 2] | w[c + 3])
                for (x = c * 4; x < c * 4 + 16; x++) {
                    uint32_t ov = fb[((int32_t)y0 + i) * W + x], id = ov >> 5, was = swap(px[i * W + x]);
                    int32_t st = (int32_t)(ov & 15u), v[3], up_ = (int32_t)y0 + i >= hor ? (int32_t)y0 + i - hor : hor - 1 - (int32_t)y0 - i;
                    if (!st || !id)
                        continue;
                    v[0] = (int32_t)(was >> 11) << 3;
                    v[1] = (int32_t)(was >> 5 & 63u) << 2;
                    v[2] = (int32_t)(was & 31u) << 3;
                    if (id == 7u)                    /* somebody: black */
                        for (n = 0; n < 3; n++)
                            v[n] = v[n] * (15 - st) >> 4;
                    else {                           /* the neon: its colour at the edge, nearly white inside; in the wet, only its colour, where it is wet */
                        if (ov & 16u) {
                            const col_t *o = &M.maze.col[x];
                            float cam = ((float)x + 0.5f - WF * 0.5f) / K.foc, d = (float)row[i] * (1.0f / 4096.0f);
                                                        if (up_ < o->half)
                                continue;
                            if (noise8((int32_t)((K.mx + d * (K.cs - K.sn * cam)) * 65536.0f), (int32_t)((K.my + d * (K.sn + K.cs * cam)) * 65536.0f)) < (int32_t)POOL)
                                continue;
                            st = st >> 1;
                        }
                        for (n = 0; n < 3; n++)
                            v[n] += (K.core[id - 1u][n] * st >> 4) + (ov & 16u || st < 9 ? 0 : (st - 8) * K.whiten >> 7);
                    }
                    for (n = 0; n < 3; n++)
                        v[n] = v[n] > 255 ? 255 : v[n];
                    px[i * W + x] = (uint16_t)swap((uint32_t)(v[0] >> 3) << 11 | (uint32_t)(v[1] >> 2) << 5 | (uint32_t)(v[2] >> 3));
                }
    }
}

/* ------------------------------------------------------------------- RAIN --- */
/* Water, seen from above, in the dark, and paint falling into it. Each note is a drop, where the note fell: a low one is heavy, and its rings
 * are wide; a high one small. The water is water (the wave equation, on a grid): rings go through one another, add where they meet, and leave at the
 * edges. The paint does what paint does on water: a drop spreads, and what was there makes room, so nothing is painted over, only pushed out, thinner
 * and thinner, round the new one (it is how paper is marbled); and a slow current draws it all into tongues and folds until it is mixed. One in
 * five or so is clear water. (The owner's: "neon colours in the water", "like neon paint dripping in and mixing and spreading") */
typedef int16_t __attribute__((may_alias)) h16;
#define WATER(k) ((h16 *)(void *)fb + (k) * RG * RG)
static const uint8_t PAINT[8][3] = {{255, 12, 120}, {0, 164, 206}, {58, 176, 14}, {136, 26, 255}, {238, 78, 0}, {255, 58, 44}, {20, 66, 255}, {236, 26, 206}};      /* (no yellow, and green and cyan are held back: at full strength they are so much the brightest that a ring going through them flickers) */
static const uint8_t CLEAR[3] = {0, 0, 0};
static uint32_t hue_of(uint32_t c) { return (K.hues + c % 5u * (1u + (K.hues >> 3 & 1u) * 2u)) & 7u; }      /* the shell's five */
static COLD_FN void rain_born(void)
{
    uint32_t i;
    for (i = 0; i < NDROP; i++)
        M.rain.drop[i].left = 0u;
    for (i = 0; i < 4u; i++)
        K.curl[i] = unit();
    K.hues = rnd() >> 8;
    K.gap = 0.8f;
    K.step = K.shower = K.stir = 0.0f;
    M.rain.at = 0;
    M.rain.have = -9;
    K.flip = 0u;
    for (i = 0; i < 18u; i++) {                      /* it has been going on a while: eighteen drops, one after another */
        M.rain.was[i][0] = (float)DG * unit();
        M.rain.was[i][1] = (float)DG * unit();
        M.rain.was[i][2] = span_(5.0f, 19.0f);
        M.rain.was[i][2] *= M.rain.was[i][2];
        M.rain.wash[i] = (uint8_t)(i % 3u == 2u ? 8u : hue_of(rnd() >> 9));
    }
    K.make = DG;
}
static COLD_FN void rain_make(int32_t from, int32_t to)            /* (so many rows of it; every other dot, and the others are between) */
{
    int32_t x, y;
    uint32_t k, c;
    for (y = from; y < to; y++) {
        uint8_t *o = M.rain.dye[y];
        for (x = 0; x < DG; x += 2) {
            float px = (float)x, py = (float)y;
            const uint8_t *q = 0;
            for (k = 18u; k-- && !q;) {              /* (back through them: where was this dot before the last fell?) */
                float dx = px - M.rain.was[k][0], dy = py - M.rain.was[k][1], r2 = dx * dx + dy * dy;
                if (r2 < M.rain.was[k][2])
                    q = M.rain.wash[k] > 7u ? CLEAR : PAINT[M.rain.wash[k]];
                else {
                    r2 = fm_sqrtf(1.0f - M.rain.was[k][2] / r2);
                    px = M.rain.was[k][0] + dx * r2;
                    py = M.rain.was[k][1] + dy * r2;
                }
            }
            for (c = 0; c < 3u; c++) {
                o[x * 3 + (int32_t)c] = o[x * 3 + 3 + (int32_t)c] = q ? q[c] : 0u;
                if (x)
                    o[x * 3 - 3 + (int32_t)c] = (uint8_t)((o[x * 3 - 6 + (int32_t)c] + o[x * 3 + (int32_t)c]) >> 1);
            }
        }
    }
}
/* One falls. big 0..1; x, y in cells */
static void drop_new(float x, float y, float big)
{
    uint32_t i;
    for (i = 0; i < NDROP; i++)
        if (!M.rain.drop[i].left) {
            M.rain.drop[i].x = fm_clampf(x, 5.0f, (float)RG - 6.0f);
            M.rain.drop[i].y = fm_clampf(y, 5.0f, (float)RG - 6.0f);
            M.rain.drop[i].r = 1.7f + 2.3f * big;
            M.rain.drop[i].a = 0.35f + 0.65f * big;
            M.rain.drop[i].f = 1.75f - 0.85f * big;       /* (rings a second: how far apart they are) */
            M.rain.drop[i].t = -0.34f;
            {                                        /* its colour: one of the shell's five, not the last one's; or clear */
                uint32_t c;
                do c = (rnd() >> 9) % 5u; while (c == K.hue_was);
                K.hue_was = c;
                M.rain.drop[i].hue = (uint8_t)(unit() < 0.14f ? 8u : hue_of(c));
                M.rain.drop[i].wet = 0.0f;
                M.rain.drop[i].load = (170.0f + 900.0f * big) * span_(0.7f, 1.2f);
            }
            M.rain.drop[i].left = big > 0.35f && unit() < 0.7f ? 2u : 1u;       /* (a heavy one throws up another, small) */
            return;
        }
}
static void rain_step(void)                          /* the water, a thirtieth of a second on */
{
    h16 *h = WATER(K.flip), *w = WATER(K.flip ^ 1u);          /* now; and before, which becomes next */
    int32_t x, y, i;
    for (y = 1; y < RG - 1; y++) {
        const h16 *p = h + y * RG;
        h16 *o = w + y * RG;
        for (x = 1; x < RG - 1; x++) {
            int32_t c = p[x], v = c - o[x], lap = p[x - 1] + p[x + 1] + p[x - RG] + p[x + RG] - 4 * c;
            c += v - ((v * 3 + 128) >> 8) + ((lap * 92 + 128) >> 8) - ((c + 256) >> 9);
            o[x] = (h16)clamp_(c, -30000, 30000);
        }
    }
    for (i = 0; i < RG; i++) {                       /* the edges let it out: nothing comes back from them (Mur's) */
        int32_t a = i * RG, b = a + RG - 1, c = i, d = (RG - 1) * RG + i;
        w[a] = (h16)(h[a + 1] - ((w[a + 1] - h[a]) * 64 >> 8));
        w[b] = (h16)(h[b - 1] - ((w[b - 1] - h[b]) * 64 >> 8));
        w[c] = (h16)(h[c + RG] - ((w[c + RG] - h[c]) * 64 >> 8));
        w[d] = (h16)(h[d - RG] - ((w[d - RG] - h[d]) * 64 >> 8));
    }
    K.flip ^= 1u;
    h = w;
    for (i = 0; i < (int32_t)NDROP; i++) {           /* where one went in, the water goes down and up a while */
        float r = M.rain.drop[i].r, push;
        if (!M.rain.drop[i].left || M.rain.drop[i].t < 0.0f)
            continue;
        push = -1000.0f * M.rain.drop[i].a * sine(M.rain.drop[i].f * M.rain.drop[i].t) * fm_expf(-M.rain.drop[i].t * 1.15f) * fm_minf(1.0f, M.rain.drop[i].t * 8.0f);
        for (y = (int32_t)(M.rain.drop[i].y - 2.2f * r); y <= (int32_t)(M.rain.drop[i].y + 2.2f * r) + 1; y++)
            for (x = (int32_t)(M.rain.drop[i].x - 2.2f * r); x <= (int32_t)(M.rain.drop[i].x + 2.2f * r) + 1; x++) {
                float dx = (float)x - M.rain.drop[i].x, dy = (float)y - M.rain.drop[i].y, q = (dx * dx + dy * dy) / (r * r);
                if (x < 1 || y < 1 || x >= RG - 1 || y >= RG - 1 || q > 4.5f)
                    continue;
                h[y * RG + x] = (h16)clamp_(h[y * RG + x] + (int32_t)(push * fm_expf(-q)), -30000, 30000);
            }
    }
}
/* The paint, a tenth of a second or so on: every dot of it is taken from where the current, and the drops that are spreading, have brought it from.
 * In place: the rows still to be read are kept aside. Half of it in each frame (it was all of it in every other one, and that took three times as long as the next: a stutter),
 * and where no drop is near, how far it has come is worked out every fourth dot and is between them elsewhere */
#define PART (DG / 2)
static void stir_to(float x, float y, uint32_t m, float *sx, float *sy)         /* (where the spreading drops have brought it from) */
{
    uint32_t i;
    for (i = 0; i < m; i++) {
        const float dx = x - M.rain.in[i].x, dy = y - M.rain.in[i].y, r2 = dx * dx + dy * dy;
        float q;
        if (r2 > M.rain.in[i].more * 900.0f)
            continue;
        q = fm_sqrtf(fm_maxf(0.0f, 1.0f - M.rain.in[i].more / fm_maxf(r2, 1e-3f)));
        x = M.rain.in[i].x + dx * q;
        y = M.rain.in[i].y + dy * q;
    }
    *sx = x;
    *sy = y;
}
static inline void stir_dot(uint8_t *o, int32_t u, int32_t w, int32_t dither)           /* its colour there, in 256ths of a dot */
{
    const int32_t ix = u >> 8, iy = w >> 8, a = u & 255, b = w & 255;
    const uint8_t *p = M.rain.keep[(iy + DROWS / 2) % DROWS] + ix * 3, *q = M.rain.keep[(iy + 1 + DROWS / 2) % DROWS] + ix * 3;
    const int32_t f11 = a * b, f01 = a * 256 - f11, f10 = b * 256 - f11, f00 = 65536 - f01 - f10 - f11;
    o[0] = (uint8_t)((p[0] * f00 + p[3] * f01 + q[0] * f10 + q[3] * f11 + dither) >> 16);
    o[1] = (uint8_t)((p[1] * f00 + p[4] * f01 + q[1] * f10 + q[4] * f11 + dither) >> 16);
    o[2] = (uint8_t)((p[2] * f00 + p[5] * f01 + q[2] * f10 + q[5] * f11 + dither) >> 16);
}
static OWN_FN void rain_stir(float dt, int32_t from)
{
    int32_t x, y, k, c;
    uint32_t i, m = M.rain.nin;
    float vx[18], vy[18];
    if (!from) {
        m = 0;
        M.rain.amp = dt * 4.6f;
        for (i = 0; i < NDROP; i++)                  /* who is spreading, and by how much */
            if ((M.rain.drop[i].t >= 0.0f || M.rain.drop[i].wet > 0.0f) && M.rain.drop[i].wet < 0.985f && M.rain.drop[i].left) {
                float was = M.rain.drop[i].wet;
                M.rain.drop[i].wet += (1.0f - was) * fm_minf(1.0f, dt * 0.95f);
                M.rain.in[m].x = M.rain.drop[i].x * ((float)DG / (float)RG);
                M.rain.in[m].y = M.rain.drop[i].y * ((float)DG / (float)RG);
                M.rain.in[m].more = (M.rain.drop[i].wet - was) * M.rain.drop[i].load * (1.0f / 3.1416f);
                M.rain.in[m].reach = 3.0f * fm_sqrtf(M.rain.in[m].more) + 5.0f;
                M.rain.in[m++].ink = M.rain.drop[i].hue > 7u ? CLEAR : PAINT[M.rain.drop[i].hue];
            }
        M.rain.nin = m;
        for (y = 0; y < DROWS; y++)                  /* (rows above the first are the first) */
            for (x = 0; x < DG * 3; x++)
                M.rain.keep[y][x] = M.rain.dye[y < DROWS / 2 ? 0 : y - DROWS / 2 < DG ? y - DROWS / 2 : DG - 1][x];
    }
    for (y = from; y < from + PART; y++) {
        const float fy = (float)y * (1.0f / (float)DG), y0 = fm_maxf(0.0f, (float)(y - DROWS / 2)), y1 = fm_minf((float)DG - 1.01f, (float)(y + DROWS / 2 - 1) - 0.01f);
        float ax, ay, bx = 0.0f, by = 0.0f;
        uint32_t near_ = 0u;
        /* keep holds rows y - DROWS/2 .. y + DROWS/2 - 1, round and round */
        for (k = 0; k < 17; k++) {                   /* the current: four long waves of it, each its own way (across each, so it neither gathers nor thins) */
            static const float RUN[4][3] = {{0.83f, 0.42f, 1.0f}, {-0.55f, 1.02f, 0.9f}, {1.35f, -1.22f, 0.55f}, {0.62f, 1.95f, 0.50f}};
            float fx = (float)k * (1.0f / 14.5f);
            vx[k] = vy[k] = 0.0f;
            for (i = 0; i < 4u; i++) {
                float q = M.rain.amp * RUN[i][2] * sine(fx * RUN[i][0] + fy * RUN[i][1] + K.curl[i]);
                vx[k] += q * RUN[i][1];
                vy[k] -= q * RUN[i][0];
            }
        }
        for (i = 0; i < m; i++)                      /* which fours of it are near a drop: there each dot is found by itself */
            if (fm_fabsf((float)y - M.rain.in[i].y) < M.rain.in[i].reach) {
                const int32_t a = clamp_((int32_t)(M.rain.in[i].x - M.rain.in[i].reach) >> 2, 0, DG / 4 - 1), b = clamp_((int32_t)(M.rain.in[i].x + M.rain.in[i].reach) >> 2, 0, DG / 4 - 1);
                for (k = a; k <= b; k++)
                    near_ |= 1u << k;
            }
#define CAME(x_, sx_, sy_) do { const int32_t k_ = (x_) >> 3; const float f_ = (float)((x_) & 7) * 0.125f; stir_to((float)(x_) - vx[k_] - (vx[k_ + 1] - vx[k_]) * f_, (float)y - vy[k_] - (vy[k_ + 1] - vy[k_]) * f_, m, &(sx_), &(sy_)); } while (0)
        for (x = 0; x < DG; x += 4) {
            uint8_t *o = M.rain.dye[y] + x * 3;
            if (near_ >> (x >> 2) & 1u) {
                for (c = 0; c < 4; c++, o += 3) {
                    const int32_t k_ = x >> 3;
                    const float f_ = (float)((x + c) & 7) * 0.125f;
                    float sx = (float)(x + c) - vx[k_] - (vx[k_ + 1] - vx[k_]) * f_, sy = (float)y - vy[k_] - (vy[k_ + 1] - vy[k_]) * f_;
                    const uint8_t *ink_ = 0;
                    for (i = 0; i < m; i++) {
                        const float dx = sx - M.rain.in[i].x, dy = sy - M.rain.in[i].y, r2 = dx * dx + dy * dy;
                        float q;
                        if (r2 < M.rain.in[i].more) {
                            ink_ = M.rain.in[i].ink;
                            break;
                        }
                        if (r2 > M.rain.in[i].more * 900.0f)
                            continue;
                        q = fm_sqrtf(1.0f - M.rain.in[i].more / r2);
                        sx = M.rain.in[i].x + dx * q;
                        sy = M.rain.in[i].y + dy * q;
                    }
                    if (ink_) {
                        o[0] = ink_[0];
                        o[1] = ink_[1];
                        o[2] = ink_[2];
                    } else
                        stir_dot(o, (int32_t)(fm_clampf(sx, 0.0f, (float)DG - 1.01f) * 256.0f), (int32_t)(fm_clampf(sy, y0, y1) * 256.0f), (int32_t)(rnd() >> 16));
                }
                near_ |= x + 4 < DG && !(near_ >> ((x >> 2) + 1) & 1u) ? 0x80000000u : 0u;       /* (the next four begin afresh) */
                continue;
            }
            if (!x || near_ >> 31) {
                CAME(x, ax, ay);
                near_ &= 0x7FFFFFFFu;
            } else {
                ax = bx;
                ay = by;
            }
            CAME(x + 4, bx, by);
            {
                int32_t u = (int32_t)(ax * 256.0f) + 65536, w = (int32_t)(ay * 256.0f) + 65536;
                const int32_t du = ((int32_t)(bx * 256.0f) + 65536 - u) >> 2, dw = ((int32_t)(by * 256.0f) + 65536 - w) >> 2, lo = (int32_t)(y0 * 256.0f), hi = (int32_t)(y1 * 256.0f);
                uint32_t r = rnd();
                for (c = 0; c < 4; c++, u += du, w += dw, o += 3, r = r >> 8 | r << 24)
                    stir_dot(o, clamp_(u - 65536, 0, (DG - 1) * 256 - 3), clamp_(w - 65536, lo, hi), (int32_t)(r & 0xFFFFu));
            }
        }
#undef CAME
        k = y + DROWS / 2;                           /* the next one down is read, before it is written over */
        for (x = 0; x < DG * 3; x++)
            M.rain.keep[(k + DROWS / 2) % DROWS][x] = M.rain.dye[k < DG ? k : DG - 1][x];
    }
}
static OWN_FN void rain(const view_t *v, float dt)
{
    mark_t m;
    uint32_t i, n;
    float pace = fm_clampf(0.65f + 0.35f * v->pace, 0.75f, 1.3f);
    K.gap -= dt;
    while (snail_mark(&m))
        if (K.gap < 0.0f || (K.shower > 0.0f && K.gap < 0.45f)) {
            float big = fm_clampf(0.5f - (float)m.y * (1.0f / 170.0f), 0.0f, 1.0f);
            drop_new((float)RG * (0.5f + (float)m.x * (0.46f / 126.0f)), (float)RG * (0.5f - 0.18f * (float)m.y * (1.0f / 126.0f) + 0.40f * both() * 0.8f), big);
            K.gap = span_(0.55f, 1.3f);
        }
    if (K.gap < -1.6f) {                             /* no note for a while: one by itself */
        drop_new((float)RG * unit(), (float)RG * unit(), unit() * unit());
        K.gap = snail_playing() ? span_(-0.6f, 1.2f) : span_(0.5f, 4.0f);
    }
    if (v->burst != K.burst)
        K.shower = 5.0f;
    K.burst = v->burst;
    K.shower = fm_maxf(0.0f, K.shower - dt);
    K.curl[0] += dt * 0.007f;
    K.curl[1] -= dt * 0.009f;
    K.curl[2] += dt * 0.013f;
    K.curl[3] += dt * 0.011f;
    K.stir += dt * pace;
    if (!M.rain.at) {                                /* (it takes two frames; then again, for as long as those were) */
        M.rain.lasts = fm_minf(K.stir, 0.2f) * (0.6f + 0.6f * K.tide + 0.2f * v->vol);
        K.stir = 0.0f;
    }
    rain_stir(M.rain.lasts, M.rain.at);
    M.rain.at = (M.rain.at + PART) % DG;
    K.step = fm_minf(K.step + dt * pace * 30.0f, 4.0f);
    for (n = 0; K.step >= 1.0f; K.step -= 1.0f, n++)
        rain_step();
    for (i = 0; i < NDROP; i++)
        if (M.rain.drop[i].left) {
            M.rain.drop[i].t += (float)n * (1.0f / 30.0f);
            if (M.rain.drop[i].t > (M.rain.drop[i].left > 1u ? 0.55f : 3.2f)) {
                M.rain.drop[i].left--;
                M.rain.drop[i].t = -0.30f;
                M.rain.drop[i].r = 1.6f;
                M.rain.drop[i].a *= 0.4f;
                M.rain.drop[i].f = 1.7f;
            }
        }
}
/* It is drawn as the screen takes it: the paint, seen through a surface that leans this way and that, and the light on that surface. One row of it,
 * a colour to each cell of the water */
static void rain_row(uint32_t *o, int32_t cy, int32_t bright, const uint8_t *own)
{
    const h16 *h = WATER(K.flip) + clamp_(cy, 1, RG - 2) * RG;
    int32_t x, wy = clamp_(cy, 0, RG - 1) * 2 * (DG - 1) * 256 / W;
    const int32_t calm = 240 * bright >> 8;
    for (x = 0; x < RG; x++, o++) {
        int32_t q_ = x < 1 ? 1 : x > RG - 2 ? RG - 2 : x, gx = (h[q_ + 1] - h[q_ - 1]) >> 1, gy = (h[q_ + RG] - h[q_ - RG]) >> 1, u, w, lit, c0, c1, c2, up_, shine, bare, k, f00, f01, f10, f11;
        const uint8_t *p, *q;
        u = clamp_(x * (2 * (DG - 1) * 256 / W) + clamp_(gx * 7 >> 2, -560, 560), 0, (DG - 1) * 256 - 1);                /* where in the paint it looks */
        w = clamp_(wy + clamp_(gy * 7 >> 2, -560, 560), 0, (DG - 1) * 256 - 1);
        p = M.rain.dye[w >> 8] + (u >> 8) * 3;
        q = p + DG * 3;
        u = (u & 255) >> 2;
        w = (w & 255) >> 2;
        f11 = u * w;
        f01 = u * 64 - f11;
        f10 = w * 64 - f11;
        f00 = 4096 - f01 - f10 - f11;
        c0 = (p[0] * f00 + p[3] * f01 + q[0] * f10 + q[3] * f11) >> 12;
        c1 = (p[1] * f00 + p[4] * f01 + q[1] * f10 + q[4] * f11) >> 12;
        c2 = (p[2] * f00 + p[5] * f01 + q[2] * f10 + q[5] * f11) >> 12;
        lit = gx * 5 + gy * 7;
        if ((uint32_t)(lit + 23) < 47u) {                          /* still water, which most of it is: only the paint */
            bare = 255 - (c0 > c1 ? (c0 > c2 ? c0 : c2) : (c1 > c2 ? c1 : c2));
            k = (c0 + c1 + c2) * 43 >> 7;
            *o = (uint32_t)clamp_(((c0 + ((c0 - k) >> 1)) * calm >> 8) + (5 * bright >> 8), 0, 246) << 22 | (uint32_t)clamp_(((c1 + ((c1 - k) >> 1)) * calm >> 8) + (6 * bright >> 8), 0, 246) << 11
                | (uint32_t)clamp_(((c2 + ((c2 - k) >> 1)) * calm >> 8) + (((bare >> 5) + 9) * bright >> 8), 0, 246);
            continue;
        }
        lit = lit * 150 / ((lit < 0 ? -lit : lit) + 3600);         /* the flank towards the light, and away */
        up_ = c1 * 2 + c0;                                         /* (the brighter the paint, the less a ring shows in it: or it would flicker) */
        up_ = (240 + lit * (320 - (up_ > 420 ? 210 : up_ >> 1)) / 256) * bright >> 8;
        k = (c0 + c1 + c2) * 43 >> 7;                              /* mixed paint goes grey: this one doesn't */
        bare = 255 - (c0 > c1 ? (c0 > c2 ? c0 : c2) : (c1 > c2 ? c1 : c2));
        shine = lit > 0 ? (lit * lit >> 8) : 0;
        gx = lit > 0 ? lit * bare >> 8 : 0;                        /* bare water takes the light in the shell's own colour */
        *o = (uint32_t)clamp_(((c0 + ((c0 - k) >> 1)) * up_ >> 8) + ((shine + (gx * own[0] >> 8) + 5) * bright >> 8), 0, 246) << 22
            | (uint32_t)clamp_(((c1 + ((c1 - k) >> 1)) * up_ >> 8) + ((shine + (gx * own[1] >> 8) + 6) * bright >> 8), 0, 246) << 11
            | (uint32_t)clamp_(((c2 + ((c2 - k) >> 1)) * up_ >> 8) + ((shine + (gx * own[2] >> 8) + (bare >> 5) + 9) * bright >> 8), 0, 246);
    }
    *o = o[-1];
}
static OWN_FN void rain_band(uint16_t *px, uint32_t y0, uint32_t rows)
{
    int32_t x, y, have = y0 ? M.rain.have : -9, bright = (int32_t)(K.lit * 200.0f);          /* (the row that the band before ended with is there still) */
    const uint8_t *own = PAINT[hue_of(1u)];
    uint32_t i;
    for (y = (int32_t)y0; y < (int32_t)(y0 + rows); y++) {
        int32_t cy = y >> 1;
        const uint32_t *up_, *dn;
        if (cy != have) {                                       /* (the rows either side: one of them is there from before) */
            if (cy != have + 1)
                rain_row(M.rain.row[cy & 1], cy, bright, own);
            rain_row(M.rain.row[(cy + 1) & 1], cy + 1, bright, own);
            have = cy;
        }
        up_ = M.rain.row[cy & 1];
        dn = y & 1 ? M.rain.row[(cy + 1) & 1] : up_;
        {
            uint32_t e = up_[0] + dn[0], g = (uint32_t)y * 668265263u;
            for (x = 0; x < W; x += 2) {                        /* red, green and blue at once, eleven bits to each */
                const uint32_t f = up_[(x >> 1) + 1] + dn[(x >> 1) + 1];
                uint32_t q, h = g ^ g >> 13;
                h *= 1274126177u;                               /* (a grain, always the same: the screen has few shades this dark) */
                g += 749522786u;
                q = e + ((h >> 30) + 1u) * 0x00800802u;
                q = q >> 26 << 11 | (q >> 14 & 63u) << 5 | (q >> 4 & 31u);
                px[x] = (uint16_t)swap(q);
                q = e + f + ((h >> 25 & 3u) + 1u) * 0x01001004u;
                q = q >> 27 << 11 | (q >> 15 & 63u) << 5 | (q >> 5 & 31u);
                px[x + 1] = (uint16_t)swap(q);
                e = f;
            }
        }
        for (i = 0; i < NDROP; i++)                             /* the drops themselves, falling away from the eye: wide and faint, then small and bright */
            if (M.rain.drop[i].left && M.rain.drop[i].t < 0.0f) {
                float near_ = M.rain.drop[i].t * (-1.0f / 0.34f), rad = 1.6f + (3.0f + 3.0f * M.rain.drop[i].a) * near_, dy = (float)y - 2.0f * M.rain.drop[i].y, c = rad * rad - dy * dy;
                if (c > 0.0f) {
                    int32_t half = (int32_t)fm_sqrtf(c), mid = (int32_t)(2.0f * M.rain.drop[i].x), on = 80 + (int32_t)(130.0f * (1.0f - near_));
                    const uint8_t *n = PAINT[M.rain.drop[i].hue & 7u];
                    int32_t clear = M.rain.drop[i].hue > 7u;
                    for (x = clamp_(mid - half, 0, W - 1); x <= clamp_(mid + half, 0, W - 1); x++) {
                        int32_t t = on - (int32_t)(0.36f * (float)on / rad * ((float)(x - mid) + dy)), a = clamp_(((clear ? 120 : n[0]) + 24) * t >> 8, 0, 255), b = clamp_(((clear ? 150 : n[1]) + 24) * t >> 8, 0, 255), e = clamp_(((clear ? 170 : n[2]) + 24) * t >> 8, 0, 255);
                        px[x] = (uint16_t)swap((uint32_t)(a * bright >> 11) << 11 | (uint32_t)(b * bright >> 10) << 5 | (uint32_t)(e * bright >> 11));
                    }
                }
            }
        px += W;
    }
    M.rain.have = have;
}

#include "wood.h"
#include "sunken.h"
#include "aloft.h"
#include "tiles.h"
#include "watch.h"
#include "rush.h"
#include "lift.h"
#include "shore.h"
#include "plates.h"
#include "leaf.h"
#include "book.h"
#include "tube.h"
#include "void.h"
#include "story.h"
/* ----------------------------------------------------------------- outside --- */
uint32_t look_world(uint32_t seed)                  /* (the lids are the owner's favourite) */
{
    static const uint8_t DEAL[16] = {W_LIDS, W_LIDS, W_LIDS, W_LIDS, W_LIDS, W_RAIN, W_RAIN, W_RAIN, W_WOOD, W_WOOD, W_WOOD, W_MAZE, W_MAZE, W_MAZE, W_TRAILS, W_SAND};
    if ((seed * 2246822519u >> 11) % 6u == 0u)       /* (one in six; the rest as they always were, so that a shell that is kept keeps its picture, mostly) */
        return W_SUNKEN;
    if ((seed * 3266489917u >> 12) % 6u == 0u)
        return W_ALOFT;
    if ((seed * 374761393u >> 12) % 6u == 0u)
        return W_TILES;
    if ((seed * 668265263u >> 12) % 7u == 0u)
        return W_WATCH;
    if ((seed * 1103515245u >> 12) % 11u == 0u)
        return W_RUSH;
    if ((seed * 1597334677u >> 12) % 9u == 0u)
        return W_TUBE;
    if ((seed * 2869860233u >> 12) % 10u == 0u)
        return W_VOID;
    if ((seed * 2246822519u >> 12) % 9u == 0u)
        return W_LIFT;
    if ((seed * 3432918353u >> 12) % 9u == 0u)
        return W_SHORE;
    if ((seed * 2654435789u >> 12) % 9u == 0u)
        return W_BOOK;
    if (DEAL[((seed * 2654435769u) >> 13) & 15u] == W_MAZE && seed >> 9 & 1u)
        return W_HOUSE;
    return DEAL[((seed * 2654435769u) >> 13) & 15u];
}

static uint32_t wanted(uint32_t seed) { return F.open > 0.0f ? (uint32_t)W_BOOK : F.on || F.stay ? F.world : K.pick >= 0 ? (uint32_t)K.pick : look_world(seed); }
static COLD_FN void born(uint32_t seed)
{
    uint32_t i;
    if (F.on && K.world == W_WATCH && K.seed == seed && K.seed == seed && F.scout != 2u)
        watch_keep();
    if (K.seed != seed) {
        if (K.seed)
            F.open = 0.0f;                           /* (REC, while it was still opening: on with it) */
        F.kept.ok = 0u;
        F.over = 0u;
        F.phase = F_LIVE;
        F.count = F.ring = F.met = F.now = 0u;
        F.g = F.linger = F.strong = F.to = 0.0f;
        F.back = F.was[0] = F.was[1] = F.was[2] = 99u;
        F.world = F.on && F.cover ? (uint32_t)W_BOOK : F.want ? F.want - 1u : look_world(seed);
        F.want = 0u;
        F.stay = 0u;
        F.left = 45.0f;
        F.quick = F.scout = F.alike = F.redo.own = 0u;
        ahead.ok = 0u;
        still_cap = 0u;
        if (F.on && F.cover) {                       /* (switched on: but what the book leads to first) */
            K.rng = seed * 747796405u | 1u;
            rnd();
            do
                F.world = (rnd() >> 9) % NWORLD;
            while (ahead_not(F.world) || ahead_slow(F.world));
            F.host = W_BOOK;
            F.scout = 1u;
            F.phase = F_DARK;
            F.quick = 1u;
            F.t = 0.0f;
        }
    }
    F.frames = 0u;
    F.since = 0.0f;
    if (F.redo.own) {                                /* somewhere that has been made before: the same again */
        paper_at = (uint8_t)F.redo.paper;
        K.w_sea = F.redo.sea;
    } else
        F.redo.own = (seed * 747796405u ^ F.count * 2654435769u) | 1u;
    F.here.own = F.redo.own;
    F.here.paper = paper_at;
    F.here.sea = K.w_sea;
    F.redo.own = 0u;
    K.fresh = 3.0f;
    K.seed = seed;
    K.world = wanted(seed);
    K.own = K.rng = F.here.own;
    K.make = 0;
    F.pic = -1;
    F.pic_t = 14.0f;
    for (i = 0; i < 4u; i++)
        rnd();
    K.inks = (rnd() >> 9) % NINK;
    K.ink_to = (K.inks + 1u + (K.own >> 5) % (NINK - 1u)) % NINK;
    K.ink_f = 0.0f;
    K.ink_t = 20.0f;
    K.whiten = 0;
    K.row = 0;
    K.dry = K.t = 0.0f;
    for (i = 0; i < NSNAIL; i++) {
        K.s[i].x = WF * (0.5f + 0.42f * both());
        K.s[i].y = WF * (0.5f + 0.42f * both());
        K.s[i].h = unit();
        K.s[i].turn = K.s[i].sat = K.s[i].w = K.s[i].v = K.s[i].gone = 0.0f;
        if (K.world == W_TRAILS)
            M.cap[i].w = M.cap[i].h = 0;
    }
    wipe();
    if (K.world == W_SAND) sand_born();
    else if (K.world == W_LIDS) lids_born();
    else if (MAZY(K.world)) maze_born();
    else if (K.world == W_RAIN) rain_born();
    else if (K.world == W_WOOD) wood_born();
    else if (K.world == W_SUNKEN) sunken_born();
    else if (K.world == W_ALOFT) aloft_born();
    else if (K.world == W_TILES) tiles_born();
    else if (K.world == W_WATCH) watch_born();
    else if (K.world == W_RUSH) rush_born();
    else if (K.world == W_TUBE) tube_born();
    else if (K.world == W_VOID) void_born();
    else if (K.world == W_LIFT) lift_born();
    else if (K.world == W_SHORE) shore_born();
    else if (K.world == W_BOOK) book_born();
    if (!MAZY(K.world))                           /* (the drowned city says where its own are, each frame) */
        for (i = 0; i < NPLACE; i++)                 /* (nothing stands anywhere but in the maze) */
            snail_place(i, 0.0f, 0.0f, -1.0f);
}
void look_init(void)
{
    K.seed = 0;
    K.rng = 1u;
    F.back = 99u;
    F.pic = -1;
    if (F.shade <= 0.0f && F.near_ <= 0.0f && !F.ring_t)
        F.ring_t = 40.0f;
}   /* (the pick is set by then, and kept) */

/* what takes long to make is made a part in each frame: all at once it was a third of a second, and what was on the screen meanwhile stood still */
static COLD_FN int making(void)
{
    const int32_t n = K.make;
    if (!n)
        return 0;
    if (K.world == W_BOOK) {
        book_paint(W - n, W - n + 40);
        K.make = n - 40;
    } else if (K.world == W_RAIN) {
        rain_make(DG - n, DG - n + 29);
        K.make = n - 29;
    } else if (K.world == W_TUBE) {
        tube_make(30u);
        K.make = n - 30;
        if (!K.make)
            tube_now();
    } else
        K.make = 0;
    return 1;
}
COLD_FN void look_frame(const view_t *v, float dt)
{
    float quiet = 1.0f - v->vol, slow, go;
    uint32_t want, change;
    dt = fm_minf(dt, 0.12f);
    still_on();
    if (F.open > 0.0f && K.seed && (K.world != W_BOOK || M.book.shut <= 0.0f))
        F.open -= dt;                                /* (it lies open a moment, and then it is the picture that was chosen) */
    want = wanted(v->shell->seed);
    ease(&K.rest, snail_playing() ? 0.0f : 1.0f, dt * 2.2f);
    if (v->shell->seed != K.seed && (K.rest + v->vol < 0.05f || !K.seed))        /* another shell: taken up in the dark */
        born(v->shell->seed), want = K.world;        /* (it used to be made twice over, the first time: and a book that is made twice is open) */
    else if (v->shell->seed != K.seed && v->vol > 0.5f && snail_playing() && v->melted) {           /* (it became another while it sounded: the picture stays what it is) */
        K.seed = v->shell->seed;
        if (!F.on) {
            F.world = K.world;
            F.stay = 1u;
        }
    }
    change = K.seed == v->shell->seed && want != K.world;      /* another picture chosen: this one goes dark first */
    if (change && K.lit < 0.02f)
        born(K.seed);
    /* stopped, by PLAY or by a sequencer's stop, the picture stops too, within a second (the owner's: it used to creep on); a new one is given
     * three seconds first, so that there is something to see */
    go = fm_minf(1.0f, fm_minf(0.35f + 0.65f * v->vol, 1.05f * (1.0f - K.rest)));
    K.fresh = fm_maxf(0.0f, K.fresh - dt);
    go = K.fresh > 0.0f ? fm_maxf(go, 0.6f) : go < 0.06f ? 0.0f : go;
    ease(&K.tide, v->tide * v->vol, dt * 5.0f * go);
    /* light: with the sound; asleep, a third of it */
    if (F.phase == F_DIM || F.phase == F_DARK)
        change = 1u;
    ease(&K.lit, change ? 0.0f : (v->vol * (0.86f + 0.14f * K.tide) + 0.26f * quiet * K.rest) * (1.0f - 0.12f * v->depth) * (1.0f - F.dark), dt * (change ? (F.quick ? 3.0f + 13.0f * fm_minf(1.0f, F.t * 6.0f) : 5.0f) : F.brisk > 0.0f ? 1.5f + 5.5f * fm_minf(1.0f, (1.2f - F.brisk) * 4.0f) : 1.8f));
    F.brisk = fm_maxf(0.0f, F.brisk - dt);
    if (K.make && !unseen())
        K.lit = 0.0f;
    if (F.scout)                                     /* (nobody sees it; but it is to be as it will look) */
        K.lit = 0.88f;
    if (K.world == W_BOOK && M.book.shut > 0.0f && !change && snail_playing())          /* (a book that is shut is to be seen, though there is nothing to hear yet) */
        ease(&K.lit, fm_maxf(K.lit, 0.86f), dt * 3.0f);
    slow = dt * go;
    K.t += slow;
    if (K.seed == v->shell->seed) {
        film(v, slow);
        story(v, slow);
    }
    if (F.phase == F_HOLD || F.phase == F_DARK)      /* (unseen, by even steps: so that the same place comes to be the same) */
        slow = 0.04f, go = 1.0f;
    if (making())                                    /* (not yet) */
        go = 0.0f;
    if (go <= 0.0f)
        {}
    else if (K.world == W_TRAILS) {                  /* (they have been out for a while) */
        uint32_t n = unseen() && F.frames < 9u ? 14u : 1u;
        while (n--)
            trails(v, slow);
    }
    else if (K.world == W_SAND) sand(v, slow);
    else if (MAZY(K.world)) maze(v, slow);
    else if (K.world == W_RAIN) rain(v, slow);
    else if (K.world == W_WOOD) wood(v, slow);
    else if (K.world == W_SUNKEN) sunken(v, slow);
    else if (K.world == W_ALOFT) aloft(v, slow);
    else if (K.world == W_TILES) tiles(v, slow);
    else if (K.world == W_WATCH) watch(v, slow);
    else if (K.world == W_RUSH) rush(v, slow);
    else if (K.world == W_TUBE) station(v, slow);
    else if (K.world == W_VOID) void_(v, slow);
    else if (K.world == W_LIFT) lift(v, slow);
    else if (K.world == W_SHORE) shore(v, slow);
    else if (K.world == W_BOOK) book(v, slow);
    else lids(v, slow);
    if (K.world == W_BOOK)
        book_ink();
    else if (F.by == BY_PAGE && F.phase == F_OUT)
        paper_on(0.8f, 1.0f);
    inks_on(slow * fm_clampf(v->pace, 0.5f, 2.0f));
    ink();
}

static void inked(uint16_t *px, const uint8_t *p, uint32_t n)        /* (eight at a time) */
{
    const uint16_t *t = K.lut;
    for (; n >= 8u; n -= 8u, px += 8, p += 8) {
        px[0] = t[p[0]]; px[1] = t[p[1]]; px[2] = t[p[2]]; px[3] = t[p[3]];
        px[4] = t[p[4]]; px[5] = t[p[5]]; px[6] = t[p[6]]; px[7] = t[p[7]];
    }
}
static void world_band(uint16_t *px, uint32_t y0, uint32_t rows)
{
    const uint8_t *p = fb + y0 * LOOK_W, *e = p + rows * LOOK_W;
    if (MAZY(K.world)) {
        for (; rows; y0 += 30u, rows -= 30u, px += 30u * W)
            maze_band(px, y0, 30u);
        return;
    }
    if (K.world == W_RAIN) {
        rain_band(px, y0, rows);
        return;
    }
    if (K.world == W_WATCH) {
        watch_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_SHORE) {
        shore_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_BOOK) {
        book_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_LIFT) {
        lift_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_VOID) {
        void_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_TUBE) {
        tube_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_RUSH) {
        rush_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_TILES) {
        tiles_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_ALOFT) {
        aloft_band(px, (int32_t)y0, (int32_t)rows);
        return;
    }
    if (K.world == W_SUNKEN) {
        for (; rows; y0 += 30u, rows -= 30u, px += 30u * W)
            sunken_band(px, (int32_t)y0, 30);
        return;
    }
    if (K.world == W_WOOD) {
        for (; rows; y0 += 30u, rows -= 30u, px += 30u * W) {              /* (thirty rows at a time: the rest of fb is the sky's) */
            wood_band((int32_t)y0, 30);
            inked(px, fb, 30u * W);
        }
        return;
    }
    if (K.world == W_SAND)
        sand_band((int32_t)y0, (int32_t)rows);
    inked(px, p, (uint32_t)(e - p));
}
void look_band(uint16_t *px, uint32_t y0, uint32_t rows)
{
    if (still_cap || (F.phase != F_HOLD && !F.scout))      /* (wholly behind the still, it needn't be drawn) */
        world_band(px, y0, rows);
    if (!F.scout)
        shadow_over(px, (int32_t)y0, (int32_t)rows);
    if (still_cap)
        still_take(px, (int32_t)y0, (int32_t)rows);
    if (F.scout && F.phase == F_DARK) {              /* (and where there is nothing in front of it, that is dark) */
        uint32_t i, *p = (uint32_t *)(void *)px;
        for (i = 0; i < rows * W / 2u; i++)
            p[i] = 0u;
    }
    if (still.ok && F.phase == F_OUT && F.by == BY_PAGE) {       /* the last picture is on a page, and it is turned */
        const leaf_t l = {-7.0f, 120.0f, 254.0f, 124.0f, F.hole, 7.0f / 254.0f, 4.0f / 248.0f, 254.0f / 240.0f, 248.0f / 240.0f, P_STILL, 0u, 0u, 0, 1};
        leaf_over(px, (int32_t)y0, (int32_t)rows, &l);
    } else if (still.ok && F.g > 0.02f)
        still_over(px, (int32_t)y0, (int32_t)rows);
}
/* Switched on, it is always the book, shut, with its name on it, and it opens; also where a picture was chosen and kept: then on to that. (The owner's: "I thought we were going to have a book cover on
 * boot up". It had only been so at AUTO, and what was picked once is remembered.) After look_pick, before the first frame */
COLD_FN void look_cover(void) { F.open = F.on || K.seed ? 0.0f : 1.6f; }
COLD_FN void look_pick(int world)
{
    const uint32_t on = world == LOOK_FILM;
    if (on && !F.on) {                               /* it begins with whatever is there */
        F.world = K.seed ? K.world : W_LIDS;
        F.back = 99u;
        F.left = K.seed ? 6.0f : 45.0f;
        F.phase = F_LIVE;
    }
    F.on = on;
    F.cover = on && !K.seed;                         /* (switched on: a book, shut) */
    if (K.seed && K.pick != (on ? -1 : world))
        F.open = 0.0f;
    F.stay = 0u;
    if (!on) {
        F.phase = F_LIVE;
        F.linger = 0.0f;
        F.scout = F.alike = F.redo.own = ahead.ok = 0u;
    }
    K.pick = on ? -1 : world;
}
