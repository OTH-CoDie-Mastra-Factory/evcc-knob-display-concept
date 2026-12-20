# Prototyping journal

The diary of how the UI concept came about: every round of interview, prototype, feedback and decision,
**newest first**. Written by the Factory agent in each phase run (and by Markus when he wants to);
entries are only added, never rewritten.

Entry format:

```
## <date> · #<issue> <title> · Round <k>: <Brief | Prototype vX | Feedback | Spec>
- What happened (one or two lines)
- Prototype: <link> (version)        — prototype rounds
- Feedback received: …               — feedback rounds, quoted short, with the screen id
- Changes: feedback point → what changed
- Decisions: D-xxx (see DECISIONS.md)
- Screenshots: ![screen](journal/<issue>/<file>.png)
```

---

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 11: Spec
- The person confirmed v10 ("perfect!!") and asked to turn the prototype into a spec, scoped only to the
  2.1" display, considering the current firmware in `evcc-knob-display` — then, after review of that
  firmware and the target hardware, confirmed the final device scope: the ELECROW 2.1" 480×480 and an
  ESP32-S3 1.8" 360×360 knob display (both round, knob+capacitive touch), with the 1.28" knob-only board
  dropped entirely (no legacy build). LVGL was confirmed over LovyanGFX. WiFi setup, the settings page and
  OTA stay as they are; those are out of scope here.
- Changes: wrote [specs/1-evcc-knob-remote.md](specs/1-evcc-knob-remote.md) from the v10 prototype's
  `ui_app.c` — problem, scope, the five screens (Home, Mode, Limit, Energy flow, Plan), the Home ↔ Energy
  flow ↔ Plan cycle and knob/touch input table, 17 acceptance criteria, and a UI-framework note on carrying
  `ui_app.c`/`proto.c` over into the device firmware. No new screenshots: no headless-browser tool was
  available to capture the running prototype, so the spec is transcribed from the LVGL code and says so.
- Decisions: D-001 decided (LVGL, not LovyanGFX); D-008 (spec targets the 2.1" and 1.8" boards, drops the
  1.28" board and its code); D-009 (WiFi setup/settings/OTA unchanged, out of scope).
- Prototype: same v10 build as Round 10 (no UI changes this round).

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 10: Feedback
- Feedback received on v9: Plan screen text needed centering; Home screen needed centering and
  a fix for the "Garage" loadpoint label overlapping the limit line. Scoped explicitly to Home
  and Plan only ("the rest is great, only touch those screens!").
- Changes: rebuilt both screens as fixed-pixel, centered stacks — the same pattern used for the
  Energy screen in v9. Each element's height is a fixed pixel size (text is a fixed point size
  on both displays), only the whole stack's *position* scales with `SZ` to stay centered. The
  prior layouts chained each label below the one above with `LV_ALIGN_OUT_BOTTOM_MID`/
  `LV_ALIGN_CENTER`, so a longer label (like "Garage") could push itself or later elements too
  close to the ring, and the Plan stack sat visually high rather than centered. Added explicit
  `LV_TEXT_ALIGN_CENTER` to every label on both screens.
- Decisions: none new; D-001 (LVGL vs. LovyanGFX) still open, deferred to spec phase.
- Prototype: [1.28" knob-only](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/) ·
  [2.1" knob+touch](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1-touch/) (v10)

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 9: Feedback
- Feedback received on v8: the Energy flow headline ("X.X kW Sonne") still ran into the ring
  edge, and the gaps between the four rows still looked huge.
- Changes: v8's width fix only covered the four rows, not the headline itself — split the
  headline into two separate, width- and center-constrained lines ("X.X kW" + "Sonne" below it)
  so it can't overflow regardless of the number's length. Found the real cause of the oversized
  gaps: `ENERGY_ROW_H`/`ENERGY_GAP` were sized as a fraction of the screen's pixel size (`SZ`),
  but the row text is a fixed point size on both displays — on the 480px touch target each row
  reserved roughly double the space its text needed. Switched both to fixed absolute pixel sizes
  matching the text's real line height, while still centering the whole stack's *position* using
  `SZ` so it adapts to each screen.
- Decisions: none new; D-001 (LVGL vs. LovyanGFX) still open, deferred to spec phase.
- Prototype: [1.28" knob-only](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/) ·
  [2.1" knob+touch](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1-touch/) (v9)

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 8: Feedback
- Feedback received on v7 (screenshot): Energy flow's bigger headline/rows (from v7's font bump)
  now overlapped each other, and the row layout had oversized gaps. Explicit ask: "always check
  for overlap."
- Changes: replaced Energy flow's flex auto-spacing column with an explicit computed stack
  (headline/rows/caption placed at running offsets sized to fit the ring's safe inner radius) →
  audited all 5 screens for overlap with pixel math: Home's v7-enlarged mode chip was shrunk back
  to stay clear of the ring; Mode's long names ("Min+Solar", "Smart max", "Schnell") now shrink to
  28pt instead of overflowing at 48pt; Limit checked clean, no change; Plan's title reverted from
  28pt to 20pt since "Abfahrt HH:MM" overflowed the safe width at the larger size.
- Decisions: none new; D-001 (LVGL vs. LovyanGFX) still open, deferred to spec phase.
- Prototype: [1.28" knob-only](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/) ·
  [2.1" knob+touch](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1-touch/) (v8)

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 7: Feedback
- Feedback received on v6 (prototype loaded correctly, German text confirmed): "Bigger fonts and
  icons (everywhere) less spacing."
- Changes: bumped font sizes on Home (name/subtitle 12pt→14pt), Mode picker's selected mode
  (28pt→48pt), Energy flow rows (name 12pt→14pt, value 14pt→20pt, caption 12pt→14pt), Plan title
  (20pt→28pt) and window line (12pt→14pt), within the available built-in Montserrat sizes
  (12/14/20/28/48) → added a house icon next to Home's loadpoint name, a car icon next to the
  vehicle name, charge-bolt icons on Mode's selected label, Limit's caption, and Plan's target
  line (Energy flow already had grid/home/car/battery icons, which now render larger with the
  bumped row font) → tightened label-to-label gaps on Home, Limit, Plan and the Mode carousel so
  the bigger text doesn't push elements further apart.
- Decisions: none new; D-001 (LVGL vs. LovyanGFX) still open, deferred to spec phase.
- Prototype: [1.28" knob-only](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/) ·
  [2.1" knob+touch](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1-touch/) (v7)

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 6: Feedback
- Feedback received on v5 (positive overall — "Really cool"): three remaining items — the
  "connect a car to plan charging" text overlapped the ring on the not-connected/no-plan state;
  the default boot screen should be Energy flow, not Home; add grid/home/car/battery icons
  matching evcc.io style; translate the whole UI to German matching demo.evcc.io terminology
  (German-only, no toggle).
- Changes: `plan_target_lbl` now wraps/center-aligns within a fixed width so the longer German
  fallback text stays off the ring; `ui_init()`/`proto_set_state()` now enter Energy flow first
  (Home still reachable via the normal cycle); Energy flow rows got
  `LV_SYMBOL_CHARGE`/`HOME`/`DRIVE`/`BATTERY_FULL` icon prefixes — all four codepoints verified
  present in the compiled Montserrat font's cmap before using them, to avoid repeating the earlier
  missing-glyph-box bug; full German translation (mode names, Home/Limit/Plan/Energy text) using
  ASCII-only spellings since the built-in fonts don't cover umlauts/ß.
- Decisions: none new, D-001 (LVGL vs LovyanGFX) stays open, deferred to spec phase.
- Prototype: [1.28" knob-only](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/) ·
  [2.1" knob+touch](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1-touch/) (v6)

---

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 5: Feedback
- Feedback received (live-testing after v4 went out): a "WTF" reaction and screenshot showing the blue
  dot and 3-dot indicator row still present — traced to a stale browser cache, confirmed resolved once
  the person hard-refreshed. Follow-up feedback on the now-current v4: a missing-glyph box between the
  vehicle name and SoC% ("Model Y ▯ 62%"), the mode picker's rotate gesture not working at all, a
  remaining stray blue dot on the rings/limit handle, and fonts overlapping the ring edge on the Energy
  flow screen. The person also asked for a different mode-picker layout: the selected mode large and
  centered, with the previous/next modes smaller and grey above/below it (carousel), matching andig's
  reference.
- Changes:
  - Missing-glyph box → replaced the UTF-8 middle-dot in the Home subtitle with a plain "-".
  - Rotate not opening the mode picker → the shared input group never entered LVGL's "editing" mode, so
    the mouse-wheel encoder never forwarded rotation as key events; fixed in `prototypes/_shell/proto.c`
    by keeping the group permanently in editing mode (each screen has exactly one focusable hotspot, so
    there is no Tab-style navigation to lose).
  - Stray blue dot (still present after v4's arc-opacity fix) → root cause was the dash-ring segments'
    and limit arc's `LV_PART_KNOB` *background* color/opacity, which v4 left untouched; fixed by also
    setting `bg_opa` transparent on that part.
  - Mode picker rebuilt as a carousel (previous mode small/grey above, current large/colored center,
    next mode small/grey below) replacing the vertical row list, with touch tap-to-select/confirm.
  - Energy flow font/ring overlap → narrowed the Grid/Home/Car/Battery column and raised its caption so
    neither crosses the ring's safe inner circle, on both screen sizes.
- Decisions: none new; D-001 (LVGL vs LovyanGFX for firmware) stays open, deferred to the spec phase.
- Prototype: `prototypes/1` and `prototypes/1-touch`, v5.

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 4: Feedback
- Feedback received: Energy flow still too cluttered on both designs, "f Kw" still visible; Home screen still
  shows three dots on top (one blue, two grey) plus a stray blue dot on the left; "evcc unreachable" shown at
  the same time as "55% · connected"; named screens not visibly distinct
  (https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7885030129) —
  followed by a second message ("and why is this still blue? I really think you have to do better here!!!")
  and a reference screenshot sheet with the note "no blue no indicators". Card moved Prototype → Test → back
  to Prototype during this exchange.
- Changes:
  - "no blue anywhere" → `MODE_COLORS`' three Smart variants and the Limit screen's arc indicator changed
    from blue (`0x3aa0ff`) to green (`0x35c46a`); Off stays grey, Fast stays orange.
  - "three dots on top" / "no indicators" → removed the page-dot navigation row and the phase-indicator dot
    row from Home entirely; touch navigation now relies on tap-anywhere-advances plus direct ring/mode-chip
    taps only.
  - "stray blue dot on the left" → root cause was the 28-tick dashed ring: stroke width wider than each
    tick's arc length made lit ticks render as individual round blobs instead of a continuous band, not a
    separate stray element. Reduced `RING_TICKS` 28→16 with a tighter gap so lit ticks merge into one band
    (Home and Energy; Plan keeps its own 24-hour segments).
  - "evcc unreachable + 55% + connected" contradiction → error state on Home is now fully gated: ring shows
    no fill, no limit marker, mode chip hidden; only the dimmed ring and the error banner are shown.
  - "f Kw still visible" → re-checked: the v2 formatter fix was already in place; no literal `%f`/`%.1f`
    format strings remain in the file (confirmed by search). Likely a stale v1/v2 screenshot or cached page.
  - "screens not distinct enough" / "show connected car and other info" → added a small "Garage" loadpoint
    label to Home, and a vehicle name ("Model Y" in the mocks) to Home's subtitle and to the Energy flow
    Car row (falls back to "Car"/"No vehicle" when nothing is connected).
- Decisions: none new; D-001 (LVGL vs. LovyanGFX) stays open, deferred to the spec phase.
- Prototype: https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/ and
  https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1-touch/ (v4)

## 2026-12-20 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 3: Feedback
- Feedback received: "This does not make sense and does not match andig's version: What is the white
  portion of the arc? Why a blue dot on the left? Smart button is blue and overlaps the circle. 7.4 kw is
  too small. Also andig has a segmented arc ... You really need to match this design exactly!!"
  (https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7884769934)
  — card was briefly moved to Test, then back to Prototype once this round could start; user confirmed in
  the meantime that knob press-cycling stays on the 1.28" device and swipe applies only to the 2.1" touch
  device.
- Changes:
  - "blue dot on the left" → root cause was rounded arc end-caps left over from solid-arc segments;
    disabled rounded caps everywhere and switched Home/Energy/Plan rings to a shared dashed/segmented tick
    style (`draw_dash_ring()`), matching the reference's look.
  - "white portion of the arc" / limit marker → replaced with a small hollow white dot positioned by trig
    on the ring (`ring_dot_marker()`).
  - "Smart button is blue and overlaps the circle" → shrunk the mode chip to ~1/3 ring width and moved it
    below the subtitle line, clear of the ring.
  - "7.4 kw is too small" → removed the separate small power label; the power/SoC reading is now the
    single large 48pt headline.
  - "segmented arc ... match this design exactly" → also applied the dashed-tick ring to Energy flow and
    Plan; Plan now draws 24 individual hourly segments with small gaps plus a "now" marker dot, instead of
    one continuous arc.
- Decisions: none new (D-001 LVGL-vs-LovyanGFX stays open, deferred to spec phase).
- Prototype: `prototypes/1` and `prototypes/1-touch`, v3. See `prototypes/1/CHANGES.md` and
  `prototypes/1-touch/CHANGES.md` for details.

## 2026-12-19 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 2: Feedback
- Feedback received: "[energy] no too cluttered! Goes for both designs! ... Needs to be identical! An use
  real fake values not f Kw" (https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7869535683)
- Changes:
  - "f Kw" → fixed a formatting bug: LVGL's builtin lightweight sprintf doesn't support `%f`, so every
    `%.1f kW` label (Home's charge-power label, the 4 Energy-flow legend rows) rendered a literal "f"
    instead of the number. Replaced with a hand-rolled one-decimal formatter.
  - "too cluttered, needs to be identical [to andig/evcc-knob]" → redesigned Energy flow for both
    prototypes: dropped the 4-segment colored ring + 4-row legend, replaced with a single green/grey
    self-sufficiency ring, a large "X.X kW solar" headline, plain Grid / Home / Car / Battery rows, and a
    "Battery NN%" caption, matching the reference screen's layout and reusing the existing power fields.
- Prototype: `prototypes/1` and `prototypes/1-touch`, v2. See `prototypes/1/CHANGES.md` and
  `prototypes/1-touch/CHANGES.md` for details.

## 2026-12-19 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 1: Prototype v1
- What happened: built two LVGL click prototypes from the Round 0 brief, sharing one `ui_app.c` — Home,
  mode picker, SoC limit editor, energy flow and plan screens, across the 5 mock states (Charging,
  Connected-not-charging, Not-connected, evcc-error, SoC-unknown).
- Prototype: `prototypes/1` (1.28", 240×240, knob-only) and `prototypes/1-touch` (2.1", 480×480,
  knob + touch), v1. Published at https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/
  and `/prototypes/1-touch/` a few minutes after push.
- Changes: see `prototypes/1/CHANGES.md` and `prototypes/1-touch/CHANGES.md`.
- Design choices (flagged for Test, see CHANGES.md): split the Home-screen short-press gesture by
  duration (quick tap = page cycle, ~1s hold = limit editor) to resolve an ambiguity in the brief; read
  the page cycle as a forward ring (Home → Energy flow → Plan → Home) rather than "always back to Home".
- Screenshots: none this round — no headless-browser tool was available in this build session; verified
  by code review and a local HTTP smoke test of both builds instead.

## 2026-12-19 · #1 UI Prototype for a knob display to control an ev chargepoint which is managed by cvcc · Round 0: Brief
- What happened: interviewed Markus on scope, screens, input and ring semantics for the 1.28" (knob-only) and
  2.1" (knob+touch) devices; posted the [context brief](https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1#issuecomment-7868174428); approved.
- Decisions: D-003, D-004, D-005, D-006, D-007 (see DECISIONS.md)

## 2026-12-19 · Setup: first browser check
- Pages is live. `0-hello` checked in Chrome: round display, screen change, wheel focus and state buttons work.
- Found and fixed: typing in the feedback box did nothing, because SDL took every key on the page. The shared
  page now listens for keys on the display only (`prototypes/_shell/proto.c`).

## 2026-12-19 · Setup
- Concept repo created, separate from the product repo `evcc-knob-display`. Why (Markus): only the output (the
  approved spec) belongs in the production repo; this repo documents the concept and the way to it.
- Toolchain: real LVGL v9.6.1 in the browser (Emscripten 7.0.5), shared page with state panel and feedback box,
  scaffold test `prototypes/0-hello`.
