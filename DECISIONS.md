# UI decisions

One entry per decision about the concept: what was decided, why, what else was considered, and where it came
from (issue, feedback round). Newest last. Open decisions stay here until they are made.

| Id | Decision | Status |
|---|---|---|
| D-001 | Firmware rendering: move the device UI to LVGL, or keep LovyanGFX | open |
| D-002 | Prototypes use real LVGL in the browser, not hand-made HTML mocks | decided |
| D-003 | Prototype both devices (1.28" knob-only and 2.1" knob+touch) in this round | decided |
| D-004 | Full andig/evcc-knob screen set: Home, mode picker, SoC limit editor, energy flow, plan | decided |
| D-005 | No vehicle picker, no RFID (no reader on this hardware; single configured vehicle) | decided |
| D-006 | Touch on the 2.1" device mirrors every knob action (mode, limit, page nav); knob still works on both devices | decided |
| D-007 | Home ring shows car SoC with a limit marker, not charge power (differs from the current firmware) | decided |

---

## D-001 · Firmware rendering: LVGL or LovyanGFX (open)
- **Context:** the firmware in `evcc-knob-display` draws with LovyanGFX; the prototypes here use LVGL.
- **Options:** (a) the firmware moves to LVGL with LovyanGFX as display driver, and the prototypes' `ui_*.c`
  carry over almost unchanged; (b) the prototypes stay a reference and the UI is redrawn in LovyanGFX.
- **Recommendation (Claude):** (a).
- **Decide:** at the latest with the first spec.

## D-002 · Real LVGL prototypes (2026-12-19, Markus)
- **Decision:** prototypes are LVGL compiled to WebAssembly (Emscripten), not HTML mock-ups.
- **Why:** the prototype behaves like the device (widgets, fonts, knob as encoder), and the UI code can carry over.
- **Considered:** plain HTML/JS simulation (faster per round, but a second implementation of every widget).

## D-003 · Both devices in one round (2026-12-19, Markus, issue #1)
- **Decision:** the 1.28" (240×240, knob-only) and 2.1" (480×480, knob+touch) UIs are prototyped together in issue #1,
  as two build targets sharing one brief and screen set.
- **Why:** both come from the same evcc-knob concept and the same core tasks; splitting them would duplicate the brief.

## D-004 · Full andig/evcc-knob screen set (2026-12-19, Markus, issue #1)
- **Decision:** the concept covers Home, mode picker, SoC limit editor, energy-flow and plan pages — the full
  [andig/evcc-knob](https://github.com/andig/evcc-knob) set — not just the current firmware's Home + 3-way mode picker.
- **Why:** evcc's API supports all of it; the person wants the richer concept, not a copy of what already ships.

## D-005 · No vehicle picker, no RFID (2026-12-19, Markus, issue #1)
- **Decision:** the concept has no vehicle picker and no RFID tag assignment.
- **Why:** the Elecrow hardware has no RFID reader, and only one vehicle per loadpoint is configured.

## D-006 · Touch mirrors the knob on the 2.1" device (2026-12-19, Markus, issue #1)
- **Decision:** on the 480×480 device, touch (tap/swipe) does everything the knob does (mode, limit, page
  navigation); the knob keeps working identically to the 1.28" device as a fallback.
- **Why:** consistent behaviour across input methods, no touch-only feature.

## D-007 · Home ring shows SoC, not charge power (2026-12-19, Markus, issue #1)
- **Decision:** the Home screen's ring shows car SoC with a limit marker, per andig/evcc-knob, replacing the
  current firmware's charge-power ring. Energy-flow and Plan get their own ring meanings (source shares; 24h
  price clock).
- **Why:** matches the referenced concept; charge power is still visible as a number/label on Home.
