# UI decisions

One entry per decision about the concept: what was decided, why, what else was considered, and where it came
from (issue, feedback round). Newest last. Open decisions stay here until they are made.

| Id | Decision | Status |
|---|---|---|
| D-001 | Firmware rendering: move the device UI to LVGL, or keep LovyanGFX | decided |
| D-002 | Prototypes use real LVGL in the browser, not hand-made HTML mocks | decided |
| D-003 | Prototype both devices (1.28" knob-only and 2.1" knob+touch) in this round | decided |
| D-004 | Full andig/evcc-knob screen set: Home, mode picker, SoC limit editor, energy flow, plan | decided |
| D-005 | No vehicle picker, no RFID (no reader on this hardware; single configured vehicle) | decided |
| D-006 | Touch on the 2.1" device mirrors every knob action (mode, limit, page nav); knob still works on both devices | decided |
| D-007 | Home ring shows car SoC with a limit marker, not charge power (differs from the current firmware) | decided |
| D-008 | Spec targets two round knob+touch boards (2.1" 480x480, 1.8" 360x360); the 1.28" knob-only board and its code are dropped | decided |
| D-009 | WiFi setup mode, the settings page and OTA stay exactly as they are in production; out of scope for this spec | decided |

---

## D-001 · Firmware rendering: LVGL, not LovyanGFX (2026-12-20, Markus, issue #1)
- **Decision:** the firmware moves to LVGL 9; LovyanGFX is dropped. Both target boards (2.1" and 1.8", see
  D-008) have existing LVGL display and touch drivers, so there is no driver-support blocker.
- **Why:** the prototypes' `ui_*.c` already is LVGL and can carry over close to unchanged (see the spec's
  "UI framework note"); staying on LovyanGFX would mean a second hand-written implementation of every widget.
- **Considered:** keep LovyanGFX and redraw the concept by hand — rejected, doubles the UI code and drifts
  from the prototype over time.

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

## D-008 · Spec targets two round knob+touch boards, drops the 1.28" board (2026-12-20, Markus, issue #1)
- **Decision:** the spec covers two target boards: the ELECROW ESP32 Rotary Display 2.1" (480×480, knob+
  capacitive touch) and the ESP32-S3 1.8" Knob Display (360×360, knob+capacitive touch, WiFi/BLE). The
  1.28" knob-only board (GC9A01/LovyanGFX, current production firmware) is dropped entirely, including its
  code, not kept as a legacy build.
- **Why:** both remaining boards are round, knob+touch, and share the same screen set and interaction model;
  the person has no further use for the 1.28" knob-only hardware.

## D-009 · WiFi setup, settings page and OTA stay as they are (2026-12-20, Markus, issue #1)
- **Decision:** the existing WiFi setup mode, settings page and OTA update flow in `evcc-knob-display` are
  unchanged by this spec.
- **Why:** this round is about the charging-control UI (Home/Mode/Limit/Energy/Plan); those flows already
  work and are out of scope for the concept work here.
