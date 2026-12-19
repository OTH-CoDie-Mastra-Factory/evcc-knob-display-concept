cmake_minimum_required(VERSION 3.16)
project(proto_0_hello C)

# Scaffold test for the shared shell, not a product concept.
set(PROTO_ISSUE 0)
set(PROTO_VERSION "v1")
set(PROTO_TITLE "Hello knob (scaffold test)")
set(PROTO_WIDTH 240)
set(PROTO_HEIGHT 240)
set(PROTO_ROUND ON)
set(PROTO_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/ui_hello.c)

include(${CMAKE_CURRENT_SOURCE_DIR}/../_shell/proto.cmake)
