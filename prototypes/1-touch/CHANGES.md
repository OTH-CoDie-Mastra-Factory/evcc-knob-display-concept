# Changes — prototypes/1-touch (2.1", 480×480, knob + touch)

## v10 (2026-12-20)
Same fixes as [prototypes/1 v10](../1/CHANGES.md) (shared `ui_app.c`/`proto.c`): Home and Plan
screens rebuilt as fixed-pixel, centered stacks with explicit center text alignment, fixing the
"Garage"/limit overlap and the uncentered Plan text. Touch tap handlers are unaffected.

## v9 (2026-12-20)
Same fixes as [prototypes/1 v9](../1/CHANGES.md) (shared `ui_app.c` and `proto.c`): Energy flow
headline split into two width-constrained lines so it can't overlap the ring, and the row
height/gap switched from SZ-proportional to fixed pixel sizes — this is the fix that mattered
most on this 480px target, since that's where the oversized gaps were most visible. Touch tap
handlers are unaffected.

## v8 (2026-12-20)
Same fixes as [prototypes/1 v8](../1/CHANGES.md) (shared `ui_app.c` and `proto.c`): Energy flow
overlap fix via computed stack layout, and a full overlap audit across all 5 screens (Home mode
chip, Mode long-name font shrink, Plan title font revert). Touch tap handlers are unaffected.

## v7 (2026-12-20)
Same fixes as [prototypes/1 v7](../1/CHANGES.md) (shared `ui_app.c` and `proto.c`): bigger fonts
on all screens, more icons (Home house/car, Mode/Limit/Plan charge-bolt), and tighter spacing
between labels. Touch tap handlers (ring, mode chip, carousel prev/next/confirm) are unaffected.

## v6 (2026-12-20)
Same fixes as [prototypes/1 v6](../1/CHANGES.md) (shared `ui_app.c` and `proto.c`): not-connected/no-plan
text overlap, Energy flow as the default/boot screen, grid/home/car/battery icons, and the full
German translation. Touch-specific tap handlers (ring, mode chip, carousel prev/next/confirm,
page row) are unaffected. Open follow-up unchanged: "swipe" navigation is still tap-anywhere-advance,
not a literal swipe gesture.

## v5 (2026-12-20)
Same fixes as [prototypes/1 v5](../1/CHANGES.md) (shared `ui_app.c` and `proto.c`): stray blue dot on
rings/limit handle, missing-glyph box in the Home subtitle, rotate-to-open-mode-picker, the mode
picker carousel redesign, and the Energy flow font/ring overlap. Touch-specific tap handlers (ring,
mode chip, carousel prev/next/confirm) are unaffected by these fixes.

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

## v3 (2026-12-20)
Same [ring-style redesign](../1/CHANGES.md) as prototypes/1 v3: dashed/segmented ring style on
Home / Energy flow / Plan (no more stray rounded-cap dots), hollow-dot limit marker, smaller
non-overlapping mode chip, large single-headline reading, segmented hourly Plan ring. Shared
`ui_app.c`, so the touch additions (ring tap, mode-chip tap, page-dot row) are unaffected.

- **Known approximation:** "swipe" page navigation on this device is currently a tap-anywhere-advances
  + page-dot-jump combo, not a literal swipe gesture. Flagged for review — call out if a real left/right
  swipe gesture is needed instead.
- **Not verified in a real browser this round:** same limitation as prototypes/1.

## v4 (2026-12-20)
Same [redesign](../1/CHANGES.md) as prototypes/1 v4: no blue anywhere (green Smart variants, green Limit
indicator), all decorative dot rows removed (including this build's touch page-dot row), fixed the
"polka-dot" ring bug (fewer/wider ticks), fully gated error-state Home display, loadpoint name label,
vehicle name shown on Home and in Energy flow's Car row. Shared `ui_app.c`, so the touch-specific ring/
mode-chip tap handlers are unaffected — only the page-dot row (now removed) and swipe-approximation note
are touch-specific items.

- **Removed:** the page-dot row that previously let touch jump directly between Home / Energy flow / Plan.
  Touch navigation on this build now relies on tap-anywhere-advances and direct ring/mode-chip taps only;
  a real swipe gesture (see the v3 "known approximation" note) is still an open follow-up if needed.
- **Not verified in a real browser this round:** same limitation as prototypes/1.

