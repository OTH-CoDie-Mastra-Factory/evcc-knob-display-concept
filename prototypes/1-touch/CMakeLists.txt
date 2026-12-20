cmake_minimum_required(VERSION 3.16)
project(proto_1_touch C)

# Elecrow 2.1" round knob+touch display (480x480). Shares ui_app.c with
# prototypes/1 (240x240, knob-only) via PROTO_TOUCH=1.
set(PROTO_ISSUE 1)
set(PROTO_VERSION "v10")
set(PROTO_TITLE "evcc knob remote - 2.1in (knob + touch)")
set(PROTO_WIDTH 480)
set(PROTO_HEIGHT 480)
set(PROTO_ROUND ON)
set(PROTO_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../1/ui_app.c)

include(${CMAKE_CURRENT_SOURCE_DIR}/../_shell/proto.cmake)

target_compile_definitions(index PRIVATE PROTO_TOUCH=1)
