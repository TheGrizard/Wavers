/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "WAVERS"
#define APP_SPLASH_RGB RGB(232, 110, 192)
#define APP_SPLASH                       /* our own first screen (app_splash): the rings winding on */
void app_splash(void);
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
/* Bluetooth MIDI (fm1.toml ble, the own stack): off unless BT MIDI is FIND ME or HOST (ARP three times); its record
 * kept nowhere (no pairing: nothing to keep). As After Images' and Bubble Gardens' */
#define APP_BLE_STORE
#define APP_BTDEV                        /* HOST: Bluetooth MIDI devices found and connected (lib/btdev.h) */
int app_bt_at_boot(void);
#define APP_BLE_AT_BOOT (app_bt_at_boot())
#define APP_CANVAS_PX (240u * 60u)       /* the screen drawn in bands of 60 rows: the RAM goes to the tape */

/* the store: the settings (the patch playing, the saved ones, MIDI) and the panel's calibration */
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
