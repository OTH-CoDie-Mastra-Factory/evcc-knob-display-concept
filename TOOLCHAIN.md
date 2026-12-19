# Toolchain

How the click prototypes are built. The prototypes run the **real LVGL** (v9.6.1) compiled to WebAssembly
with Emscripten, so widgets, fonts and knob input behave like on the device.

| Part | Version / where |
|---|---|
| LVGL | `v9.6.1`, pinned in [prototypes/_shell/proto.cmake](prototypes/_shell/proto.cmake) (`PROTO_LVGL_TAG`) and in the Pages workflow (`LVGL_TAG`) |
| LVGL config | [prototypes/_shell/lv_conf.h](prototypes/_shell/lv_conf.h): LVGL's template with SDL on, 1 MB heap, Montserrat 12/14/20/28/48 |
| Emscripten | 7.0.5 (Factory VM: `~mastra-factory/emsdk`; CI: `mymindstorm/setup-emsdk`) |
| Page around the canvas | [prototypes/_shell/shell.html](prototypes/_shell/shell.html): round mask, state panel, help line, feedback box |
| Browser glue | [prototypes/_shell/proto.c](prototypes/_shell/proto.c) / [proto.h](prototypes/_shell/proto.h) |

## Input mapping (browser → device)

| Device | Browser | LVGL |
|---|---|---|
| Turn the knob | Mouse wheel (or Tab / Shift+Tab) | encoder (`lv_sdl_mousewheel`), moves focus or changes the value in edit mode |
| Press the knob | Click the mouse wheel, or Enter | encoder press |
| Touch (if the device has it) | Left mouse button | pointer |

## Build one prototype

```
source ~/emsdk/emsdk_env.sh
emcmake cmake -S prototypes/<n> -B build/proto-<n>
cmake --build build/proto-<n>
cd build/proto-<n> && python3 -m http.server 8000     # open http://localhost:8000/
```
The first build downloads LVGL (FetchContent). `build/` is never committed.

## A new prototype

`prototypes/<n>/` where `<n>` is the prototyping issue number:
- `CMakeLists.txt` sets `PROTO_ISSUE`, `PROTO_VERSION`, `PROTO_TITLE`, `PROTO_WIDTH`, `PROTO_HEIGHT`, `PROTO_ROUND`,
  `PROTO_SOURCES` and includes `../_shell/proto.cmake` (copy [prototypes/0-hello](prototypes/0-hello/CMakeLists.txt)).
- `ui_*.c` implement `ui_init()`, `proto_set_state()`, `proto_state_name()` and call `proto_screen("<id>")` on every
  screen change (see [proto.h](prototypes/_shell/proto.h)). No browser code in `ui_*.c`.
- `CHANGES.md`: one entry per version.

## Publishing

[.github/workflows/pages.yml](.github/workflows/pages.yml) builds every prototype on `main` and on all `factory/*`
branches (the branch wins: it is the newer iteration) and publishes them at
`https://oth-codie-mastra-factory.github.io/evcc-knob-display-concept/prototypes/<n>/`, with an index page.
Only the current version of each prototype is online; older versions live on in git, in `CHANGES.md` and in the
journal's screenshots.
