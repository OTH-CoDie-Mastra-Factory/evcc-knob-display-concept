# Changes — prototypes/1 (1.28", 240×240, knob-only)

## v1 (2026-12-19)
First click prototype for issue #1, following the [Round 0 brief](https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7868174428).

- **Screens:** Home (SoC ring + limit marker, mode chip, charge power/phases), mode picker (Off / Smart /
  Smart 1x / Smart max / Fast), SoC limit editor, energy flow (solar / battery / grid / export shares),
  charging plan (24h grid-price ring with cheap/planned hours).
- **States:** Charging, Connected-not-charging, Not-connected, evcc-error, SoC-unknown — selectable from the
  shared page's state panel via `proto_set_state()`.
- **Knob-only navigation:**
  - Home: short press (<1s) cycles Home → Energy flow → Plan → Home; press-and-hold (~1s) opens the SoC
    limit editor; any rotation on Home opens the mode picker.
  - Energy flow / Plan: any press moves to the next screen in the cycle.
  - Mode picker / limit editor: rotate changes the pending value, press confirms, 3s idle auto-confirms
    back to Home.
- **Deviations from the brief** (flagged for review in Test):
  - The brief maps a short press on Home to both "cycle pages" and "open the limit editor" without a
    duration split. This prototype uses press duration to disambiguate: quick tap = page cycle,
    press-and-hold (~1s) = limit editor.
  - "Short press cycles Home → Energy flow → Plan → Home" is read as a full forward ring (not "always
    back to Home"), otherwise the Plan screen would be unreachable by knob alone.
- **Not verified in a real browser this round:** no headless-browser tool was available in this build
  session, so the prototype was checked by code review plus a local HTTP smoke test (server starts,
  `index.html` loads, build has no warnings), not by clicking through it. No screenshots were taken.

## v2 (2026-12-19)
Addresses [feedback on v1](https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7869535683):
Energy flow was too cluttered and labels showed a literal `f` instead of numbers.

- **Fixed the "f kW" bug:** `lv_label_set_text_fmt("%.1f", ...)` doesn't work with LVGL's builtin
  lightweight sprintf (`LV_STDLIB_BUILTIN` has no `%f` support), so every `%.1f kW` label rendered a
  stray "f" instead of the number. Replaced all of those calls (Home's charge-power label and the four
  Energy flow legend rows) with a small hand-rolled one-decimal formatter (`fmt_kw()`).
- **Simplified Energy flow** to match [andig/evcc-knob](https://github.com/andig/evcc-knob)'s layout:
  dropped the old 4-segment colored ring + 4-row legend (solar self-use / battery discharge / grid
  import / solar export) in favor of a single green/grey self-sufficiency ring, a large "X.X kW solar"
  headline, plain Grid / Home / Car / Battery rows, and a "Battery NN%" caption — reusing the existing
  `pv_kw` / `grid_kw` / `home_kw` / `car_kw` / `batt_kw` fields instead of the separate (and unused)
  ring-share fields.
- Applies to both this build and `prototypes/1-touch` (shared `ui_app.c`).

## v3 (2026-12-20)
Addresses [detailed feedback on v2](https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7884769934):
the Home screen didn't match [andig/evcc-knob](https://github.com/andig/evcc-knob)'s design — unclear white
arc portion, an unexplained blue dot, the mode button overlapping the ring, and a too-small power reading.

- **Ring style matched to the reference:** rings on Home, Energy flow, and Plan now use a shared
  dashed/segmented tick style (`draw_dash_ring()`), not solid arcs — lit ticks up to the live fraction,
  dim ticks beyond it, square (non-rounded) ends. The stray "blue dot" bug was rounded arc end-caps left
  over from the old solid-arc segments; end-caps are now disabled everywhere (`lv_obj_set_style_arc_rounded`
  off) so no segment leaves a dot.
- **Home screen redesign:**
  - Charge limit marker is now a small hollow white dot positioned on the ring by trig (`ring_dot_marker()`),
    replacing the old filled blue/white blob.
  - Removed the separate small green power label; the charge-power reading (or SoC %, depending on state)
    is now the single large 48pt headline — directly addresses "7.4 kW is too small".
  - Mode chip shrunk to about a third of the ring's width and moved below the subtitle line instead of
    spanning the bottom of the ring, so it no longer overlaps the circle.
- **Plan ring** now draws 24 individual hourly segments with small gaps between them (instead of one
  continuous arc), plus a small white "now" marker dot, matching the reference's segmented look.
- **Energy flow ring** switched from the v2 solid two-tone arc to the same dashed-tick style as Home/Plan,
  for visual consistency; the Grid/Home/Car/Battery rows and "X.X kW solar" headline are unchanged.
- Applies to both this build and `prototypes/1-touch` (shared `ui_app.c`).
- **Not verified in a real browser this round:** no headless-browser tool is available in this sandbox;
  checked via code review plus a clean rebuild (no warnings) and local HTTP smoke test only.

