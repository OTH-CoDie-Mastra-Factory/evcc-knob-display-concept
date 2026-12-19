/* Glue between a prototype and the browser page (prototypes/_shell/shell.html).
 *
 * A prototype implements:
 *   void ui_init(void);                    build the first screen
 *   void proto_set_state(int state);       switch the simulated product state (state panel buttons)
 *   const char *proto_state_name(int i);   name of state i, NULL after the last one
 * and calls proto_screen("<screen-id>") whenever a screen is shown, so the feedback box
 * knows which screen a note is about.
 *
 * Keep ui_*.c free of anything browser-specific: only LVGL calls and these functions, so the UI
 * code can later move to the device.
 */
#pragma once

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void ui_init(void);
void proto_set_state(int state);
const char *proto_state_name(int i);

/* Provided by proto.c */
void proto_screen(const char *screen_id);
const char *proto_info(void);

#ifdef __cplusplus
}
#endif
