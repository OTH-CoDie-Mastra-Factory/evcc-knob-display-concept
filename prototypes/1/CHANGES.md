# Changes — prototypes/1 (1.28", 240×240, knob-only)

## v10 (2026-12-20)
Feedback on v9: the Plan screen's text needed centering, and the Home screen needed centering
plus a fix for the "Garage" loadpoint label overlapping the limit line. Scoped to Home and Plan
only — the other screens were confirmed good.

- **Home screen rebuilt as a fixed-pixel, centered stack** (loadpoint name → big reading →
  vehicle/limit line → mode chip), the same pattern used for the Energy screen in v9: each
  element's height is a fixed pixel size (text is drawn at a fixed point size regardless of
  display), and only the whole stack's *position* scales with `SZ` to stay centered. Previously
  the stack was built by chaining each label below the one above with `LV_ALIGN_OUT_BOTTOM_MID`,
  so a longer "Garage" name label could push later elements — or itself — closer to the ring than
  intended. All Home labels now also get an explicit `LV_TEXT_ALIGN_CENTER` style.
- **Plan screen rebuilt the same way:** title → target line → window line as a fixed-pixel stack
  centered on the screen, with `LV_TEXT_ALIGN_CENTER` added to the title and window labels (the
  target label already had it). Previously the stack grew downward from `LV_ALIGN_CENTER` by
  chaining labels, which left it sitting visually high/uneven rather than centered.

## v9 (2026-12-20)
Feedback on v8: Energy flow's headline ("X.X kW Sonne") still ran into the ring, and the
line spacing between rows still looked huge.

- **Headline no longer overlaps the ring:** v8 only width-constrained the four rows, not the
  headline label itself, which was a single unconstrained "X.X kW Sonne" line that could run
  wider than the safe chord near the top of the ring. Split it into two separate, width- and
  center-constrained lines — a big "X.X kW" line and a smaller "Sonne" line below it — so it
  can never run past the ring regardless of the formatted value's length.
- **Found and fixed the real cause of the oversized row gaps:** `ENERGY_ROW_H`/`ENERGY_GAP`
  were sized as a *fraction of SZ* (the screen's pixel size), but the row text itself is drawn
  at a *fixed* point size on both displays. On the 480px touch target this meant each row
  reserved roughly double the vertical space its text actually needed. Row height and gaps are
  now fixed absolute pixel sizes (matching the text's real line height) instead of scaling with
  the screen, on both 240px and 480px targets. The whole stack is still centered using `SZ` so
  its *position* adapts to each screen even though its *size* no longer does.

## v8 (2026-12-20)
Feedback on v7: Energy flow's bigger headline/rows (from v7's font bump) collided with each
other, and the `LV_FLEX_ALIGN_SPACE_EVENLY` row layout produced oversized gaps between rows.
User also asked to "always check for overlap" going forward.

- **Energy flow overlap fixed:** replaced the flex auto-spacing column with an explicit
  computed stack (`ENERGY_HEAD_Y`/`ENERGY_GAP`/`ENERGY_ROW_H`/`ENERGY_COL_H`), so the headline,
  the four rows, and the caption are placed at running offsets that fit the ring's safe inner
  radius with no overlap and no oversized gaps, on both 240px and 480px targets.
- **Full overlap audit of all 5 screens** (pixel math against ring safe radius, since no
  headless browser is available):
  - Home: the v7-enlarged mode chip extended past the ring on the 240px target — shrunk and
    moved closer to the subtitle.
  - Mode: long mode names ("Min+Solar", "Smart max", "Schnell") at the v7 48pt size could
    overflow the display width — now shrink to 28pt for names longer than 6 characters, keeping
    48pt for short ones ("Aus", "Smart").
  - Limit: checked, already fits — no change.
  - Plan: the v7 28pt title ("Abfahrt HH:MM") overflowed the ring's safe width — reverted to
    20pt for this one headline.
- Not verified in a real browser this round; checked via code review, clean rebuild (zero
  warnings), and a local HTTP smoke test only.

## v7 (2026-12-20)
Feedback on v6: "Bigger fonts and icons (everywhere), less spacing."

- **Bigger fonts:** Home loadpoint name and subtitle (12pt → 14pt); Mode picker's selected mode
  (28pt → 48pt, matching Home/Limit's headline size); Energy flow row names (12pt → 14pt) and
  values (14pt → 20pt), caption (12pt → 14pt); Plan title (20pt → 28pt) and window line (12pt →
  14pt). Limited to the built-in Montserrat sizes available (12/14/20/28/48).
- **More icons:** Home now shows a house icon next to the loadpoint name and a car icon next to
  the vehicle name; Mode picker's selected mode is prefixed with a charge-bolt icon; Limit
  screen's caption gets a charge-bolt icon; Plan's target line gets a charge-bolt icon. Energy
  flow's existing grid/home/car/battery icons render larger with the bumped row font.
- **Less spacing:** tightened the gaps between stacked labels (Home, Limit, Plan) and between the
  Mode carousel's prev/next labels and the now-larger center label, so the bigger text doesn't
  push elements further apart than necessary. Energy flow's row column grew slightly taller to
  fit the bigger row font without crowding.

## v6 (2026-12-20)
Feedback from live-testing v5 ("Really cool" overall, 3 new items):

- **"Not connected" / no-plan text overlapping the ring:** `plan_target_lbl` now wraps within a
  fixed width (`SZ/2`) and is center-aligned, so the longer German fallback text stays inside the
  safe circle instead of crossing the ring.
- **Energy flow is now the default/boot screen** (was Home). Changed both `ui_init()` and
  `proto_set_state()` to call `enter_energy()` first; Home is still reachable via the normal
  Home→Energy→Plan→Home cycle, nothing else about navigation changed.
- **Icons added:** Energy flow rows now show `LV_SYMBOL_CHARGE` (Netz/grid), `LV_SYMBOL_HOME`
  (Zuhause/home), `LV_SYMBOL_DRIVE` (Auto/car), `LV_SYMBOL_BATTERY_FULL` (Batterie/battery) as
  prefixes on the row labels — all four codepoints confirmed present in the built-in Montserrat
  font glyph tables (checked against the actual compiled cmap, not just the header) to avoid
  repeating the earlier missing-glyph-box bug.
- **Full German translation**, matching demo.evcc.io terminology, German-only (no English
  fallback/toggle per explicit request). Mode names: Aus/Smart/Min+Solar/Smart max/Schnell. Energy
  rows: Netz/Zuhause/Auto/Batterie, headline "... kW Sonne". Home: "Nicht verbunden", "Kein
  Fahrzeug", "Limit N %"/"Limit N kWh". Limit screen: "Ladelimit"/"Ladeziel". Plan screen: "Kein
  Plan", "Auto zum Planen anschliessen", "Abfahrt", "Ziel", "Zeitfenster". Mode screen title
  "Modus". ASCII-only spellings (e.g. "anschliessen") since the built-in fonts don't cover German
  umlauts/ß.

## v5 (2026-12-20)
Fixes for the round of live-testing feedback on v4 (blue dot, missing glyph, rotate-to-mode, mode
picker redesign, font/ring overlap):

- **Stray blue dot, for real this time:** v4 only hid the dash-ring segments' *arc stroke* opacity
  on `LV_PART_KNOB`; LVGL's default theme still painted that knob's *background* blue. Fixed by also
  setting `bg_opa` transparent on `LV_PART_KNOB` for both `ring_segment()` (Home/Energy/Plan rings) and
  the Limit screen's arc — no colored dots left at segment boundaries or the limit handle.
- **Missing-glyph box fixed:** the Home subtitle used a UTF-8 middle-dot (`·`) between the vehicle name
  and SoC%, which the built-in LVGL fonts don't cover and rendered as a box. Replaced with a plain `-`.
- **Rotate-to-open-mode-picker fixed:** the mouse-wheel (standing in for the rotary encoder) sends key
  events only in LVGL's "editing" mode, which the shared input group never entered. Fixed in
  `prototypes/_shell/proto.c` — the group is kept permanently in editing mode since every screen has
  exactly one focusable hotspot.
- **Mode picker redesigned as a carousel:** replaced the vertical 5-row list with the reference's
  layout — previous mode small/grey above center, current mode large and colored in the center, next
  mode small/grey below; touch build can tap prev/next to change the preview and tap the current label
  to confirm.
- **Font/ring overlap on Energy flow fixed:** the Grid/Home/Car/Battery column and its bottom caption
  were sized wider/lower than the ring's safe inner circle and spilled past the ring edge on both
  screen sizes. Narrowed the row column and raised the caption so none of the text crosses the ring.
- Not verified in a real browser this round — no headless-browser tool available; checked by code
  review, a clean rebuild (zero warnings on both targets) and a local HTTP smoke test only.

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

## v4 (2026-12-20)
Addresses [further feedback on v3](https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7885030129):
Energy flow still cluttered, "f Kw" still visible, three stray dots on top of Home plus a stray blue dot on the
left, "evcc unreachable" shown at the same time as a connected/55% reading, and (via a follow-up reference image)
an explicit "no blue, no indicators" requirement.

- **No blue anywhere:** `MODE_COLORS` for the three Smart variants changed from blue (`0x3aa0ff`) to green
  (`0x35c46a`); the Limit screen's arc indicator changed from blue to the same green. Off stays grey, Fast
  stays orange. The reference uses only green / white / grey.
- **Removed all decorative dot rows:** deleted the page-dot navigation row (`build_page_dots` /
  `page_dots_set_active`, touch-only) and the phase-indicator dot row from Home entirely — neither exists in
  the reference. Touch navigation now relies only on tap-anywhere-advances plus direct ring/mode-chip taps.
- **Diagnosed the "polka-dot" ring bug:** with 28 ticks the stroke width was wider than each tick's arc
  length, so lit ticks rendered as individual round blobs instead of a continuous dashed band. Reduced
  `RING_TICKS` from 28 to 16 and tightened the gap fraction so lit ticks merge into one band (Home and Energy
  rings; Plan keeps its own fixed 24-hour segments).
- **Home screen rebuilt:**
  - Added a small grey "Garage" loadpoint-name label where the dot row used to sit.
  - Error state (`S.error`) is now fully gated: the ring shows no fill, no limit marker, and the mode chip
    is hidden — only the dimmed ring and the "evcc unreachable" banner are shown, removing the previous
    "connected · 55% · unreachable" contradiction.
  - Subtitle line now includes the vehicle name (`S.vehicle`, "Model Y" in the mock scenarios, falling back
    to "No vehicle"/"Not connected") alongside SoC/limit, instead of a generic "connected - limit 80%" string.
- **Energy flow row labels are dynamic:** the "Car" row now shows the vehicle name ("Model Y") when a car is
  connected, falling back to "Car" otherwise, matching Home's vehicle-name usage.
- Applies to both this build and `prototypes/1-touch` (shared `ui_app.c`).
- **Not verified in a real browser this round:** no headless-browser tool is available in this sandbox;
  checked via code review plus a clean rebuild (no warnings) and local HTTP smoke test only.

