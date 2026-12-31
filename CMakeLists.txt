cmake_minimum_required(VERSION 3.30)
project(antbox VERSION 0.1.0 LANGUAGES C CXX)

#
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# options
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
  option(ANTBOX_BUILD_TESTS "Build antbox tests" ON)
else()
  option(ANTBOX_BUILD_TESTS "Build antbox tests" OFF)
endif()

# dependencies
include(FetchContent)

FetchContent_Declare(
  ant
  GIT_REPOSITORY https://github.com/3uclid3/ant.git
  GIT_TAG 897a4fcbe36e05530b14be96a27585fa2cf8d559
)

set(ANT_BUILD_SCHEDULER ON)
set(ANT_BUILD_REFLECTION ON)
set(ANT_BUILD_TESTING ${ANTBOX_BUILD_TESTS})
FetchContent_MakeAvailable(ant)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/rlimgui.cmake")

# warning
add_library(antbox_warnings INTERFACE)
target_compile_options(antbox_warnings INTERFACE
  $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic -Werror>
  $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wall -Wextra -Wpedantic -Werror>
  $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX>
)

# antbox
add_library(antbox STATIC)
add_library(antbox::antbox ALIAS antbox)
target_link_libraries(antbox
  PUBLIC
    ant::ant
    ant::reflection
    ant::scheduler
  PRIVATE
    antbox_warnings
    rlimgui::rlimgui
)
target_compile_features(antbox PUBLIC cxx_std_26)
target_compile_options(antbox PUBLIC -freflection) # experimental
target_sources(antbox
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      include/antbox/app/input/input.hpp
      include/antbox/app/input/poll_input.hpp
      include/antbox/app/time/advance_application_clock.hpp
      include/antbox/app/time/application_clock.hpp
      include/antbox/app/time/tick_accumulator.hpp
      include/antbox/app/window/poll_window.hpp
      include/antbox/bench/inspector/draw_inspector.hpp
      include/antbox/bench/inspector/field_inspector.hpp
      include/antbox/bench/inspector/relation_inspector.hpp
      include/antbox/bench/playback/draw_playback.hpp
      include/antbox/bench/playback/format_tick_count.hpp
      include/antbox/bench/playback/playback.hpp
      include/antbox/bench/playback/update_playback.hpp
      include/antbox/bench/ripple/draw_ripples.hpp
      include/antbox/bench/ripple/expire_ripples.hpp
      include/antbox/bench/ripple/ripple.hpp
      include/antbox/bench/ripple/spawn_ripple.hpp
      include/antbox/bench/selection/draw_selection.hpp
      include/antbox/bench/selection/follow_selection.hpp
      include/antbox/bench/selection/marker.hpp
      include/antbox/bench/selection/select_entity.hpp
      include/antbox/bench/selection/selection.hpp
      include/antbox/bench/selection/selection_queries.hpp
      include/antbox/core/chrono.hpp
      include/antbox/core/spatial_grid.hpp
      include/antbox/core/vec2.hpp
      include/antbox/render/camera/camera.hpp
      include/antbox/render/camera/update_camera.hpp
      include/antbox/render/color.hpp
      include/antbox/render/graphics_context.hpp
      include/antbox/render/pipeline/begin_render.hpp
      include/antbox/render/pipeline/begin_render_rlimgui.hpp
      include/antbox/render/pipeline/begin_render_world.hpp
      include/antbox/render/pipeline/end_render.hpp
      include/antbox/render/pipeline/end_render_rlimgui.hpp
      include/antbox/render/pipeline/end_render_world.hpp
      include/antbox/render/sim/draw_ants.hpp
      include/antbox/render/sim/draw_colonies.hpp
      include/antbox/render/sim/markers.hpp
      include/antbox/run.hpp
      include/antbox/sim/ant/affiliation.hpp
      include/antbox/setup/bootstrap_simulation.hpp
      include/antbox/setup/configure_lifecycle.hpp
      include/antbox/setup/configure_schedules.hpp
      include/antbox/setup/create_schema.hpp
      include/antbox/sim/ant/steer_home.hpp
      include/antbox/sim/ant/wander.hpp
      include/antbox/sim/colony/territory.hpp
      include/antbox/sim/motion/move.hpp
      include/antbox/sim/motion/position.hpp
      include/antbox/sim/motion/steering.hpp
      include/antbox/sim/motion/velocity.hpp
      include/antbox/sim/spatial_index.hpp
      include/antbox/sim/time/advance_clock.hpp
      include/antbox/sim/time/clock.hpp
  PRIVATE
    src/app/input/input.cpp
    src/app/input/poll_input.cpp
    src/app/time/advance_application_clock.cpp
    src/app/time/tick_accumulator.cpp
    src/app/window/poll_window.cpp
    src/bench/inspector/draw_inspector.cpp
    src/bench/inspector/field_inspector.cpp
    src/bench/inspector/relation_inspector.cpp
    src/bench/playback/draw_playback.cpp
    src/bench/playback/format_tick_count.cpp
    src/bench/playback/playback.cpp
    src/bench/playback/update_playback.cpp
    src/bench/ripple/draw_ripples.cpp
    src/bench/ripple/expire_ripples.cpp
    src/bench/ripple/spawn_ripple.cpp
    src/bench/selection/draw_selection.cpp
    src/bench/selection/follow_selection.cpp
    src/bench/selection/marker.cpp
    src/bench/selection/select_entity.cpp
    src/render/camera/update_camera.cpp
    src/render/color.cpp
    src/render/pipeline/begin_render.cpp
    src/render/pipeline/begin_render_rlimgui.cpp
    src/render/pipeline/begin_render_world.cpp
    src/render/pipeline/end_render.cpp
    src/render/pipeline/end_render_rlimgui.cpp
    src/render/pipeline/end_render_world.cpp
    src/render/sim/draw_ants.cpp
    src/render/sim/draw_colonies.cpp
    src/setup/bootstrap_simulation.cpp
    src/setup/configure_lifecycle.cpp
    src/setup/configure_schedules.cpp
    src/setup/create_schema.cpp
    src/sim/ant/steer_home.cpp
    src/sim/ant/wander.cpp
    src/sim/motion/move.cpp
    src/sim/spatial_index.cpp
    src/sim/time/advance_clock.cpp
    src/run.cpp
)
rlimgui_embed_font(
  TARGET antbox
  FONT fonts/JetBrainsMono-Regular.ttf
  SYMBOL jetbrains_mono_regular
)

# antbox.app
add_executable(antbox.app app/main.cpp)
set_target_properties(antbox.app PROPERTIES OUTPUT_NAME antbox)
target_link_libraries(antbox.app PRIVATE antbox_warnings antbox::antbox)

# tests
if(ANTBOX_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
