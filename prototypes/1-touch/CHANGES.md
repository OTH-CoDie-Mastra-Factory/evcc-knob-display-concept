# Changes — prototypes/1-touch (2.1", 480×480, knob + touch)

## v1 (2026-12-19)
First click prototype for issue #1, sharing `ui_app.c` with [prototypes/1](../1/ui_app.c) via the
`PROTO_TOUCH` compile flag. Same screens, states and brief as prototypes/1 — see
[prototypes/1/CHANGES.md](../1/CHANGES.md) for those.

- **Touch, in addition to the knob (which works identically to prototypes/1):**
  - Tapping the SoC ring on Home opens the limit editor directly.
  - Tapping the mode chip on Home opens the mode picker directly (no rotation needed first).
  - A page-dot row on Home / Energy flow / Plan jumps straight to the tapped screen.
- **Deviations from the brief:** same as [prototypes/1/CHANGES.md](../1/CHANGES.md) (press-duration split
  for the knob's Home gesture; forward-cycle reading of the page order).
- **Not verified in a real browser this round:** same limitation as prototypes/1 — no headless-browser
  tool available; checked by code review and a local HTTP smoke test only, no screenshots.

## v2 (2026-12-19)
Same [fix and redesign](../1/CHANGES.md) as prototypes/1 v2: fixed the "f kW" formatting bug and
simplified Energy flow to match andig/evcc-knob's layout (self-sufficiency ring, "X.X kW solar"
headline, Grid / Home / Car / Battery rows, Battery % caption). Shared `ui_app.c`, so the touch
additions (ring/chip taps, page dots) are unaffected.

