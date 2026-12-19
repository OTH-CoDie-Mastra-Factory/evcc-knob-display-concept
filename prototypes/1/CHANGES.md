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
