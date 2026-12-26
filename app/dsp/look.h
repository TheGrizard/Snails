/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the picture (look.c). 240 x 240, drawn a band of rows at a time into 16-bit pixels as the screen takes them. */
#pragma once
#include <stdint.h>
#include "snail.h"
#ifndef LOOK_HALF
#define LOOK_HALF 120u                             /* (the web player draws it finer) */
#endif
#define LOOK_W (2u * LOOK_HALF)
void look_init(void);                              /* once: where each pixel sits on the spiral */
void look_frame(const view_t *v, float dt);        /* once a frame: light, colour, motion */
void look_band(uint16_t *px, uint32_t y0, uint32_t rows, uint32_t pairs);   /* pairs: two pixels at a time, for speed */
uint32_t look_text(float bright);                  /* a colour of the shell's own for words, 0..1 bright: RGB565 */
