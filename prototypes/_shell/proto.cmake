# Shared build for all browser prototypes (LVGL compiled to WebAssembly with Emscripten).
#
# A prototype's CMakeLists.txt sets PROTO_ISSUE, PROTO_VERSION, PROTO_TITLE, PROTO_WIDTH, PROTO_HEIGHT,
# PROTO_ROUND (ON/OFF) and PROTO_SOURCES, then includes this file. Build it with:
#   source ~/emsdk/emsdk_env.sh
#   emcmake cmake -S prototypes/<n> -B build/proto-<n> && cmake --build build/proto-<n>
# Output: build/proto-<n>/index.html (one self-contained file).

cmake_minimum_required(VERSION 3.16)

if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Configure with emcmake (Emscripten), see TOOLCHAIN.md")
endif()

set(PROTO_SHELL_DIR ${CMAKE_CURRENT_LIST_DIR})
set(PROTO_LVGL_TAG "v9.6.1" CACHE STRING "LVGL release used by all prototypes")

# LVGL sources: LVGL_DIR (e.g. a checkout shared by CI) or a pinned download.
if(NOT LVGL_DIR)
  include(FetchContent)
  FetchContent_Declare(lvgl
    GIT_REPOSITORY https://github.com/lvgl/lvgl.git
    GIT_TAG ${PROTO_LVGL_TAG}
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR do-not-build-with-lvgl-cmake)
  FetchContent_MakeAvailable(lvgl)
  set(LVGL_DIR ${lvgl_SOURCE_DIR})
endif()

file(GLOB_RECURSE PROTO_LVGL_SOURCES CONFIGURE_DEPENDS ${LVGL_DIR}/src/*.c)
add_library(lvgl STATIC ${PROTO_LVGL_SOURCES})
target_include_directories(lvgl PUBLIC ${LVGL_DIR} ${PROTO_SHELL_DIR})
target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)
target_compile_options(lvgl PUBLIC -O2 -sUSE_SDL=2)

# Which GitHub repo the feedback box opens issues in: CI sets GITHUB_REPOSITORY, else the git remote.
if(DEFINED ENV{GITHUB_REPOSITORY})
  set(PROTO_REPO $ENV{GITHUB_REPOSITORY})
else()
  execute_process(COMMAND git -C ${CMAKE_CURRENT_SOURCE_DIR} remote get-url origin
    OUTPUT_VARIABLE _remote OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  string(REGEX REPLACE ".*github.com[:/]([^/]+/[^/.]+)(\\.git)?$" "\\1" PROTO_REPO "${_remote}")
endif()

foreach(_v PROTO_ISSUE PROTO_VERSION PROTO_TITLE PROTO_WIDTH PROTO_HEIGHT PROTO_SOURCES)
  if(NOT DEFINED ${_v})
    message(FATAL_ERROR "${_v} must be set in the prototype's CMakeLists.txt")
  endif()
endforeach()
if(PROTO_ROUND)
  set(PROTO_ROUND_INT 1)
else()
  set(PROTO_ROUND_INT 0)
endif()

add_executable(index ${PROTO_SOURCES} ${PROTO_SHELL_DIR}/proto.c)
target_link_libraries(index PRIVATE lvgl)
target_compile_definitions(index PRIVATE
  PROTO_ISSUE=${PROTO_ISSUE}
  PROTO_VERSION="${PROTO_VERSION}"
  PROTO_TITLE="${PROTO_TITLE}"
  PROTO_REPO="${PROTO_REPO}"
  PROTO_WIDTH=${PROTO_WIDTH}
  PROTO_HEIGHT=${PROTO_HEIGHT}
  PROTO_ROUND=${PROTO_ROUND_INT})
set_target_properties(index PROPERTIES SUFFIX ".html")
target_link_options(index PRIVATE
  -sUSE_SDL=2
  -sSINGLE_FILE=1
  -sALLOW_MEMORY_GROWTH=1
  -sINITIAL_MEMORY=33554432
  "-sEXPORTED_FUNCTIONS=_main,_proto_set_state,_proto_state_name,_proto_info"
  "-sEXPORTED_RUNTIME_METHODS=ccall,UTF8ToString"
  --shell-file ${PROTO_SHELL_DIR}/shell.html)
set_property(TARGET index APPEND PROPERTY LINK_DEPENDS ${PROTO_SHELL_DIR}/shell.html)
