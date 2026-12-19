/* Scaffold test: one round screen with a value arc (turn = focus, press = edit, turn = change)
 * and a detail screen. Proves knob input, screen reporting and the state panel work. */
#include "proto.h"

static lv_obj_t *main_scr, *detail_scr, *offline_label, *arc, *value_label;

static void arc_changed(lv_event_t *e)
{
    (void)e;
    lv_label_set_text_fmt(value_label, "%d %%", (int)lv_arc_get_value(arc));
}

static void open_detail(lv_event_t *e)
{
    (void)e;
    lv_screen_load(detail_scr);
    proto_screen("detail");
}

static void back(lv_event_t *e)
{
    (void)e;
    lv_screen_load(main_scr);
    proto_screen("main");
}

static lv_obj_t *round_screen(void)
{
    lv_obj_t *s = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s, lv_color_hex(0x101010), 0);
    lv_obj_set_style_text_color(s, lv_color_hex(0xf0f0f0), 0);
    return s;
}

void ui_init(void)
{
    main_scr = round_screen();

    arc = lv_arc_create(main_scr);
    lv_obj_set_size(arc, 220, 220);
    lv_obj_center(arc);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_value(arc, 40);
    lv_obj_add_event_cb(arc, arc_changed, LV_EVENT_VALUE_CHANGED, NULL);

    value_label = lv_label_create(main_scr);
    lv_obj_set_style_text_font(value_label, &lv_font_montserrat_48, 0);
    lv_obj_align(value_label, LV_ALIGN_CENTER, 0, -10);

    lv_obj_t *btn = lv_button_create(main_scr);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);
    lv_label_set_text(lv_label_create(btn), "Details");
    lv_obj_add_event_cb(btn, open_detail, LV_EVENT_CLICKED, NULL);

    offline_label = lv_label_create(main_scr);
    lv_label_set_text(offline_label, "offline");
    lv_obj_set_style_text_color(offline_label, lv_color_hex(0xff6060), 0);
    lv_obj_align(offline_label, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_add_flag(offline_label, LV_OBJ_FLAG_HIDDEN);

    detail_scr = round_screen();
    lv_obj_t *t = lv_label_create(detail_scr);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_20, 0);
    lv_label_set_text(t, "Detail screen");
    lv_obj_align(t, LV_ALIGN_CENTER, 0, -20);
    lv_obj_t *b = lv_button_create(detail_scr);
    lv_obj_align(b, LV_ALIGN_CENTER, 0, 40);
    lv_label_set_text(lv_label_create(b), "Back");
    lv_obj_add_event_cb(b, back, LV_EVENT_CLICKED, NULL);

    arc_changed(NULL);
    lv_screen_load(main_scr);
    proto_screen("main");
}

static const char *const states[] = { "Online", "Offline", NULL };

const char *proto_state_name(int i)
{
    if (i < 0 || i >= (int)(sizeof states / sizeof states[0])) return NULL;
    return states[i];
}

void proto_set_state(int state)
{
    if (state == 1) lv_obj_remove_flag(offline_label, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(offline_label, LV_OBJ_FLAG_HIDDEN);
}
