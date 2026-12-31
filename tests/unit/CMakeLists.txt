# antbox_unit
add_executable(antbox_unit
  src/app/input/input_tests.cpp
  src/app/time/advance_application_clock_tests.cpp
  src/app/time/tick_accumulator_tests.cpp
  src/bench/inspector/field_inspector_tests.cpp
  src/bench/inspector/inspector_tests.cpp
  src/bench/inspector/relation_inspector_tests.cpp
  src/bench/playback/format_tick_count_tests.cpp
  src/bench/playback/playback_tests.cpp
  src/bench/playback/update_playback_tests.cpp
  src/bench/ripple/ripple_tests.cpp
  src/bench/selection/selection_tests.cpp
  src/core/spatial_grid_tests.cpp
  src/core/vec2_tests.cpp
  src/render/camera/update_camera_tests.cpp
  src/sim/ant/steer_home_tests.cpp
  src/sim/motion/move_tests.cpp
  src/setup/bootstrap_simulation_tests.cpp
  src/setup/configure_lifecycle_tests.cpp
  src/sim/spatial_index_tests.cpp

  src/system_fixture.hpp
  src/main.cpp
)
target_compile_definitions(antbox_unit PRIVATE DOCTEST_CONFIG_USE_STD_HEADERS)

target_link_libraries(antbox_unit
    PRIVATE
      antbox_warnings
      antbox::antbox
      ant::testing
      doctest::doctest
)

target_compile_options(antbox_unit
  PRIVATE
  -fexceptions # exception for doctest REQUIRE
)

# discover tests
include(${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake)
doctest_discover_tests(antbox_unit PROPERTIES LABELS unit)
