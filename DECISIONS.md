# UI decisions

One entry per decision about the concept: what was decided, why, what else was considered, and where it came
from (issue, feedback round). Newest last. Open decisions stay here until they are made.

| Id | Decision | Status |
|---|---|---|
| D-001 | Firmware rendering: move the device UI to LVGL, or keep LovyanGFX | open |
| D-002 | Prototypes use real LVGL in the browser, not hand-made HTML mocks | decided |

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
