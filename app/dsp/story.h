/* SPDX-License-Identifier: MPL-2.0 */
/* The film's director, and the one a turn behind (part of look.c; what they lay over the picture is in film.h) */

/* ------------------------------------------------------------- the film --- */
static COLD_FN uint32_t film_next(void)                      /* what next: not what there has just been; and some things lead to others */
{
    uint32_t n, w = K.world;
    n = F.want;
    F.want = 0u;
    F.redo.own = 0u;
    if (n && n - 1u != w) {                          /* (what is heard has a picture of its own) */
        F.back = 99u;
        return n - 1u;
    }
    if (F.back != 99u) {                             /* (it was only a glimpse) */
        n = F.back;
        F.back = 99u;
        F.redo = F.then;                             /* (and it is the same place still) */
        return n;
    }
    if (w != W_RUSH && F.was[0] != W_RUSH && F.was[1] != W_RUSH && F.count && unit() < 0.16f) n = W_RUSH;          /* (very fast, to somewhere else) */
    else if (w != W_VOID && F.was[0] != W_VOID && F.count > 1u && unit() < 0.06f + 0.012f * (float)(F.deep > 9u ? 9u : F.deep)) n = W_VOID;           /* (the further in, the likelier) */
    else if (w != W_BOOK && F.was[0] != W_BOOK && F.was[1] != W_BOOK && F.count && unit() < 0.08f) n = W_BOOK;
    else if (w == W_TUBE && unit() < 0.5f) n = unit() < 0.5f ? W_HOUSE : W_MAZE;
    else if (MAZY(w) && !F.now && unit() < 0.45f) n = w == W_MAZE ? W_HOUSE : W_MAZE;             /* (round a corner it is the other) */
    else if (MAZY(w) && unit() < 0.5f) n = W_WOOD;
    else if (w == W_SUNKEN && unit() < 0.75f) n = W_WATCH;
    else if (w == W_ALOFT && unit() < 0.40f) n = W_TILES;
    else if (w == W_TILES && unit() < 0.35f) n = unit() < 0.5f ? W_MAZE : W_HOUSE;             /* (where it will be hanging on a wall) */
    else if (w == W_WATCH && unit() < 0.55f) n = unit() < 0.3f ? W_MAZE : unit() < 0.5f ? W_HOUSE : W_LIDS;
    else {
        uint32_t k = 0;
        do
            n = (rnd() >> 9) % NWORLD;
        while (++k < 30u && (n == w || (F.now && MAZY(n) && MAZY(w)) || n == F.was[0] || n == F.was[1] || n == F.was[2]));
    }
    if (n == w)
        n = (w + 1u) % NWORLD;
    if (!F.now && unit() < (w == W_WATCH ? 0.5f : 0.28f) && F.count > 1u && w != W_RUSH && n != W_RUSH && w != W_TUBE && w != W_BOOK && n != W_BOOK && !MAZY(w) && !MAZY(n)) {
        F.back = w;
        F.then = F.here;
    }
    return n;
}
static COLD_FN void film_live(int glimpse)
{
    F.now = F.hold = F.round_ = F.alike = F.sharp = 0u;
    F.phase = F_LIVE;
    F.t = 0.0f;
    F.brisk = F.quick ? 1.2f : 0.0f;
    F.quick = 0u;
    F.left = glimpse ? span_(6.0f, 11.0f) : span_(38.0f, 75.0f);
    if (K.world == W_VOID && !glimpse)
        F.left += 40.0f;                             /* (it is long. That is what it is) */
    if (K.world == W_LIFT && !glimpse)
        F.left += 20.0f;                             /* (two floors at least) */
    if (K.world == W_WATCH || K.world == W_TUBE)
        F.left += 14.0f;                             /* (its rooms take their time; so does a train) */
    if (K.world == W_RUSH)
        F.left = span_(15.0f, 24.0f);
    if (K.world == W_BOOK && M.book.shut > 0.0f)
        F.left = 24.0f;
}
static COLD_FN void find_window(void)                        /* in the still, a small light thing not too near its edge */
{
    int32_t x, y, best = -1;
    F.cx = F.cy = 120.0f;
    for (y = 22; y < 62; y++)
        for (x = 14; x < 66; x++) {
            const int32_t here = still.lum[still_at(x, y)] * 4, round_it = still.lum[still_at(x - 3, y)] + still.lum[still_at(x + 3, y)] + still.lum[still_at(x, y - 3)] + still.lum[still_at(x, y + 3)];
            const int32_t s = here * 2 - round_it - (x > 40 ? x - 40 : 40 - x) / 3;
            if (s > best) {
                best = s;
                F.cx = 3.0f * (float)x + 1.5f;
                F.cy = 3.0f * (float)y + 1.5f;
            }
        }
    {                                                /* and the middle of it */
        const int32_t mx = (int32_t)(F.cx * (1.0f / 3.0f)), my = (int32_t)(F.cy * (1.0f / 3.0f)), top = still.lum[still_at(mx, my)];
        float n = 0.0f, ax = 0.0f, ay = 0.0f;
        for (y = my - 6; y <= my + 6; y++)
            for (x = mx - 4; x <= mx + 4; x++)
                if (still.lum[still_at(x, y)] * 5 >= top * 4) {
                    n += 1.0f;
                    ax += (float)x;
                    ay += (float)y;
                }
        if (n > 0.0f) {
            F.cx = 3.0f * ax / n + 1.5f;
            F.cy = 3.0f * ay / n + 1.5f;
        }
    }
}
static COLD_FN void born(uint32_t seed);
static int film_ready(void) { return F.since >= 9.0f || !(F.frames < 3u || K.make || (F.world == W_WATCH && M.watch.first) || (F.world == W_ALOFT && M.aloft.fill < LOOK_W) || (F.world == W_LIDS && F.since < 1.2f) || ((MAZY(F.world) || F.world == W_TRAILS) && F.frames < 9u)); }          /* (can it be seen yet) */
/* There, and if it is somewhere with pictures in it, first to where those lead, unseen: then there are two births, and a few frames more behind the still, or in the dark */
static int ahead_slow(uint32_t w) { return w == W_LIDS || w == W_WATCH || w == W_ALOFT; }        /* (a second or more, before there is anything to see) */
static int ahead_not(uint32_t w) { return w == W_BOOK || w == W_TILES || w == W_TRAILS; }        /* (the tiles are the sound's, and never the same again; the trails are too thin for so small a picture) */
static COLD_FN void arrive(void)
{
    const uint32_t host = F.world, was = K.world, from = F.was[0], want = F.want, back = F.back;
    uint32_t n, k = 0;
    ahead.ok = 0u;
    F.hung = 0u;
    if (host != W_BOOK && (!MAZY(host) || F.quick || back != 99u)) {
        born(K.seed);
        return;
    }
    F.host = host;
    F.hosts = F.redo;
    K.world = host;
    do {
        F.want = 0u;
        F.back = 99u;
        n = film_next();
    } while ((n == host || n == from || ahead_not(n) || (MAZY(n) && MAZY(host)) || (F.quick && ahead_slow(n))) && ++k < 60u);
    if (k >= 60u)
        n = from == W_SHORE ? W_WOOD : W_SHORE;
    F.want = want;
    F.back = back;
    F.redo.own = 0u;
    K.world = was;
    F.world = n;
    F.hold = 0u;
    F.scout = 1u;
    born(K.seed);
}
static COLD_FN int scouting(void)
{
    if (!F.scout)
        return 0;
    if (F.scout == 1u) {
        if (film_ready()) {
            taken = &ahead;
            still_cap = 1u;
            F.scout = 2u;
        }
        return 1;
    }
    if (still_cap)
        return 1;
    F.there = F.here;
    F.seen = F.frames;
    F.world = F.host;
    F.hold = F.phase == F_HOLD && F.by == BY_BACK;
    F.redo = F.hosts;
    born(K.seed);
    F.scout = 0u;
    if (F.phase == F_DARK)
        K.lit = 0.0f;
    return 1;
}
static void ahead_is_still(void)
{
    uint32_t i;
    uint8_t *o = (uint8_t *)(void *)&still;
    const uint8_t *q = (const uint8_t *)(const void *)&ahead;
    for (i = 0; i < sizeof still; i++)
        o[i] = q[i];
}
static void film_count(void)
{
    F.was[2] = F.was[1];
    F.was[1] = F.was[0];
    F.was[0] = K.world;
    F.count++;
}
/* a picture on the wall of the maze, straight ahead: how large its half is on the screen; 0, there is none there. near, far: how many blocks off it may be */
static float hanging(float near_, float far_, float *y)
{
    const float dx = round_((float)F.pic_x + 0.5f + 0.5f * (float)DX[F.pic_d & 3] - K.mx), dy = round_((float)F.pic_y + 0.5f + 0.5f * (float)DY[F.pic_d & 3] - K.my);
    float z, s;
    if (F.pic < 0)
        return 0.0f;
    z = dx * (float)DX[F.pic_d] + dy * (float)DY[F.pic_d];
    if (z < near_ || z > far_ || fm_fabsf(dx * (float)DY[F.pic_d]) + fm_fabsf(dy * (float)DX[F.pic_d]) > 0.12f || fm_fabsf(turn_to(K.tilt, 0.25f * (float)F.pic_d)) > 0.012f)
        return 0.0f;
    s = K.foc / z;
    *y = 119.5f - 0.05f * s;
    return PIC * s;
}
/* what has shrunk is to hang somewhere: where that is */
static COLD_FN void film_hang(void)
{
    float y = 120.0f, h = 0.0f;
    F.sx = 120.0f;
    if (MAZY(K.world))
        h = hanging(0.1f, 9.0f, &y);
    else if (K.world == W_WATCH && F.hold)
        h = watch_place(M.watch.first ? M.watch.next : M.watch.now, 1u, &F.sx, &y);
    else if (K.world == W_BOOK) {                    /* a print, in the book */
        h = PLH * (1.0f / 0.91f);
        F.sx = PLX;
        y = PLY;
    }
    F.sy = y;
    F.small = h > 0.0f ? h * 0.91f * (1.0f / 120.0f) : 0.0f;
}
static COLD_FN void film(const view_t *v, float dt)
{
    F.t += dt;
    F.since += F.phase == F_HOLD || F.phase == F_DARK ? 0.04f : dt;
    F.frames++;
    if (F.phase == F_LIVE) {
        int now;
        if (F.linger > 0.0f) {                       /* the last one, still faintly there */
            F.linger -= dt;
            ease(&F.g, F.linger > 3.0f ? 0.20f + 0.16f * K.tide : 0.0f, dt * 0.8f);
            F.zoom += dt * 0.004f;
        } else
            F.g = fm_maxf(0.0f, F.g - dt * (F.now ? 4.0f : 0.5f));           /* (never all at once) */
        if (!F.on || K.rest > 0.3f || (v->vol < 0.9f && !F.now))
            return;
        F.left -= dt * fm_clampf(v->pace, 0.7f, 1.5f);
        if (MAZY(K.world) && ahead.ok && !F.hung && (F.pic < 0 || (!still.ok && F.pic_lit < 0.04f)) && F.left < 25.0f) {        /* (what we came from hung there; the next time it is something else) */
            ahead_is_still();
            F.hung = 1u;
            F.pic = -1;
            F.pic_t = 0.0f;
        }
        if (MAZY(K.world) && ahead.ok && F.now == 1u && F.want == ahead.world + 1u) {         /* (it is heard already; and it is there, on a wall ahead: we walk up to it, and in) */
            F.now = 0u;
            F.left = fm_minf(F.left, 0.0f);
        }
        if (F.left > 0.0f && !F.now)
            return;
        if (MAZY(K.world) && ahead.ok && !F.hung && !F.now && F.left > -40.0f) {              /* (what still hangs there, of before, goes first) */
            still.ok = 0u;
            return;
        }
        if (F.linger > 0.0f || F.g > 0.02f) {        /* (first what is still there of the one before goes) */
            F.linger = 0.0f;
            return;
        }
        if (MAZY(K.world) && !F.now && F.hung && (!F.want || F.want == ahead.world + 1u)) {      /* a picture on the wall, of where we are going: towards it, and in ("zoom into a picture on a wall") */
            float y, h = hanging(0.75f, 1.35f, &y);
            if (F.pic < 0)
                F.pic_t = 0.0f;                      /* (there is to be one, at the end of the next stretch) */
            else if (h > 0.0f && F.pic_lit > 0.6f) {
                F.next = ahead.world;
                F.back = 99u;
                F.want = 0u;
                F.tint = 1.0f;
                F.g = F.linger = 0.0f;
                F.phase = F_DIVE;                    /* up to it, instead of round the corner; until there is nothing else to be seen */
                F.t = 0.0f;
                F.near_z = F.dive = PIC * K.foc / h;
                F.cx = F.cy = 120.0f;
                return;
            } else if (F.left > -45.0f)
                return;
        }
        if (F.now == 2u && !(K.world == W_BOOK && M.book.right == P_PLATE)) {        /* REC. ("It freezes or slows down a bit and goes blurry": it took the picture, softened it, and held it while the next was made.) So: dark, and there */
            F.next = film_next();
            F.back = 99u;
            F.by = BY_DARK;
            F.g = F.linger = 0.0f;
            F.now = 0u;
            F.quick = 1u;
            still_begin();
            F.phase = F_DIM;
            F.t = 0.0f;
            return;
        }
        if (K.world == W_BOOK) {                     /* it is on one of the next pages; and there we go in */
            uint32_t k = 0;
            if (ahead.ok) {
                F.next = ahead.world;
                F.want = F.want == F.next + 1u ? 0u : F.want;
                F.back = 99u;
                book_want(F.next, F.now);
                F.g = F.linger = 0.0f;
                F.phase = F_LEAF;
                F.t = 0.0f;
                return;
            }
            F.next = film_next();
            F.redo.own = 0u;
            while ((F.next == M.book.from || F.next == W_BOOK) && ++k < 40u) {           /* (not where we came from: that has been turned over) */
                F.next = (rnd() >> 9) % NPLATE;
                F.back = 99u;
            }
            if (M.book.right == P_PLATE) {           /* (one is there already: that one, whatever was wanted. It used to be turned, and another fetched) */
                F.next = M.book.plate;
                F.back = 99u;
            }
            book_want(F.next, F.now);
            F.g = F.linger = 0.0f;
            F.phase = F_LEAF;
            F.t = 0.0f;
            return;
        }
        /* the cut waits for its moment: in the maze a corner, elsewhere the bottom of a breath; not for ever */
        now = MAZY(K.world) ? K.dout != K.din && K.dout != ((K.din + 2) & 3) && K.along > 0.12f && K.along < 0.45f : K.world == W_LIFT ? M.lift.ph == 3u && M.lift.t > 1.5f : K.tide < 0.35f;
        if (!now && F.left > (K.world == W_LIFT ? -30.0f : MAZY(K.world) ? -40.0f : -14.0f) && !F.now)
            return;
        F.next = film_next();
        if (MAZY(K.world) && MAZY(F.next)) {         /* the same building: we only walk on, and round some corner before long it is the other one (era_on) */
            const int glimpse = F.back != 99u;
            F.redo.own = 0u;
            film_count();
            F.world = K.world = F.next;
            F.by = BY_WALK;
            film_live(0);
            F.left += glimpse ? 0.0f : 25.0f;
            return;
        }
        F.by = MAZY(K.world) ? BY_DARK : (K.world == W_SUNKEN && F.next == W_WATCH) || K.world == W_RUSH || K.world == W_TUBE || K.world == W_LIFT || (K.world == W_VOID && void_door(&F.cx, &F.cy)) ? BY_WINDOW : (F.next == W_WATCH || F.next == W_BOOK || MAZY(F.next)) && unit() < 0.8f ? BY_BACK : K.world == W_WATCH && !M.watch.first && unit() < 0.75f ? BY_WINDOW : unit() < 0.35f ? BY_PAGE : unit() < 0.30f ? BY_DARK : BY_MELT;
        F.g = F.linger = 0.0f;
        F.round_ = F.by == BY_WINDOW && K.world == W_RUSH;       /* ("zoom cuts from the rush should be round") */
        F.now = 0u;
        still_begin();
        F.phase = F.by == BY_DARK ? F_DIM : F_TAKE;
        F.t = 0.0f;
        return;
    }
    if (F.phase == F_DIM) {                          /* the light goes (look_frame) */
        if (K.lit > 0.02f || still_cap)
            return;
        F.world = F.next;
        film_count();
        F.phase = F_DARK;
        arrive();
        F.t = 0.0f;
        return;
    }
    if (F.phase == F_DARK) {
        if (scouting())
            return;
        if (F.t < (F.quick ? 0.0f : 0.25f) || !(film_ready() || (F.quick && F.world == W_LIDS && F.frames > 7u)))
            return;
        film_live(F.back != 99u);
        return;
    }
    if (F.phase == F_LEAF) {                         /* (the book is finding the place) */
        if (F.now)
            M.book.fast = 1u;
        if (!book_ready())
            return;
        if (ahead.ok)
            ahead_is_still();
        else {
            uint32_t i;
            for (i = 0; i < 16u; i++) {
                still.pal[i] = PLATE[M.book.plate].ink[i & 3u];
                still.lum[i] = (uint8_t)shade_of(still.pal[i]);
            }
            for (i = 0; i < SW * SW / 2u; i++) {
                const uint32_t q = PLATE[M.book.plate].dot[i >> 1] >> (i & 1u ? 4u : 0u);
                still.p[i] = (uint8_t)((q & 3u) | (q & 12u) << 2);
            }
        }
        still_cap = 0u;
        still.ok = 1u;
        still.world = (uint8_t)M.book.plate;
        F.next = M.book.plate;
        F.phase = F_DIVE;
        F.t = 0.0f;
        F.cx = F.cy = 120.0f;
        F.by = BY_BACK;
        F.hard = 1.0f;
        F.sharp = 1u;
        F.near_z = fm_minf(1.0f, K.lit) * fm_clampf((float)((int32_t)fb[(int32_t)PLY * W + (int32_t)PLX] - 128) * (37.0f / (127.0f * 32.0f)), 0.15f, 1.0f);      /* (as light as it is on its page; and from there to as light as it is) */
    }
    if (F.phase == F_DIVE && K.world == W_BOOK) {    /* down to it, and in */
        const float e = soft_(F.t * (M.book.fast ? 0.62f : 0.36f)), z0 = PLH * (1.0f / 120.0f);
        F.zoom = z0 * fm_expf(e * fm_logf(1.0f / z0));
        M.book.zoom = F.zoom / z0;
        F.sx = PLX + (120.0f - PLX) * e;
        F.sy = PLY + (120.0f - PLY) * e;
        F.g = 1.0f;                                  /* (it is there from the first. It came up over a third of a second, and the one on the page had gone: a flash) */
        F.tint = F.near_z + (1.0f - F.near_z) * e;
        if (e < 1.0f)
            return;
    } else if (F.phase == F_DIVE) {
        const float e = soft_(F.t * 1.7f - 3.9f);
        F.dive = F.near_z + (0.35f - F.near_z) * soft_(F.t * 0.40f);
        F.by = BY_BACK;
        F.hard = 1.0f;
        film_hang();
        F.sx = 120.0f;
        F.sy += (120.0f - F.sy) * e;
        F.zoom = fm_maxf(F.small, 0.2f);
        F.zoom += (1.0f - F.zoom) * e;
        F.g = soft_(F.t * 1.3f - 2.1f);
        if (F.t < 2.95f)
            return;
    }
    if (F.phase == F_DIVE) {
        F.world = F.next;                            /* and that is where we are */
        film_count();
        F.g = 1.0f;
        F.zoom = 1.0f;
        F.cx = F.cy = 120.0f;
        F.by = BY_MELT;
        F.hold = F.sharp = 0u;
        F.redo.own = 0u;
        F.alike = ahead.ok;
        if (F.alike)
            F.redo = F.there;
        ahead.ok = F.hung = 0u;
        F.phase = F_HOLD;
        born(K.seed);
        F.left = F.t = 0.0f;
        return;
    }
    if (F.phase == F_TAKE) {
        if (still_cap)
            return;
        F.phase = F_MELT;
        F.t = F.g = F.hole = 0.0f;
        F.zoom = F.hard = 1.0f;
        F.cx = F.cy = F.sx = F.sy = 120.0f;
        if (F.by == BY_WINDOW && K.world == W_WATCH) {    /* a window, if the room has one; or a door, or whatever hangs there */
            if (watch_place(M.watch.now, 0u, &F.cx, &F.cy) <= 0.0f)
                find_window();
        } else if (F.by == BY_WINDOW && K.world == W_VOID) {            /* (that door) */
            if (!void_door(&F.cx, &F.cy))
                F.by = BY_MELT;
        } else if (F.by == BY_WINDOW && K.world == W_TUBE) {            /* in at the doors, if they are open; or into the map, or a poster */
            const int doors = M.tube.open > 0.5f;
            F.cx = doors ? unit() < 0.5f ? 55.0f : 185.0f : M.tube.x > 200.0f || M.tube.x < -600.0f ? unit() < 0.5f ? 151.0f : 213.0f : 81.0f;
            F.cy = doors ? 70.0f : 58.0f;
        } else if (F.by == BY_WINDOW && K.world == W_LIFT) {                 /* out, on to whatever floor it is */
            F.cy = 137.0f;
        } else if (F.by == BY_WINDOW && K.world == W_RUSH) {                 /* (out of the middle of it) */
            F.cx = (float)M.rush.cx;
            F.cy = (float)M.rush.cy;
        } else if (F.by == BY_WINDOW)
            find_window();
    }
    if (F.phase == F_MELT) {                         /* the picture goes a little out of focus: it is only the still now */
        F.g = soft_(F.t * (K.world == W_RUSH ? 2.2f : 0.9f));          /* (what goes that fast can't be seen to stop) */
        if (F.by == BY_WINDOW)
            F.zoom = 1.0f + 0.10f * F.t * F.t;
        if (F.g < 1.0f)
            return;
        F.world = F.next;                            /* behind it, the next */
        film_count();
        F.hold = F.by == BY_BACK;
        F.phase = F_HOLD;
        arrive();
        F.left = F.t;                                /* (where its movement had got to) */
        F.t = 0.0f;
        return;
    }
    if (F.phase == F_HOLD) {
        if (F.by == BY_WINDOW)
            F.zoom = 1.0f + 0.10f * (F.left + F.t) * (F.left + F.t);
        else if (F.by != BY_PAGE && !F.alike)
            F.zoom = 1.0f + 0.012f * F.t;
        if (scouting() || !film_ready() || (F.alike && F.frames < F.seen))
            return;
        F.phase = F_OUT;
        F.left += F.t;
        F.hole = F.zoom;                             /* (kept, from which it grows) */
        F.t = 0.0f;
        if (F.by == BY_WINDOW || F.by == BY_PAGE)
            F.hole = 0.0f;
        if (F.by == BY_PAGE)
            snail_leaf(1u, 3.6f);
    }
    if (F.by == BY_PAGE) {
        const float x = F.t * (1.0f / 3.6f);
        F.hole = 0.002f + 0.35f * fm_minf(x, 1.0f) + 0.65f * soft_(x);
        if (x < 1.0f)
            return;
        F.g = 0.0f;
    } else
    /* and out of it */
    if (F.by == BY_WINDOW) {
        const float t = F.left + F.t;
        F.zoom = (1.0f + 0.10f * t * t) * fm_expf(0.55f * F.t);
        F.hole = 2.0f * F.zoom - 2.0f + (F.round_ ? 16.0f : 6.0f) * F.t;
        if (F.hole < 170.0f)
            return;
        F.g = 0.0f;
    } else if (F.by == BY_BACK) {
        const float t = soft_(F.t * 0.24f);          /* it gets small, and it is a picture, and hangs on the wall there; and we go on. (Where there is no wall for it, it only goes) */
        film_hang();
        F.sx = 120.0f + (F.sx - 120.0f) * t;
        F.sy = 120.0f + (F.sy - 120.0f) * t;
        F.zoom = (F.small > 0.0f ? F.small : 0.14f) + (F.hole - (F.small > 0.0f ? F.small : 0.14f)) * (1.0f - t);
        F.pic_lit = F.small > 0.0f ? 1.0f : F.pic_lit;
        F.g = 1.0f - soft_(F.t * 0.8f - 3.45f);
        if (F.g > 0.0f)
            return;
    } else if (F.alike) {                             /* (what comes is what there was: it only begins to move) */
        F.hard = 1.0f;
        F.g = 1.0f - soft_(F.t * 0.9f);
        if (F.g > 0.0f)
            return;
    } else {
        const float keep_ = !MAZY(K.world) && K.world != W_RAIN && K.world != W_WOOD && K.world != W_SUNKEN && F.back == 99u && (F.count & 1u) ? 0.30f : 0.0f;
        F.zoom += dt * 0.018f;
        F.hard = 1.0f - soft_(F.t * 0.7f);
        F.g = 1.0f - (1.0f - keep_) * soft_(F.t * 0.32f);
        if (F.t < 3.2f)
            return;
        F.g = keep_;
        F.linger = keep_ > 0.0f ? span_(14.0f, 26.0f) : 0.0f;
    }
    if (F.linger <= 0.0f)
        F.by = BY_MELT;
    film_live(F.back != 99u);
}

/* ------------------------------------------------------------ the story --- */
/* where it might be, in each of the pictures */
static COLD_FN void lurk(void)
{
    const float more = 0.85f + 0.5f * F.p;
    F.blob = 0u;
    F.vx = 1.2f * both();
    F.tall_v = 0.0f;
    F.x = 120.0f + (unit() < 0.5f ? -1.0f : 1.0f) * span_(30.0f, 82.0f);
    switch (K.world) {
    case W_LIDS: F.tall = 300.0f; F.y = 338.0f; break;                                                       /* head and shoulders, behind the lids */
    case W_TRAILS: F.blob = 1u; F.tall = 78.0f * more; F.y = span_(50.0f, 190.0f); F.vx *= 4.0f; break;           /* it leans over them */
    case W_SAND: F.tall = 150.0f * more; F.y = 200.0f; break;                                               /* lying under it */
    case W_HOUSE:
    case W_MAZE: F.tall = 200.0f; F.y = 262.0f; F.x = 120.0f + 34.0f * both(); F.tall_v = 1.5f; break;           /* thrown from behind us */
    case W_RAIN: F.blob = 1u; F.tall = 66.0f * more; F.y = span_(60.0f, 190.0f); F.vx *= 4.0f; break;            /* below the paint */
    case W_WOOD: F.tall = 44.0f * more; F.y = M.wood.hor + 14.0f; F.vx = 0.0f; break;                        /* one tree too many */
    case W_SUNKEN: F.tall = 52.0f * more; F.y = 196.0f; F.vx *= 0.4f; break;
    case W_ALOFT: F.blob = 1u; F.tall = 17.0f * more; F.y = span_(130.0f, 200.0f); F.vx *= 1.5f; break;         /* another one, flying as fast as we do */
    case W_SHORE: F.tall = M.shore.fig ? 0.0f : M.shore.over ? 215.0f : 150.0f; F.y = 262.0f; F.x = 120.0f + 60.0f * both(); F.vx *= 0.4f; break;           /* long, on the sand: behind us the sun is low */
    case W_LIFT: F.tall = 128.0f; F.y = 226.0f; F.x = 120.0f + (unit() < 0.5f ? -1.0f : 1.0f) * span_(20.0f, 44.0f); F.vx *= 0.2f; break;              /* in the steel of the doors: standing behind us */
    case W_VOID: F.tall = 150.0f; F.y = 226.0f; F.x = 120.0f - 46.0f * (M.hole.bend >= 0.0f ? 1.0f : -1.0f) + 12.0f * both(); F.vx *= 0.3f; break;               /* on the wall the stair goes round */
    case W_BOOK: F.tall = 205.0f; F.y = 268.0f; F.x = 120.0f + 50.0f * both(); F.vx *= 0.3f; break;                 /* across the pages: they are reading it too */
    default: F.tall = 0.0f; break;                   /* (the tiles have a triangle; the watched rooms somebody of their own) */
    }
}
static COLD_FN void story(const view_t *v, float dt)
{
    const int awake = v->vol > 0.6f && K.rest < 0.3f;
    if (F.shade <= 0.0f) {
        F.near_ = F.base = F.p = F.strong = F.tri = 0.0f;
        F.curl = 0.0f;
    } else if (awake && !F.over) {
        F.near_ = fm_minf(1.0f, F.near_ + dt * (0.45f + 0.9f * F.shade) * (1.0f / 1300.0f));
        ease(&F.p, F.near_ * (0.45f + 0.9f * F.shade), dt * 0.4f);
        if (F.near_ >= 1.0f)
            F.over = 1u;                             /* it is here */
    }
    F.curl = F.shade > 0.0f ? fm_minf(1.0f, 0.15f + 0.09f * (float)F.deep + 0.6f * F.near_) : 0.0f;
    ease(&F.dark, F.over ? 1.0f : 0.0f, dt * (F.over ? 0.35f : 2.0f));          /* no more than that: the lights go, slowly */
    if (F.over == 1u && F.dark > 0.96f)
        F.over = 2u;
    if (!awake || F.p < 0.10f)
        F.to = 0.0f;
    else {
        F.wait -= dt;
        if (F.wait <= 0.0f && F.to > 0.0f) {         /* gone again */
            F.to = 0.0f;
            F.wait = span_(45.0f, 90.0f) * (1.15f - 0.75f * F.p);
        } else if (F.wait <= 0.0f && F.strong < 0.02f) {
            lurk();
            F.to = F.tall > 0.0f ? 0.20f + 0.45f * fm_minf(1.0f, F.p) : 0.0f;
            F.wait = span_(13.0f, 24.0f);
        }
    }
    ease(&F.strong, F.phase == F_LIVE ? F.to * fm_minf(1.0f, K.lit * 1.3f) : 0.0f, dt * (F.phase == F_LIVE ? 0.45f : 3.0f));
    F.x += F.vx * dt;
    F.tall += F.tall_v * dt;
    F.sway += dt * 0.05f;
    F.sway -= fm_floorf(F.sway);
    ease(&F.tri, F.p > 0.12f ? fm_minf(1.0f, 0.35f + F.p) : 0.0f, dt * 0.15f);
}
/* ------------------------------------------------------------- from app --- */
void look_cut(void)
{
    if (F.on)
        F.now = 2u;
}
void look_next(void)                                 /* REC, where PICTURE is AUTO: the next one now */
{
    if (F.on && !F.now)                              /* (REC's own is quicker, and stays so) */
        F.now = 1u;
}
int look_ahead(void) { return F.on && (K.world == W_BOOK || MAZY(K.world)) && !F.scout && ahead.ok ? (int)ahead.world : -1; }            /* what the book leads to, or the picture on the wall: so that what is heard can go there too */
void look_want(int world) { F.want = world >= 0 && F.on ? (uint32_t)world + 1u : 0u; }
void look_leave(void)                                /* REC: a last look at this one */
{
    if (K.lit > 0.35f && F.phase == F_LIVE)
        still_begin();
}
void look_story(uint32_t shade, uint32_t near_, uint32_t base)
{
    F.shade = (float)shade * 0.01f;
    if (near_ != LOOK_SAME) {
        F.near_ = (float)near_ * (1.0f / 255.0f);
        F.base = (float)base * (1.0f / 255.0f);
        F.deep = (uint32_t)(int32_t)(F.base * 16.0f);
        F.wait = 25.0f;
    }
}
void look_deeper(void)                               /* a turn further in; and it is left behind, but not so far as last time */
{
    if (F.shade <= 0.0f)
        return;
    F.base += (0.62f - F.base) * 0.09f;
    F.near_ = fm_minf(F.near_, F.base);
    F.deep++;
    F.to = 0.0f;
    F.wait = span_(30.0f, 70.0f);
}
uint32_t look_near(uint32_t *base)
{
    *base = (uint32_t)(int32_t)(F.base * 255.0f);
    return (uint32_t)(int32_t)(F.near_ * 255.0f);
}
int look_over(void)                                  /* it came, and it is dark: begin again */
{
    if (F.over != 2u)
        return 0;
    F.over = 3u;                                     /* (dark until there is another) */
    F.near_ = F.base = F.p = 0.0f;
    F.deep = 0u;
    return 1;
}
float look_dread(void) { return F.over ? 0.0f : F.shade * fm_clampf((F.p - 0.22f) * 1.3f, 0.0f, 1.0f); }
