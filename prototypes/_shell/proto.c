/* Browser HAL for all prototypes: SDL window at the device size, mouse, mouse wheel (= rotary
 * encoder) and keyboard in one default group, Emscripten main loop, and the hooks the page uses. */
#include <SDL2/SDL.h>
#include <emscripten.h>
#include <stdio.h>
#include "proto.h"

static char info_json[512];

static void loop(void)
{
    lv_timer_handler();
}

void proto_screen(const char *screen_id)
{
    EM_ASM({
        if (typeof window !== 'undefined' && window.protoScreen) window.protoScreen(UTF8ToString($0));
    }, screen_id);
}

EMSCRIPTEN_KEEPALIVE const char *proto_info(void)
{
    snprintf(info_json, sizeof info_json,
             "{\"issue\":%d,\"version\":\"%s\",\"title\":\"%s\",\"repo\":\"%s\","
             "\"width\":%d,\"height\":%d,\"round\":%s}",
             PROTO_ISSUE, PROTO_VERSION, PROTO_TITLE, PROTO_REPO, PROTO_WIDTH, PROTO_HEIGHT,
             PROTO_ROUND ? "true" : "false");
    return info_json;
}

int main(void)
{
    lv_init();

    /* By default SDL takes every key on the page, so nobody could type in the feedback box.
     * Listen on the canvas only. Must be set before the window is created. */
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");

    lv_display_t *disp = lv_sdl_window_create(PROTO_WIDTH, PROTO_HEIGHT);
    (void)disp;

    lv_group_t *g = lv_group_create();
    lv_group_set_default(g);
    /* Each screen has exactly one focusable hotspot (see focus_only() in the
     * prototypes) that rotation always adjusts - there is no Tab-style
     * navigation between widgets. Keep the group permanently in "editing"
     * mode so the encoder (mouse wheel) forwards rotation as LV_KEY_LEFT/
     * RIGHT to that hotspot instead of trying to move focus between group
     * members (of which there is only ever one). */
    lv_group_set_editing(g, true);

    lv_indev_t *mouse = lv_sdl_mouse_create();
    lv_indev_set_group(mouse, g);
    lv_indev_t *wheel = lv_sdl_mousewheel_create(); /* encoder: turn = wheel, press = wheel click */
    lv_indev_set_group(wheel, g);
    lv_indev_t *keys = lv_sdl_keyboard_create();     /* arrows = turn, Enter = press */
    lv_indev_set_group(keys, g);

    ui_init();

    EM_ASM({ if (window.protoReady) window.protoReady(); });
    emscripten_set_main_loop(loop, 0, 1);
    return 0;
}
