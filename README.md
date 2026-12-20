# evcc-knob-display: concept

The concept documentation for [evcc-knob-display](https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display),
a round 240×240 display with a rotary knob that shows and controls an evcc charging point.

This repo is where the **UI is explored**: click prototypes you can try in the browser, the feedback on them,
the decisions that came out of it, and the specs that go to development. The product repo only receives the
approved specs.

**Try the prototypes:** https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/

## Current concept

A knob+touch remote for one evcc loadpoint, following the UI concept of
[andig/evcc-knob](https://github.com/andig/evcc-knob). The spec targets two round knob+touch boards — the
2.1" 480×480 Elecrow display and a 1.8" 360×360 ESP32-S3 knob display; the 1.28" knob-only prototype was
dropped from scope ([issue #1](https://github.com/OTH-CoDie-Mastra-Factory/evcc-knob-display-concept/issues/1)).

- **Screens:** Home (SoC ring + limit marker, mode, charge power), mode picker (Aus / Smart / Min+Solar /
  Smart max / Schnell), SoC limit editor, energy flow (solar / battery / grid / car), charging plan
  (departure, target, charging window, grid price).
- **Prototype:** v10 — [1.28" knob-only](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1/) ·
  [2.1" knob+touch](https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/1-touch/)
  (reference for the 2.1"/1.8" UI; see the spec for the final device scope).
- **Spec:** [specs/1-evcc-knob-remote.md](specs/1-evcc-knob-remote.md).
- **Decisions:** [D-001](DECISIONS.md) decided — the firmware moves to LVGL, LovyanGFX is dropped.

## How the concept is made

The Factory board **prototype-and-spec** runs every issue in this repo:

```
Inbox ─► Context ─► Prototype ─► Test ─┬─► Spec ─► Spec review ─► Done
(you)    (agent      (agent)     (you) │   (agent)  (you merge
         interview)     ▲              │            the spec PR)
                        └── iterate ───┘
```

1. **Open an issue** with the *Prototyping request* form (problem, users, framework, production repo).
2. **Context:** the agent interviews you and writes a brief; you approve it.
3. **Prototype ⇄ Test:** the agent builds a real LVGL prototype and posts the link; you try it and send
   feedback with the box next to the screen. Repeat until you are satisfied.
4. **Spec:** the agent writes the spec in [specs/](specs/) with screenshots and opens a PR. **Merging it is the approval.**
5. A workflow turns the merged spec into an issue *Spec: …* (label `spec-ready`); you take it over to the
   production repo, where development starts.

| File | Content |
|---|---|
| [JOURNAL.md](JOURNAL.md) | The prototyping journey, round by round |
| [DECISIONS.md](DECISIONS.md) | UI decisions with reasons and open decisions |
| [specs/](specs/) | Approved specs (SDD) with screenshots |
| [prototypes/](prototypes/) | One folder per prototyping issue; `_shell/` is the shared page and build |
| [TOOLCHAIN.md](TOOLCHAIN.md) | How prototypes are built and published, input mapping |

How the Factory itself is set up is documented in the Factory's own manual, not here.
