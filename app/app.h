/* SPDX-License-Identifier: MPL-2.0 */
/* Snails: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "SNAILS"
#define APP_SPLASH_RGB RGB(190, 170, 235)
#define APP_SPLASH                       /* our own first screen: dark; the shell then grows out of it */
void app_splash(void);
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 60u)       /* the screen in four bands: the pool's RAM goes to the sound */
#define APP_TICK                         /* 1 kHz: CLOCK OUT, even to the millisecond */
void app_tick(void);
#define APP_DIM_LEVELS                   /* the keys' glow at any brightness: they breathe */

/* the store: the shell playing, and the panel's calibration */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

/* the contract: the platform calls these */
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks (host/plat_host.c "expect") */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
