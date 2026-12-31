# antbox

[![Build](https://github.com/3uclid3/antbox/actions/workflows/build.yml/badge.svg)](https://github.com/3uclid3/antbox/actions/workflows/build.yml)
[![codecov](https://codecov.io/gh/3uclid3/antbox/graph/badge.svg?token=2SGO73MLXC)](https://codecov.io/gh/3uclid3/antbox)

An ant-colony simulation sandbox built with [ant](https://github.com/3uclid3/ant).

> **The project is experimental and actively evolving.**

## Requirements

- GCC 16+ (or a C++26-conformant compiler with reflection support)
- CMake 3.30+
- Ninja

## Getting Started

Configure, build, and run a debug build:

```sh
cmake --preset debug
cmake --build build
./build/antbox
```

Run the tests with:

```sh
ctest --test-dir build --output-on-failure
```

## Playback

Press **Space** or click the play/pause button to pause and resume at the
selected speed. While paused, press `.` or click the step button to advance
one tick.

## Selection

Left-click an ant or the center of a colony to select it, even while paused.
An amber ripple marks each world click, including misses. A white ring
follows the selected entity. Expand or collapse components in the upper-right
inspector to view their live, read-only fields. Nested fields use dotted
paths such as `vec.x`. Velocity includes speed and color includes a swatch.
Click the **Colony** link under **Relationships** to select an ant's home
colony. The colony inspector shows its live population, including zero.
Navigation works while paused and leaves the camera in place. Click empty
space or press Escape to clear the selection. Close the window to quit.

Press `F` or click **Follow** in the inspector to keep the selected ant or
colony centered. The mouse wheel zooms around the followed entity, even while
paused. Press `F` again, click **Stop following**, pan with the arrow keys,
or drag with the middle mouse button to return to free camera control.
Changing or clearing the selection also stops following.

The inspector uses `ant::reflection::registry` populated during schema creation.
It displays unsupported leaf values by type name. To customize a type, add a
function returning `field_inspector::fields` from `const T&` and register it
with `override_with` in [the field inspector](src/bench/inspector/field_inspector.cpp).
Overrides apply to both component roots and nested fields.

The [relationship inspector](src/bench/inspector/relation_inspector.cpp)
shows selectable single targets as links and uses the reflected span size
to count collections without visiting each member. Register a formatter with
`override_with<T>(format)` to replace the display for both ends of a relation.
The formatter receives the relation descriptor, inspector, and selected entity
and returns `relation_inspector::relations`. It runs even when no links exist,
so the built-in affiliation formatter can show a population of zero.

## Spatial queries

Call `configure_lifecycle(db)` once per database before `bootstrap_simulation`
to register position callbacks. Bootstrap creates the
[spatial index](include/antbox/sim/spatial_index.hpp) as an ECS environment. Attaching a position inserts the entity handle.
Detaching the position or destroying the entity removes it. The movement system
updates membership when an entity crosses a cell boundary. Other systems
that change positions in place must also call `update` on cell crossings.

Use `coordinate_at` to convert world positions
to cells. `visit_candidates` takes a half-open cell region and visits every
handle in those cells. Read positions from the ECS for exact distance checks.

## Developing with ant

Antbox enables the scheduler and read-only reflection libraries from `ant`. The default presets fetch the pinned version of `ant`. When the `ant` and `antbox` repositories are sibling directories, use a local preset to build against the local checkout instead:

```text
projects/
├── ant/
└── antbox/
```

```sh
cmake --preset debug-local
cmake --build build
```

Local variants are also available for the `release` and `coverage` presets. All presets share the `build` directory so editors can consistently find `build/compile_commands.json`; delete that directory when switching between fetched and local `ant` if a clean dependency configuration is needed.

## Design

The current vertical slice renders several colonies of wandering ants. Each ant is
an ECS entity with position, velocity, and steering components and an
affiliation relationship to its colony.
Simulation updates run at a fixed timestep independently of rendering.

**Application structure**

The `antbox.app` executable and unit tests link the same internal `antbox`
library so tests can exercise application behavior directly. Both use headers
under `include/antbox`.

The [setup](include/antbox/setup) folder groups schema creation, lifecycle callbacks,
schedule configuration, and simulation bootstrap.

Application systems live under [input](include/antbox/app/input),
[time](include/antbox/app/time), and
[window](include/antbox/app/window). Use `<antbox/app/input/input.hpp>` to
access the current frame’s mouse and keyboard state.

The application clock starts after the initial population is indexed. It
advances before each frame’s updates, including while paused. The tick
accumulator uses elapsed time scaled by playback speed to drive the fixed-step
simulation.

The workbench groups [inspector](include/antbox/bench/inspector), [playback](include/antbox/bench/playback),
[ripple](include/antbox/bench/ripple), and [selection](include/antbox/bench/selection)
by feature. Each system has its own header and source file. Include the state
header directly when you only need the data, such as
`<antbox/bench/selection/selection.hpp>` for the selected entity.

Rendering groups [camera controls](include/antbox/render/camera),
[frame and pass boundaries](include/antbox/render/pipeline), and
[simulation drawing](include/antbox/render/sim). Shared types `color` and
`graphics_context` live directly under `render`.

**The sandbox develops alongside the framework.**
Remote builds stay reproducible by pinning `ant` to a commit, while local presets make it straightforward to evolve both repositories together.

## License

[MIT](LICENSE)
