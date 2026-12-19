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
