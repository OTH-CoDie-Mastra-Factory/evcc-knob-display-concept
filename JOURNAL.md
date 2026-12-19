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
