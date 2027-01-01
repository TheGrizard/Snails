/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the picture (look.c). 240 x 240: one byte a pixel, kept from frame to frame, inked as the screen takes it. */
#pragma once
#include <stdint.h>
#include "snail.h"
#define LOOK_W 240u
enum { W_LIDS, W_TRAILS, W_SAND, W_MAZE, W_RAIN, W_WOOD, W_SUNKEN, W_ALOFT, W_TILES, W_WATCH, W_RUSH, W_HOUSE, W_TUBE, W_VOID, W_LIFT, W_SHORE, W_BOOK, NWORLD };  /* what a shell shows: its seed decides (look_world) */
void look_init(void);
uint32_t look_world(uint32_t seed);
void look_pick(int world);                         /* always this one; -1: the shell's own. Set once before look_init */
void look_cover(void);                   /* after look_pick, before the first frame: the book first, that opens */
#define LOOK_FILM (-2)                              /* look_pick: all of them, one into another */
void look_cut(void);                               /* the same, and at once: a dip to black, and there it is */
int look_ahead(void);                     /* the picture that the book leads to, if it is in the book; or -1 */
void look_next(void);                              /* REC, where PICTURE is AUTO: the next one, now */
void look_want(int world);                         /* and there, the next is to be this one (-1: any) */
void look_leave(void);                             /* a new shell is coming: a last look at this picture is kept */
/* the story (film.h). shade 0..100: how much of it (0: none); near, base 0..255: how near it is, and how near a new shell leaves it. Kept by the app */
#define LOOK_SAME 0xFFFFu                          /* near: leave it as it is */
void look_story(uint32_t shade, uint32_t near_, uint32_t base);
void look_deeper(void);                            /* REC */
uint32_t look_near(uint32_t *base);
int look_over(void);                               /* 1, once: it has come. Back to the first shell */
float look_dread(void);                            /* for snail_dread */
void look_frame(const view_t *v, float dt);        /* once a frame: the world moves on */
void look_band(uint16_t *px, uint32_t y0, uint32_t rows);
uint32_t look_text(float bright);                  /* the shell's own ink for words, 0..1: RGB565 */
