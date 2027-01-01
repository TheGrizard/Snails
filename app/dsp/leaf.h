/* SPDX-License-Identifier: MPL-2.0 */
/* A leaf of paper, turning (part of look.c): BOOK's, and the one a whole picture can be on. (The owner's: "a book with pages turning"; "or even turn the page as a screen wipe transition".)
 *
 * It is held along one side, and seen from straight above. Across, it is a line of eighteen short pieces, each at its own angle: the free edge goes first, the root is late, and so it bends. A little
 * nearer to us is a little larger. The corner at the bottom leads. Light comes from the left: so a leaf is bright as it lifts, dark as it stands, with a little of the light coming through it, and
 * bright again. What is printed on it bends with it, and shows through from behind */
#define LEAFN 18
enum { P_BLANK, P_STILL, P_PLATE, P_SHELL, P_COVER, P_INSIDE };
typedef struct {
    float hx, cy, len, tall;                         /* where it is held; how wide; half how high */
    float p;                                         /* 0 lying on the right .. 1 on the left */
    float u0, v0, iu, iv;                            /* where on it the print is: from u0, v0 (each 0..1 of it), one over how large */
    uint32_t front;
    uint32_t faint;                                  /* 0..4: not printed on it at all, but on what it lies on, and seen through it */
    uint32_t back;                                   /* printed on the other side of it (0: what is on the front shows through) */
    int stiff;                                       /* a board: it doesn't bend */
    int plain;                                       /* (not in a book: no shade in the fold) */
} leaf_t;
static uint32_t print_dot(uint32_t kind, float u, float v)           /* what is printed: its colour there */
{
    if (kind == P_STILL)
        return still_dot(&still, u, v);
    if (kind == P_PLATE && ahead.ok)                                 /* (where it leads to, as it is there) */
        return still_dot(&ahead, u, v);
    if (kind >= P_COVER) {
        const int32_t x = clamp_((int32_t)(u * 118.0f), 0, 117), y = clamp_((int32_t)(v * 192.0f), 0, 191);
        return swap(M.book.lut[kind == P_COVER ? M.book.cover[y][x] : fb[(22 + y) * W + 119 - x]]);
    }
    {
        const int32_t x = clamp_((int32_t)(u * (float)SW), 0, SW - 1), y = clamp_((int32_t)(v * (float)SW), 0, SW - 1);
        const uint32_t a = (uint32_t)(y * SW + x);
        return PLATE[M.book.plate].ink[PLATE[M.book.plate].dot[a >> 2] >> ((a & 3u) * 2u) & 3u];
    }
}
static inline uint32_t speck(uint32_t x, uint32_t y)                 /* 0..15, no two alike side by side */
{
    uint32_t h = x * 40503u ^ y * 30011u;
    h = (h ^ h >> 7) * 2654435769u;
    return h >> 28;
}
static float half_sine(float t)                      /* of 0..1/2 a turn, smooth (the table's steps would show, along an edge) */
{
    const float x = (t < 0.0f ? -t : t) * 2.0f, y = 4.0f * x * (1.0f - x), z = y * (0.7755f + 0.2245f * y);
    return t < 0.0f ? -z : z;
}
static float half_cosine(float t) { return t < 0.25f ? half_sine(0.25f + t) : -half_sine(t - 0.25f); }
static float page_dip(float d) { return 5.0f * fm_expf(d * -0.11f); }                      /* how much lower a page's edge is, so far from the fold */
static float page_tone(float d, int left)            /* how light a page is that lies flat, so many dots from the fold */
{
    return 0.86f - (left ? 0.42f : 0.26f) * fm_expf(d * -0.15f) - (left ? 0.10f : 0.06f) * fm_expf(d * -0.036f) - (left ? 0.0f : 0.0004f * d);
}
static float lamp_on(float x, float y, float rim)     /* and what of that the lamp leaves, there; a page is browner at its edges */
{
    const float lx = (x - 84.0f) * (1.0f / 240.0f), ly = (y - 62.0f) * (1.0f / 240.0f);
    return -0.384f * (lx * lx + ly * ly) - 0.13f * fm_expf(fm_maxf(rim, 0.0f) * -0.16f);
}
static OWN_FN void leaf_over(uint16_t *px, int32_t y0, int32_t rows, const leaf_t *l)
{
    float xs[LEAFN + 1], ws[LEAFN + 1], ts[LEAFN + 1], gs[LEAFN + 1], flat[LEAFN + 1][2], dip[LEAFN + 1];
    const float piece = l->len * (1.0f / (float)LEAFN);
    int32_t x, y, i;
    if (l->p <= 0.0f || l->p >= 1.0f)
        return;
    for (i = 0; i <= LEAFN; i++) {
        flat[i][0] = l->plain ? 0.86f : page_tone((float)i * piece, 0);
        flat[i][1] = l->plain ? 0.86f : page_tone((float)i * piece, 1);
        dip[i] = l->plain ? 0.0f : page_dip((float)i * piece);
    }
    for (y = 0; y < rows; y++, px += W) {
        const float fy = (float)(y0 + y) + 0.5f - l->cy, pr = fm_clampf(l->p * 1.24f - 0.24f * fm_clampf(0.5f - fy / (2.2f * l->tall), 0.0f, 1.0f), 0.0f, 1.0f);
        const float root = 0.5f * (l->stiff ? l->p : soft_(pr * 1.42f - 0.42f)), tip = l->stiff ? root : 0.5f * soft_(pr * 1.42f), each = (tip - root) * (1.0f / (float)LEAFN), dc = half_cosine(each), ds = half_sine(each);
        float c = half_cosine(root), s = half_sine(root), X = 0.0f, Z = 0.0f, lo, hi;
        if (fm_fabsf(fy) > l->tall * 1.20f )
            continue;
        xs[0] = lo = hi = l->hx;
        for (i = 0; i <= LEAFN; i++) {               /* where each joint is; how much nearer; how light; and how much of the light comes through */
            const float near_ = 1.0f + 0.19f * Z / l->len, lam = c >= 0.0f ? 0.42f * s + 0.90f * c : fm_maxf(-0.42f * s - 0.90f * c, 0.0f) + 0.24f * s;
            ws[i] = 1.0f / near_;
            xs[i] = 120.0f + (l->hx + X - 120.0f) * near_;
            lo = fm_minf(lo, xs[i]);
            hi = fm_maxf(hi, xs[i]);
            ts[i] = flat[i][0] * 0.5f * (1.0f + c) + flat[i][1] * 0.5f * (1.0f - c) + 0.70f * (lam - 0.90f);
            if (!l->plain)
                ts[i] += lamp_on(xs[i], (float)(y0 + y), fm_minf(l->len - (float)i * piece, l->tall - dip[i] - fm_fabsf(fy) * ws[i]));
            gs[i] = s;
            X += piece * c;
            Z += piece * s;
            {
                const float n = c * dc - s * ds;
                s = s * dc + c * ds;
                c = n;
            }
        }
        if (fm_fabsf(fy) < l->tall + 3.0f) {         /* its shadow, on whatever is under it: the higher, the wider and the thinner */
            const float zt = Z / l->len, wide = 4.0f + 0.16f * Z, dark = 13.0f * fm_minf(1.0f, zt * 7.0f) * (1.0f - 0.50f * zt), b0 = lo - 0.05f * Z, b1 = hi + 0.13f * Z;
            const int32_t a = clamp_((int32_t)(b0 - wide), 0, W), b = clamp_((int32_t)(b1 + wide) + 1, 0, W);
            for (x = a; x < b; x++) {
                const float q = (float)x + 0.5f, e = fm_clampf(fm_minf(q - b0, b1 - q) / wide * 0.5f + 0.5f, 0.0f, 1.0f);
                const uint32_t m = (uint32_t)(int32_t)(dark * e * e * (3.0f - 2.0f * e) + (float)speck((uint32_t)x, (uint32_t)(y0 + y)) * (1.0f / 16.0f));
                uint32_t p = swap(px[x]);
                p = ((p | p << 16) & 0x07E0F81Fu) * (32u - m) >> 5 & 0x07E0F81Fu;
                px[x] = (uint16_t)swap((p | p >> 16) & 0xFFFFu);
            }
        }
        for (i = 0; i < LEAFN; i++) {
            const float xa = xs[i], xb = xs[i + 1], d = xb - xa, w = 0.5f * (ws[i] + ws[i + 1]), vy = fy * w, edge = l->tall - 0.5f * (dip[i] + dip[i + 1]) - fm_fabsf(vy) + 0.5f;
            const uint32_t much = (uint32_t)(int32_t)(32.0f * fm_clampf(edge, 0.0f, 1.0f)), back = d < 0.0f;
            const int32_t a = clamp_((int32_t)fm_floorf(fm_minf(xa, xb) + 0.5f), 0, W), b = clamp_((int32_t)fm_floorf(fm_maxf(xa, xb) + 0.5f), 0, W);
            const float id = 1.0f / (back ? fm_minf(d, -0.05f) : fm_maxf(d, 0.05f)), v = (vy / l->tall * 0.5f + 0.5f - l->v0) * l->iv, dt = (ts[i + 1] - ts[i]) * id;
            const float du = id * (1.0f / (float)LEAFN);
            const uint32_t vi = (uint32_t)(int32_t)(vy + 400.0f);
            const int inked_ = l->front && v >= 0.0f && v < 1.0f;
            float u = ((float)i + ((float)a + 0.5f - xa) * id) * (1.0f / (float)LEAFN), t = ts[i] + ((float)a + 0.5f - xa) * dt;
            if (!much)
                continue;
            for (x = a; x < b; x++, u += du, t += dt) {
                float t_ = u > 0.988f ? t - 0.16f : t;
                const uint32_t n = speck((uint32_t)(int32_t)(u * l->len), vi);
                uint32_t q = F.paper[clamp_((int32_t)(t_ * 63.0f + (float)n * 0.11f - 0.35f), 0, 63)];
                if (inked_) {
                    const float pu = (u - l->u0) * l->iu;
                    if (pu >= 0.0f && pu < 1.0f)
                        q = back && l->back ? mix565(0u, print_dot(l->back, pu, v), (uint32_t)clamp_((int32_t)(t * 37.4f), 5, 32)) : back && l->faint ? q : back ? mix565(q, print_dot(l->front, pu, v), 2u + (uint32_t)(int32_t)(7.0f * gs[i])) : l->faint ? mix565(q, print_dot(l->front, pu, v), l->faint) : mix565(0u, print_dot(l->front, pu, v), (uint32_t)clamp_((int32_t)(t * 37.4f), 5, 32));
                }
                px[x] = (uint16_t)swap(much < 32u ? mix565(swap(px[x]), q, much) : q);
            }
        }
    }
}
/* paper, from nothing to all the light there is; it is laid out once a frame */
static COLD_FN void paper_on(float warm, float lit)
{
    static const float R[2][4][3] = {{{0.05f, 0.05f, 0.09f}, {0.30f, 0.32f, 0.40f}, {0.66f, 0.68f, 0.70f}, {0.92f, 0.92f, 0.88f}}, {{0.09f, 0.045f, 0.04f}, {0.44f, 0.29f, 0.19f}, {0.80f, 0.63f, 0.43f}, {1.00f, 0.90f, 0.70f}}};
    uint32_t i, k;
    for (i = 0; i < 64u; i++) {
        const float t = (float)i * (3.0f / 63.0f);
        const uint32_t a = t >= 2.0f ? 2u : t >= 1.0f ? 1u : 0u;
        float c[3];
        for (k = 0; k < 3u; k++) {
            const float f = t - (float)a, q = R[0][a][k] + (R[0][a + 1u][k] - R[0][a][k]) * f, w = R[1][a][k] + (R[1][a + 1u][k] - R[1][a][k]) * f;
            c[k] = (q + (w - q) * warm) * lit;
        }
        F.paper[i] = (uint16_t)rgb_(c[0], c[1], c[2]);
    }
}
