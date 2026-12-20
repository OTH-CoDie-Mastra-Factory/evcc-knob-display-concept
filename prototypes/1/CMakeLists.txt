cmake_minimum_required(VERSION 3.16)
project(proto_1 C)

# Elecrow 1.28" round knob display (240x240, knob-only). Shares ui_app.c with
# prototypes/1-touch (480x480, knob + touch) via PROTO_TOUCH=0.
set(PROTO_ISSUE 1)
set(PROTO_VERSION "v10")
set(PROTO_TITLE "evcc knob remote - 1.28in (knob only)")
set(PROTO_WIDTH 240)
set(PROTO_HEIGHT 240)
set(PROTO_ROUND ON)
set(PROTO_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/ui_app.c)

include(${CMAKE_CURRENT_SOURCE_DIR}/../_shell/proto.cmake)

target_compile_definitions(index PRIVATE PROTO_TOUCH=0)
