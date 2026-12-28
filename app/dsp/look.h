/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the picture (look.c). 240 x 240: one byte a pixel, kept from frame to frame, inked as the screen takes it. */
#pragma once
#include <stdint.h>
#include "snail.h"
#define LOOK_W 240u
enum { W_LIDS, W_TRAILS, W_SAND, W_MAZE, W_RAIN, W_WOOD, W_SUNKEN, W_ALOFT, W_TILES, W_WATCH, NWORLD };  /* what a shell shows: its seed decides (look_world) */
void look_init(void);
uint32_t look_world(uint32_t seed);
void look_pick(int world);                         /* always this one; -1: the shell's own. Set once before look_init */
void look_frame(const view_t *v, float dt);        /* once a frame: the world moves on */
void look_band(uint16_t *px, uint32_t y0, uint32_t rows);
uint32_t look_text(float bright);                  /* the shell's own ink for words, 0..1: RGB565 */
