/* evcc knob remote (issue #1): Home / mode picker / SoC limit editor / energy flow / plan,
 * for both the 1.28" knob-only device (PROTO_TOUCH=0) and the 2.1" knob+touch device
 * (PROTO_TOUCH=1), following the andig/evcc-knob concept. Mock data only, no network I/O.
 * UI strings are German (demo.evcc.io terminology), ASCII-only (no umlauts/eszett - the
 * built-in LVGL Montserrat fonts only cover Latin + icon glyphs, not Latin-1 supplement).
 *
 * Knob model (both devices):
 *  - Energy flow is the first screen shown on boot; Home remains reachable via the cycle below.
 *  - Home: rotate opens the mode picker and previews the next/previous mode; press confirms.
 *  - Home: a press under 1s (no mode pick pending) cycles Home -> Energy flow -> Plan -> Home;
 *    a press held longer opens the SoC limit editor. (Open question for feedback: the brief's
 *    input table has these two on the same gesture; this prototype disambiguates by duration.)
 *  - Energy flow / Plan: any press moves on (Energy -> Plan -> Home).
 *  - Mode picker / limit editor: rotate changes the pending value, press confirms, 3s idle
 *    auto-confirms (matches andig/evcc-knob's picker timeout).
 * Touch (2.1" only) mirrors all of the above directly: page dots, tap the mode chip, tap the ring.
 */
#include "proto.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifndef PROTO_TOUCH
#define PROTO_TOUCH 0
#endif

#define PROTO_TAU 6.2831853071795864f

#define SZ PROTO_WIDTH /* both targets are square */

/* LVGL's builtin sprintf (LV_STDLIB_BUILTIN) has no %f support, so format
 * one-decimal kW values by hand instead of using lv_label_set_text_fmt("%.1f"). */
static void fmt_kw(char *buf, size_t n, float kw, bool force_sign)
{
    bool neg = kw < 0.0f;
    float av = neg ? -kw : kw;
    int tenths = (int)(av * 10.0f + 0.5f);
    const char *sign = neg ? "-" : (force_sign ? "+" : "");
    snprintf(buf, n, "%s%d.%d", sign, tenths / 10, tenths % 10);
}

/* ---------------------------------------------------------------------- */
/* Mock data model, one static snapshot per simulated product state.      */
/* ---------------------------------------------------------------------- */

typedef struct {
    bool connected, charging, error, soc_known;
    int soc;        /* 0-100, when soc_known */
    int limit_pct;  /* 0-100 step 5, when soc_known */
    int limit_kwh;  /* 0-60 step 5, when !soc_known */
    int mode;       /* 0..4, see MODE_NAMES */
    int phases;     /* active phase count, 0-3 */
    float car_kw, home_kw, pv_kw, grid_kw, batt_kw; /* batt_kw > 0 = discharging */
    int batt_soc;
    const char *departure, *window, *vehicle; /* vehicle: NULL when no car is connected */
    int target_pct, target_kwh;
    bool has_plan;
} app_state_t;

static app_state_t S;

static const char *const LOADPOINT_NAME = "Garage";
static const char *const MODE_NAMES[5] = { "Aus", "Smart", "Min+Solar", "Smart max", "Schnell" };
static const uint32_t MODE_COLORS[5] = { 0x6b7280, 0x35c46a, 0x35c46a, 0x35c46a, 0xff8a3a };

static void load_scenario(int idx)
{
    memset(&S, 0, sizeof S);
    S.phases = 3;
    S.departure = "07:00";
    switch (idx) {
    case 0: /* Charging */
        S.connected = true; S.charging = true; S.soc_known = true;
        S.soc = 62; S.limit_pct = 80; S.mode = 1; S.target_pct = 80; S.vehicle = "Model Y";
        S.car_kw = 7.4f; S.home_kw = 0.6f; S.pv_kw = 3.2f; S.grid_kw = 4.6f; S.batt_kw = -0.4f; S.batt_soc = 54;
        S.window = "02:00-05:30"; S.has_plan = true;
        break;
    case 1: /* Connected, not charging */
        S.connected = true; S.charging = false; S.soc_known = true;
        S.soc = 55; S.limit_pct = 80; S.mode = 1; S.target_pct = 80; S.vehicle = "Model Y";
        S.home_kw = 1.3f; S.pv_kw = 0.4f; S.grid_kw = 0.9f; S.batt_kw = 0.0f; S.batt_soc = 48;
        S.window = "02:00-05:30"; S.has_plan = true;
        break;
    case 2: /* Not connected */
        S.connected = false; S.charging = false; S.soc_known = false; S.mode = 0;
        S.home_kw = 1.3f; S.pv_kw = 1.1f; S.grid_kw = 0.2f; S.batt_kw = 0.0f; S.batt_soc = 48;
        S.has_plan = false;
        break;
    case 3: /* evcc unreachable / error */
        S.connected = true; S.charging = false; S.error = true; S.soc_known = true;
        S.soc = 55; S.limit_pct = 80; S.mode = 1; S.target_pct = 80; S.vehicle = "Model Y";
        S.home_kw = 1.3f; S.pv_kw = 0.4f; S.grid_kw = 0.9f; S.batt_soc = 48;
        S.window = "02:00-05:30"; S.has_plan = true;
        break;
    case 4: /* SoC unknown */
        S.connected = true; S.charging = true; S.soc_known = false; S.mode = 3; S.target_kwh = 40;
        S.limit_kwh = 40; S.vehicle = "Model Y";
        S.car_kw = 3.7f; S.home_kw = 0.6f; S.pv_kw = 2.0f; S.grid_kw = 1.9f; S.batt_kw = -0.3f; S.batt_soc = 60;
        S.window = "02:00-05:30"; S.has_plan = true;
        break;
    }
}

/* 24h price clock, shared mock curve: cheapest third (dark green) and the planned charging
 * window (bright green, a subset of the cheap hours) are fixed for this prototype. */
static const bool CHEAP_HOUR[24] = {
    0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
static const bool PLANNED_HOUR[24] = {
    0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* ---------------------------------------------------------------------- */
/* Screens, encoder group and shared navigation helpers.                  */
/* ---------------------------------------------------------------------- */

enum { SCR_HOME, SCR_MODE, SCR_LIMIT, SCR_ENERGY, SCR_PLAN };
static int cur_screen = SCR_HOME;

static lv_group_t *G;
static lv_obj_t *scr_home, *scr_mode, *scr_limit, *scr_energy, *scr_plan;

static lv_obj_t *cur_focus_obj;
static void focus_only(lv_obj_t *obj)
{
    if (cur_focus_obj == obj) { lv_group_focus_obj(obj); return; }
    if (cur_focus_obj) lv_group_remove_obj(cur_focus_obj);
    lv_group_add_obj(G, obj);
    lv_group_focus_obj(obj);
    cur_focus_obj = obj;
}

static uint32_t press_start_tick;
static void nav_pressed_cb(lv_event_t *e) { (void)e; press_start_tick = lv_tick_get(); }

static void enter_home(void);
static void enter_mode(int preview);
static void enter_limit(void);
static void enter_energy(void);
static void enter_plan(void);

static void nav_released_cb(lv_event_t *e)
{
    (void)e;
    uint32_t held = lv_tick_elaps(press_start_tick);
    switch (cur_screen) {
    case SCR_HOME:
        if (held < 1000) enter_energy();
        else enter_limit();
        break;
    case SCR_ENERGY: enter_plan(); break;
    case SCR_PLAN: enter_home(); break;
    default: break;
    }
}

static void home_key_cb(lv_event_t *e)
{
    uint32_t key = lv_event_get_key(e);
    if (key == LV_KEY_RIGHT) enter_mode((S.mode + 1) % 5);
    else if (key == LV_KEY_LEFT) enter_mode((S.mode + 4) % 5);
}

/* ---------------------------------------------------------------------- */
/* Small drawing helpers: a ring is built from static coloured arc         */
/* segments (not LVGL's value/indicator semantics) so any screen can show  */
/* a multi-coloured ring without touching a "current value".               */
/* ---------------------------------------------------------------------- */

#define RING_MARGIN (SZ / 15)
#define RING_WIDTH  (SZ / 13)

static lv_obj_t *ring_segment(lv_obj_t *parent, float from_frac, float to_frac, int width, uint32_t color, lv_opa_t opa)
{
    lv_obj_t *a = lv_arc_create(parent);
    lv_obj_set_clickable(a, false);
    lv_obj_set_size(a, SZ - 2 * RING_MARGIN, SZ - 2 * RING_MARGIN);
    lv_obj_center(a);
    lv_arc_set_rotation(a, 270); /* 0 degrees = 12 o'clock, clockwise */
    lv_arc_set_bg_angles(a, (int16_t)(from_frac * 360.0f), (int16_t)(to_frac * 360.0f));
    lv_obj_set_style_arc_width(a, width, LV_PART_MAIN);
    lv_obj_set_style_arc_color(a, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(a, opa, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(a, false, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_INDICATOR);
    /* The knob is a filled circle drawn via bg_opa/bg_color (not an arc
     * stroke), defaulting to the theme's accent color - hiding only arc_opa
     * above left a small solid dot visible at each segment's start angle. */
    lv_obj_set_style_bg_opa(a, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_KNOB);
    return a;
}

/* Reference-style segmented/dashed ring: N short ticks with gaps, lit up to
 * fill_frac in lit_color and dim beyond it in dim_color (see andig/evcc-knob's
 * Home and energy-flow rings). */
#define RING_TICKS 16

static void draw_dash_ring(lv_obj_t *parent, float fill_frac, uint32_t lit_color, uint32_t dim_color, int width, lv_opa_t opa)
{
    float tick = 1.0f / RING_TICKS;
    float gap = tick * 0.12f;
    for (int i = 0; i < RING_TICKS; i++) {
        float from = i * tick + gap * 0.5f;
        float to = (i + 1) * tick - gap * 0.5f;
        bool lit = to <= fill_frac + 0.001f;
        ring_segment(parent, from, to, width, lit ? lit_color : dim_color, opa);
    }
}

/* Small hollow dot marking a fixed position on the ring (e.g. the charge
 * limit), reference style, instead of a filled arc blob. */
static int ring_radius(void) { return SZ / 2 - RING_MARGIN - RING_WIDTH / 2; }

static lv_obj_t *ring_dot_marker(lv_obj_t *parent, float frac, uint32_t color)
{
    lv_obj_t *d = lv_obj_create(parent);
    lv_obj_remove_style_all(d);
    int sz = RING_WIDTH - 4;
    lv_obj_set_size(d, sz, sz);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(d, 2, 0);
    lv_obj_set_style_border_color(d, lv_color_hex(color), 0);
    lv_obj_set_clickable(d, false);
    float ang = frac * PROTO_TAU;
    int r = ring_radius();
    int dx = (int)(r * sinf(ang));
    int dy = (int)(-r * cosf(ang));
    lv_obj_align(d, LV_ALIGN_CENTER, dx, dy);
    return d;
}

static lv_obj_t *round_screen(void)
{
    lv_obj_t *s = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s, lv_color_hex(0x0a0d10), 0);
    lv_obj_set_style_text_color(s, lv_color_hex(0xf0f0f0), 0);
    lv_obj_set_style_border_width(s, 0, 0);
    lv_obj_set_style_radius(s, 0, 0);
    lv_obj_set_style_pad_all(s, 0, 0);
    return s;
}

static lv_obj_t *full_hotspot(lv_obj_t *parent)
{
    lv_obj_t *h = lv_obj_create(parent);
    lv_obj_remove_style_all(h);
    lv_obj_set_size(h, SZ, SZ);
    lv_obj_center(h);
    lv_obj_set_clickable(h, true);
    lv_obj_set_style_bg_opa(h, LV_OPA_TRANSP, 0);
    return h;
}

#if PROTO_TOUCH
/* No on-screen page-dot indicator (removed per feedback: reference has no
 * dot rows at all). Touch navigation is tap-to-advance (full_hotspot) plus
 * the direct ring/mode-chip taps below. */
#endif

/* ---------------------------------------------------------------------- */
/* Home: SoC ring with a limit marker, mode chip, charge/connection state. */
/* ---------------------------------------------------------------------- */

static lv_obj_t *home_hotspot;
static lv_obj_t *home_ring_layer;
static lv_obj_t *home_name_lbl;
static lv_obj_t *home_center_lbl, *home_sub_lbl;
static lv_obj_t *home_mode_chip, *home_mode_lbl;
static lv_obj_t *home_err_banner;
#if PROTO_TOUCH
static lv_obj_t *home_ring_tap;
#endif

static void mode_chip_clicked_cb(lv_event_t *e) { (void)e; enter_mode(S.mode); }
static void ring_tap_cb(lv_event_t *e) { (void)e; enter_limit(); }

static void refresh_home(void)
{
    lv_obj_clean(home_ring_layer);

    if (S.error) {
        /* Unreachable: don't show a ring fill, SoC, limit or mode that we don't
         * actually know to be current - just a dim ring and the error banner. */
        draw_dash_ring(home_ring_layer, 0.0f, 0x35c46a, 0x232a30, RING_WIDTH, LV_OPA_COVER);
        lv_label_set_text(home_center_lbl, "--");
        lv_label_set_text(home_sub_lbl, "");
        lv_obj_set_hidden(home_mode_chip, true);
        lv_obj_set_hidden(home_err_banner, false);
        return;
    }
    lv_obj_set_hidden(home_err_banner, true);
    lv_obj_set_hidden(home_mode_chip, false);

    uint32_t lit_color = S.charging ? 0x35c46a : 0x2a9c54;
    if (S.soc_known && S.connected) {
        draw_dash_ring(home_ring_layer, S.soc / 100.0f, lit_color, 0x232a30, RING_WIDTH, LV_OPA_COVER);
        ring_dot_marker(home_ring_layer, S.limit_pct / 100.0f, 0xffffff);
    } else {
        draw_dash_ring(home_ring_layer, 0.0f, lit_color, 0x232a30, RING_WIDTH, LV_OPA_COVER);
    }

    static char vehicle_buf[32];
    snprintf(vehicle_buf, sizeof vehicle_buf, LV_SYMBOL_DRIVE " %s", S.vehicle ? S.vehicle : "Kein Fahrzeug");
    const char *vehicle = vehicle_buf;
    if (!S.connected) {
        lv_label_set_text(home_center_lbl, "--");
        lv_label_set_text(home_sub_lbl, "Nicht verbunden");
    } else if (S.charging) {
        char kw[16]; fmt_kw(kw, sizeof kw, S.car_kw, false);
        lv_label_set_text_fmt(home_center_lbl, "%s kW", kw);
        if (S.soc_known) lv_label_set_text_fmt(home_sub_lbl, "%s - %d %%\nLimit %d %%", vehicle, S.soc, S.limit_pct);
        else lv_label_set_text_fmt(home_sub_lbl, "%s\nLimit %d kWh", vehicle, S.limit_kwh);
    } else if (!S.soc_known) {
        lv_label_set_text(home_center_lbl, "--");
        lv_label_set_text_fmt(home_sub_lbl, "%s\nLimit %d kWh", vehicle, S.limit_kwh);
    } else {
        lv_label_set_text_fmt(home_center_lbl, "%d %%", S.soc);
        lv_label_set_text_fmt(home_sub_lbl, "%s\nLimit %d %%", vehicle, S.limit_pct);
    }

    lv_label_set_text(home_mode_lbl, MODE_NAMES[S.mode]);
    lv_obj_set_style_bg_color(home_mode_chip, lv_color_hex(MODE_COLORS[S.mode]), 0);
}

/* Fixed pixel heights/gaps: text is drawn at a fixed point size on both
 * displays, so the stack's own size must be fixed pixels too (only its
 * position scales with SZ, to stay centered - see the v9 journal entry
 * for why mixing the two broke the Energy screen). Stacking the whole
 * block around the screen's vertical center, instead of growing it
 * downward from CENTER, is what keeps "Garage" (and everything below
 * it) inside the ring's safe disk on both devices. */
#define HOME_NAME_H   17
#define HOME_GAP1     4
#define HOME_CENTER_H 56
#define HOME_GAP2     4
#define HOME_SUB_H    34
#define HOME_GAP3     8
#define HOME_CHIP_H   26
#define HOME_STACK_H  (HOME_NAME_H + HOME_GAP1 + HOME_CENTER_H + HOME_GAP2 + HOME_SUB_H + HOME_GAP3 + HOME_CHIP_H)
#define HOME_TOP_Y    (SZ / 2 - HOME_STACK_H / 2)

static lv_obj_t *build_home(void)
{
    lv_obj_t *s = round_screen();

    home_hotspot = full_hotspot(s);
    lv_obj_add_event_cb(home_hotspot, home_key_cb, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(home_hotspot, nav_pressed_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(home_hotspot, nav_released_cb, LV_EVENT_RELEASED, NULL);

    home_ring_layer = lv_obj_create(s);
    lv_obj_remove_style_all(home_ring_layer);
    lv_obj_set_size(home_ring_layer, SZ, SZ);
    lv_obj_center(home_ring_layer);

    home_name_lbl = lv_label_create(s);
    lv_label_set_text_fmt(home_name_lbl, LV_SYMBOL_HOME " %s", LOADPOINT_NAME);
    lv_obj_set_style_text_font(home_name_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(home_name_lbl, lv_color_hex(0x9aa5ae), 0);
    lv_obj_set_style_text_align(home_name_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(home_name_lbl, LV_ALIGN_TOP_MID, 0, HOME_TOP_Y);

    home_center_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(home_center_lbl, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_align(home_center_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(home_center_lbl, LV_ALIGN_TOP_MID, 0, HOME_TOP_Y + HOME_NAME_H + HOME_GAP1);

    home_sub_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(home_sub_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(home_sub_lbl, lv_color_hex(0xb7c0c8), 0);
    lv_obj_set_style_text_align(home_sub_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(home_sub_lbl, LV_ALIGN_TOP_MID, 0,
                 HOME_TOP_Y + HOME_NAME_H + HOME_GAP1 + HOME_CENTER_H + HOME_GAP2);

    home_mode_chip = lv_button_create(s);
    /* Sized to stay clear of the ring at this stack position - see the
     * centered-stack pixel check in the v10 journal entry. */
    lv_obj_set_size(home_mode_chip, SZ * 2 / 5, HOME_CHIP_H);
    lv_obj_align(home_mode_chip, LV_ALIGN_TOP_MID, 0,
                 HOME_TOP_Y + HOME_NAME_H + HOME_GAP1 + HOME_CENTER_H + HOME_GAP2 + HOME_SUB_H + HOME_GAP3);
    lv_obj_set_style_radius(home_mode_chip, LV_RADIUS_CIRCLE, 0);
    home_mode_lbl = lv_label_create(home_mode_chip);
    lv_obj_set_style_text_font(home_mode_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(home_mode_lbl);
    lv_obj_set_clickable(home_mode_chip, false); /* visual only on the knob build */

    home_err_banner = lv_label_create(s);
    lv_label_set_text(home_err_banner, "evcc unreachable");
    lv_obj_set_style_text_font(home_err_banner, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(home_err_banner, lv_color_hex(0xff5a5a), 0);
    lv_obj_align(home_err_banner, LV_ALIGN_CENTER, 0, SZ / 5);

#if PROTO_TOUCH
    home_ring_tap = lv_obj_create(s);
    lv_obj_remove_style_all(home_ring_tap);
    lv_obj_set_size(home_ring_tap, SZ - 2 * RING_MARGIN, SZ - 2 * RING_MARGIN);
    lv_obj_set_style_radius(home_ring_tap, LV_RADIUS_CIRCLE, 0);
    lv_obj_center(home_ring_tap);
    lv_obj_set_clickable(home_ring_tap, true);
    lv_obj_add_event_cb(home_ring_tap, ring_tap_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_set_clickable(home_mode_chip, true);
    lv_obj_add_event_cb(home_mode_chip, mode_chip_clicked_cb, LV_EVENT_CLICKED, NULL);
#endif

    return s;
}

static void enter_home(void)
{
    cur_screen = SCR_HOME;
    refresh_home();
    lv_screen_load(scr_home);
    proto_screen("home");
    focus_only(home_hotspot);
}

/* ---------------------------------------------------------------------- */
/* Mode picker: rotate previews Off/Smart/Smart 1x/Smart max/Fast, press   */
/* confirms, 3s idle auto-confirms the previewed mode.                     */
/* ---------------------------------------------------------------------- */

static lv_obj_t *mode_hotspot, *mode_ring_layer;
static lv_obj_t *mode_prev_lbl, *mode_cur_lbl, *mode_next_lbl;
static int mode_preview;
static lv_timer_t *mode_idle_timer;
static uint32_t mode_last_activity;

/* Reference style: the selected mode is a single large, coloured headline;
 * the previous/next modes show small and grey above/below it (not a list of
 * equal-sized rows), like a one-item-visible carousel. */
static void render_mode_preview(void)
{
    int prev = (mode_preview + 4) % 5, next = (mode_preview + 1) % 5;
    static char cur_buf[24];
    lv_label_set_text(mode_prev_lbl, MODE_NAMES[prev]);
    snprintf(cur_buf, sizeof cur_buf, LV_SYMBOL_CHARGE " %s", MODE_NAMES[mode_preview]);
    lv_label_set_text(mode_cur_lbl, cur_buf);
    lv_label_set_text(mode_next_lbl, MODE_NAMES[next]);
    lv_obj_set_style_text_color(mode_cur_lbl, lv_color_hex(MODE_COLORS[mode_preview]), 0);
    /* "Min+Solar"/"Smart max"/"Schnell" are too wide for the ring at 48pt on
     * the 1.28" display (would overflow past the safe circle); drop to 28pt
     * for names longer than 6 chars instead of overlapping the ring. */
    const lv_font_t *cur_font = strlen(MODE_NAMES[mode_preview]) > 6
        ? &lv_font_montserrat_28 : &lv_font_montserrat_48;
    lv_obj_set_style_text_font(mode_cur_lbl, cur_font, 0);
}

static void confirm_mode(int idx)
{
    S.mode = idx;
    if (mode_idle_timer) lv_timer_pause(mode_idle_timer);
    enter_home();
}

static void mode_idle_cb(lv_timer_t *t)
{
    (void)t;
    if (cur_screen != SCR_MODE) return;
    if (lv_tick_elaps(mode_last_activity) > 3000) confirm_mode(mode_preview);
}

static void mode_key_cb(lv_event_t *e)
{
    uint32_t key = lv_event_get_key(e);
    if (key == LV_KEY_RIGHT) mode_preview = (mode_preview + 1) % 5;
    else if (key == LV_KEY_LEFT) mode_preview = (mode_preview + 4) % 5;
    else return;
    mode_last_activity = lv_tick_get();
    render_mode_preview();
}

static void mode_pressed_cb(lv_event_t *e) { (void)e; mode_last_activity = lv_tick_get(); }
static void mode_released_cb(lv_event_t *e) { (void)e; confirm_mode(mode_preview); }

#if PROTO_TOUCH
static void mode_prev_tap_cb(lv_event_t *e)
{
    (void)e;
    mode_preview = (mode_preview + 4) % 5;
    mode_last_activity = lv_tick_get();
    render_mode_preview();
}

static void mode_next_tap_cb(lv_event_t *e)
{
    (void)e;
    mode_preview = (mode_preview + 1) % 5;
    mode_last_activity = lv_tick_get();
    render_mode_preview();
}

static void mode_cur_tap_cb(lv_event_t *e) { (void)e; confirm_mode(mode_preview); }
#endif

static lv_obj_t *build_mode(void)
{
    lv_obj_t *s = round_screen();

    mode_hotspot = full_hotspot(s);
    lv_obj_add_event_cb(mode_hotspot, mode_key_cb, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(mode_hotspot, mode_pressed_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(mode_hotspot, mode_released_cb, LV_EVENT_RELEASED, NULL);

    mode_ring_layer = lv_obj_create(s);
    lv_obj_remove_style_all(mode_ring_layer);
    lv_obj_set_size(mode_ring_layer, SZ, SZ);
    lv_obj_center(mode_ring_layer);
    draw_dash_ring(mode_ring_layer, 0.0f, 0x35c46a, 0x232a30, RING_WIDTH, LV_OPA_COVER);

    lv_obj_t *title = lv_label_create(s);
    lv_label_set_text(title, "Modus");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x9aa5ae), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, SZ / 6);

    mode_prev_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(mode_prev_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(mode_prev_lbl, lv_color_hex(0x6b7680), 0);
    lv_obj_align(mode_prev_lbl, LV_ALIGN_CENTER, 0, -SZ / 5);

    mode_cur_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(mode_cur_lbl, &lv_font_montserrat_48, 0);
    lv_obj_align(mode_cur_lbl, LV_ALIGN_CENTER, 0, 0);

    mode_next_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(mode_next_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(mode_next_lbl, lv_color_hex(0x6b7680), 0);
    lv_obj_align(mode_next_lbl, LV_ALIGN_CENTER, 0, SZ / 5);

#if PROTO_TOUCH
    lv_obj_set_clickable(mode_prev_lbl, true);
    lv_obj_add_event_cb(mode_prev_lbl, mode_prev_tap_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_clickable(mode_next_lbl, true);
    lv_obj_add_event_cb(mode_next_lbl, mode_next_tap_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_clickable(mode_cur_lbl, true);
    lv_obj_add_event_cb(mode_cur_lbl, mode_cur_tap_cb, LV_EVENT_CLICKED, NULL);
#endif

    return s;
}

static void enter_mode(int preview)
{
    cur_screen = SCR_MODE;
    mode_preview = preview;
    render_mode_preview();
    lv_screen_load(scr_mode);
    proto_screen("mode");
    focus_only(mode_hotspot);
    mode_last_activity = lv_tick_get();
    if (!mode_idle_timer) mode_idle_timer = lv_timer_create(mode_idle_cb, 200, NULL);
    lv_timer_resume(mode_idle_timer);
}

/* ---------------------------------------------------------------------- */
/* SoC limit editor: rotate +/-5% (or +/-5 kWh when SoC is unknown),       */
/* press confirms, 3s idle auto-confirms.                                 */
/* ---------------------------------------------------------------------- */

static lv_obj_t *limit_hotspot;
static lv_obj_t *limit_arc;
static lv_obj_t *limit_value_lbl, *limit_caption_lbl;
static int limit_preview;
static lv_timer_t *limit_idle_timer;
static uint32_t limit_last_activity;

static void render_limit_preview(void)
{
    if (S.soc_known) {
        lv_arc_set_range(limit_arc, 0, 100);
        lv_arc_set_value(limit_arc, limit_preview);
        lv_label_set_text_fmt(limit_value_lbl, "%d %%", limit_preview);
        lv_label_set_text(limit_caption_lbl, LV_SYMBOL_CHARGE " Ladelimit");
    } else {
        lv_arc_set_range(limit_arc, 0, 60);
        lv_arc_set_value(limit_arc, limit_preview);
        lv_label_set_text_fmt(limit_value_lbl, "%d kWh", limit_preview);
        lv_label_set_text(limit_caption_lbl, LV_SYMBOL_CHARGE " Ladeziel");
    }
}

static void confirm_limit(void)
{
    if (S.soc_known) S.limit_pct = limit_preview;
    else S.limit_kwh = limit_preview;
    if (limit_idle_timer) lv_timer_pause(limit_idle_timer);
    enter_home();
}

static void limit_idle_cb(lv_timer_t *t)
{
    (void)t;
    if (cur_screen != SCR_LIMIT) return;
    if (lv_tick_elaps(limit_last_activity) > 3000) confirm_limit();
}

static void limit_key_cb(lv_event_t *e)
{
    uint32_t key = lv_event_get_key(e);
    int step = S.soc_known ? 5 : 5;
    int max = S.soc_known ? 100 : 60;
    if (key == LV_KEY_RIGHT) limit_preview += step;
    else if (key == LV_KEY_LEFT) limit_preview -= step;
    else return;
    if (limit_preview < 0) limit_preview = 0;
    if (limit_preview > max) limit_preview = max;
    limit_last_activity = lv_tick_get();
    render_limit_preview();
}

static void limit_pressed_cb(lv_event_t *e) { (void)e; limit_last_activity = lv_tick_get(); }
static void limit_released_cb(lv_event_t *e) { (void)e; confirm_limit(); }

static lv_obj_t *build_limit(void)
{
    lv_obj_t *s = round_screen();

    limit_hotspot = full_hotspot(s);
    lv_obj_add_event_cb(limit_hotspot, limit_key_cb, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(limit_hotspot, limit_pressed_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(limit_hotspot, limit_released_cb, LV_EVENT_RELEASED, NULL);

    limit_arc = lv_arc_create(s);
    lv_obj_set_clickable(limit_arc, false);
    lv_obj_set_size(limit_arc, SZ - 2 * RING_MARGIN, SZ - 2 * RING_MARGIN);
    lv_obj_center(limit_arc);
    lv_arc_set_rotation(limit_arc, 270);
    lv_arc_set_bg_angles(limit_arc, 0, 360);
    lv_obj_set_style_arc_width(limit_arc, RING_WIDTH, LV_PART_MAIN);
    lv_obj_set_style_arc_color(limit_arc, lv_color_hex(0x24303a), LV_PART_MAIN);
    lv_obj_set_style_arc_width(limit_arc, RING_WIDTH, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(limit_arc, lv_color_hex(0x35c46a), LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(limit_arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_bg_opa(limit_arc, LV_OPA_TRANSP, LV_PART_KNOB);

    limit_value_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(limit_value_lbl, &lv_font_montserrat_48, 0);
    lv_obj_align(limit_value_lbl, LV_ALIGN_CENTER, 0, -SZ / 24);

    limit_caption_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(limit_caption_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(limit_caption_lbl, lv_color_hex(0x9aa5ae), 0);
    lv_obj_align_to(limit_caption_lbl, limit_value_lbl, LV_ALIGN_OUT_BOTTOM_MID, 0, 4);

    return s;
}

static void enter_limit(void)
{
    cur_screen = SCR_LIMIT;
    limit_preview = S.soc_known ? S.limit_pct : S.limit_kwh;
    render_limit_preview();
    lv_screen_load(scr_limit);
    proto_screen("limit");
    focus_only(limit_hotspot);
    limit_last_activity = lv_tick_get();
    if (!limit_idle_timer) limit_idle_timer = lv_timer_create(limit_idle_cb, 200, NULL);
    lv_timer_resume(limit_idle_timer);
}

/* ---------------------------------------------------------------------- */
/* Energy flow: ring shares (self-used solar, battery discharge, grid      */
/* import, solar export) plus the numbers behind them.                    */
/* ---------------------------------------------------------------------- */

static lv_obj_t *energy_hotspot, *energy_ring_layer;
static lv_obj_t *energy_headline_lbl, *energy_word_lbl, *energy_caption_lbl;
static lv_obj_t *energy_rows[4];
static lv_obj_t *energy_row_names[4];

/* All stack sizes below are FIXED pixel heights, not SZ-proportional: the
 * row/label text itself is drawn at a fixed point size on both displays, so
 * sizing the boxes around it as a fraction of SZ (the old approach) made
 * them much taller than the text on the larger 480px display, leaving huge
 * empty gaps between rows. Only the stack's *position* is centered using SZ
 * so it still sits mid-ring on both display sizes.
 * "X.X kW" and "Sonne" are two separate lines (not one "X.X kW Sonne"
 * label) and width-constrained + center-aligned so the text can never run
 * into the ring, however long the formatted number gets. */
#define ENERGY_HEAD_H   33   /* montserrat_28 "X.X kW" line */
#define ENERGY_WORD_H   17   /* montserrat_14 "Sonne" line */
#define ENERGY_CAP_H    17   /* montserrat_14 caption line */
#define ENERGY_GAP      3
#define ENERGY_ROW_H    24
#define ENERGY_COL_H    (4 * ENERGY_ROW_H + 3 * ENERGY_GAP)
#define ENERGY_STACK_H  (ENERGY_HEAD_H + ENERGY_GAP + ENERGY_WORD_H + ENERGY_GAP + \
                          ENERGY_COL_H + ENERGY_GAP + ENERGY_CAP_H)
#define ENERGY_HEAD_Y   (SZ / 2 - ENERGY_STACK_H / 2)

static lv_obj_t *build_flow_row(lv_obj_t *parent, const char *name, lv_obj_t **name_lbl_out)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, SZ / 2, ENERGY_ROW_H);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *lbl = lv_label_create(row);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0x9aa5ae), 0);
    lv_label_set_text(lbl, name);
    if (name_lbl_out) *name_lbl_out = lbl;
    lv_obj_t *val = lv_label_create(row);
    lv_obj_set_style_text_font(val, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(val, lv_color_hex(0xffffff), 0);
    return val;
}

static void refresh_energy(void)
{
    lv_obj_clean(energy_ring_layer);
    float demand = S.home_kw + S.car_kw;
    float self_suff = demand > 0.01f ? S.pv_kw / demand : 0.0f;
    if (self_suff > 1.0f) self_suff = 1.0f;
    draw_dash_ring(energy_ring_layer, self_suff, 0x35c46a, 0x24303a, RING_WIDTH, LV_OPA_COVER);

    char kw[16];
    fmt_kw(kw, sizeof kw, S.pv_kw, false);
    lv_label_set_text_fmt(energy_headline_lbl, "%s kW", kw);

    fmt_kw(kw, sizeof kw, S.grid_kw, false);
    lv_label_set_text_fmt(energy_rows[0], "%s kW", kw);
    fmt_kw(kw, sizeof kw, S.home_kw, false);
    lv_label_set_text_fmt(energy_rows[1], "%s kW", kw);
    if (S.connected) {
        lv_label_set_text_fmt(energy_row_names[2], LV_SYMBOL_DRIVE " %s", S.vehicle ? S.vehicle : "Auto");
        fmt_kw(kw, sizeof kw, S.car_kw, false);
        lv_label_set_text_fmt(energy_rows[2], "%s kW", kw);
    } else {
        lv_label_set_text(energy_row_names[2], LV_SYMBOL_DRIVE " Auto");
        lv_label_set_text(energy_rows[2], "--");
    }
    fmt_kw(kw, sizeof kw, -S.batt_kw, true); /* stored: negative = charging; show + = discharging */
    lv_label_set_text_fmt(energy_rows[3], "%s kW", kw);

    lv_label_set_text_fmt(energy_caption_lbl, "Batterie %d %%", S.batt_soc);
}

static lv_obj_t *build_energy(void)
{
    lv_obj_t *s = round_screen();

    energy_hotspot = full_hotspot(s);
    lv_obj_add_event_cb(energy_hotspot, nav_pressed_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(energy_hotspot, nav_released_cb, LV_EVENT_RELEASED, NULL);

    energy_ring_layer = lv_obj_create(s);
    lv_obj_remove_style_all(energy_ring_layer);
    lv_obj_set_size(energy_ring_layer, SZ, SZ);
    lv_obj_center(energy_ring_layer);

    energy_headline_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(energy_headline_lbl, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(energy_headline_lbl, lv_color_hex(0x35c46a), 0);
    lv_obj_set_width(energy_headline_lbl, SZ / 2);
    lv_obj_set_style_text_align(energy_headline_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(energy_headline_lbl, LV_ALIGN_TOP_MID, 0, ENERGY_HEAD_Y);

    energy_word_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(energy_word_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(energy_word_lbl, lv_color_hex(0x9aa5ae), 0);
    lv_obj_set_width(energy_word_lbl, SZ / 2);
    lv_obj_set_style_text_align(energy_word_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(energy_word_lbl, "Sonne");
    int word_y = ENERGY_HEAD_Y + ENERGY_HEAD_H + ENERGY_GAP;
    lv_obj_align(energy_word_lbl, LV_ALIGN_TOP_MID, 0, word_y);

    int col_y = word_y + ENERGY_WORD_H + ENERGY_GAP;

    lv_obj_t *col = lv_obj_create(s);
    lv_obj_remove_style_all(col);
    lv_obj_set_size(col, SZ / 2, ENERGY_COL_H);
    lv_obj_align(col, LV_ALIGN_TOP_MID, 0, col_y);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(col, ENERGY_GAP, 0);
    static const char *names[4] = {
        LV_SYMBOL_CHARGE " Netz", LV_SYMBOL_HOME " Zuhause", LV_SYMBOL_DRIVE " Auto", LV_SYMBOL_BATTERY_FULL " Batterie"
    };
    for (int i = 0; i < 4; i++) energy_rows[i] = build_flow_row(col, names[i], &energy_row_names[i]);

    energy_caption_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(energy_caption_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(energy_caption_lbl, lv_color_hex(0x9aa5ae), 0);
    lv_obj_align(energy_caption_lbl, LV_ALIGN_TOP_MID, 0, col_y + ENERGY_COL_H + ENERGY_GAP);

    return s;
}

static void enter_energy(void)
{
    cur_screen = SCR_ENERGY;
    refresh_energy();
    lv_screen_load(scr_energy);
    proto_screen("energy");
    focus_only(energy_hotspot);
}

/* ---------------------------------------------------------------------- */
/* Plan: 24h grid-price ring (bright green = planned charging, dark green  */
/* = cheapest third) plus departure / target / window.                    */
/* ---------------------------------------------------------------------- */

static lv_obj_t *plan_hotspot, *plan_ring_layer;
static lv_obj_t *plan_title_lbl, *plan_target_lbl, *plan_window_lbl;

#define PLAN_NOW_HOUR 4

static void refresh_plan(void)
{
    lv_obj_clean(plan_ring_layer);
    float gap = (1.0f / 24.0f) * 0.15f;
    for (int h = 0; h < 24; h++) {
        uint32_t color = 0x232a30;
        if (S.has_plan) {
            color = CHEAP_HOUR[h] ? 0x1f8a4c : 0x232a30;
            if (PLANNED_HOUR[h]) color = 0x35c46a;
        }
        float from = h / 24.0f + gap / 2;
        float to = (h + 1) / 24.0f - gap / 2;
        ring_segment(plan_ring_layer, from, to, RING_WIDTH, color, S.error ? LV_OPA_50 : LV_OPA_COVER);
    }
    if (S.has_plan) ring_dot_marker(plan_ring_layer, PLAN_NOW_HOUR / 24.0f, 0xffffff);

    if (!S.connected) {
        lv_label_set_text(plan_title_lbl, "Kein Plan");
        lv_label_set_text(plan_target_lbl, "Auto zum Planen anschliessen");
        lv_label_set_text(plan_window_lbl, "");
    } else {
        lv_label_set_text_fmt(plan_title_lbl, "Abfahrt %s", S.departure);
        if (S.soc_known) lv_label_set_text_fmt(plan_target_lbl, LV_SYMBOL_CHARGE " Ziel %d %%", S.target_pct);
        else lv_label_set_text_fmt(plan_target_lbl, LV_SYMBOL_CHARGE " Ziel %d kWh", S.target_kwh);
        lv_label_set_text_fmt(plan_window_lbl, "Zeitfenster %s", S.window);
    }
    lv_obj_set_style_text_opa(plan_title_lbl, S.error ? LV_OPA_50 : LV_OPA_COVER, 0);
    lv_obj_set_style_text_opa(plan_target_lbl, S.error ? LV_OPA_50 : LV_OPA_COVER, 0);
}

/* Same fixed-pixel, centered-stack approach as Home (see HOME_STACK_H):
 * the block's own size is fixed pixels (text is a fixed point size on
 * both displays), only its position scales with SZ to stay centered. */
#define PLAN_TITLE_H  24
#define PLAN_GAP1     6
#define PLAN_TARGET_H 34
#define PLAN_GAP2     4
#define PLAN_WINDOW_H 17
#define PLAN_STACK_H  (PLAN_TITLE_H + PLAN_GAP1 + PLAN_TARGET_H + PLAN_GAP2 + PLAN_WINDOW_H)
#define PLAN_TOP_Y    (SZ / 2 - PLAN_STACK_H / 2)

static lv_obj_t *build_plan(void)
{
    lv_obj_t *s = round_screen();

    plan_hotspot = full_hotspot(s);
    lv_obj_add_event_cb(plan_hotspot, nav_pressed_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(plan_hotspot, nav_released_cb, LV_EVENT_RELEASED, NULL);

    plan_ring_layer = lv_obj_create(s);
    lv_obj_remove_style_all(plan_ring_layer);
    lv_obj_set_size(plan_ring_layer, SZ, SZ);
    lv_obj_center(plan_ring_layer);

    plan_title_lbl = lv_label_create(s);
    /* "Abfahrt HH:MM" is long; 28pt overflows the 1.28" ring's safe width,
     * so this one stays at the pre-v8 20pt (unlike the other headlines). */
    lv_obj_set_style_text_font(plan_title_lbl, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(plan_title_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(plan_title_lbl, LV_ALIGN_TOP_MID, 0, PLAN_TOP_Y);

    plan_target_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(plan_target_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(plan_target_lbl, lv_color_hex(0xb7c0c8), 0);
    lv_obj_set_width(plan_target_lbl, SZ / 2);
    lv_label_set_long_mode(plan_target_lbl, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(plan_target_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(plan_target_lbl, LV_ALIGN_TOP_MID, 0, PLAN_TOP_Y + PLAN_TITLE_H + PLAN_GAP1);

    plan_window_lbl = lv_label_create(s);
    lv_obj_set_style_text_font(plan_window_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(plan_window_lbl, lv_color_hex(0x9aa5ae), 0);
    lv_obj_set_style_text_align(plan_window_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(plan_window_lbl, LV_ALIGN_TOP_MID, 0,
                 PLAN_TOP_Y + PLAN_TITLE_H + PLAN_GAP1 + PLAN_TARGET_H + PLAN_GAP2);

    return s;
}

static void enter_plan(void)
{
    cur_screen = SCR_PLAN;
    refresh_plan();
    lv_screen_load(scr_plan);
    proto_screen("plan");
    focus_only(plan_hotspot);
}

/* ---------------------------------------------------------------------- */
/* Entry points required by proto.h.                                      */
/* ---------------------------------------------------------------------- */

void ui_init(void)
{
    G = lv_group_get_default();
    lv_group_set_default(NULL); /* explicit lv_group_add_obj calls only, see focus_only() */

    load_scenario(0);

    scr_home = build_home();
    scr_mode = build_mode();
    scr_limit = build_limit();
    scr_energy = build_energy();
    scr_plan = build_plan();

    enter_energy();
}

static const char *const STATE_NAMES[] = {
    "Charging", "Connected, not charging", "Not connected", "evcc unreachable", "SoC unknown", NULL
};

const char *proto_state_name(int i)
{
    if (i < 0 || i >= (int)(sizeof STATE_NAMES / sizeof STATE_NAMES[0]) - 1) return NULL;
    return STATE_NAMES[i];
}

void proto_set_state(int state)
{
    load_scenario(state);
    enter_energy();
}
