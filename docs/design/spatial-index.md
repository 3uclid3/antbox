# Incremental spatial index and entity selection

The first milestone is to click a moving ant or a colony and see a selection
ring that stays with it. Picking should examine nearby cells even when the
world contains millions of ants. The same index can later serve sensing and
viewport queries.

## Decisions

- Keep `sim::position` in the ECS as the only source of world coordinates.
- Store one `sim::spatial_index` in the ECS environment. It owns cell contents
  and reverse membership. No membership component or position cache.
- Index every entity with a position, including colonies. Consumers decide
  which candidates qualify through their own ECS queries.
- Maintain membership incrementally. Attach inserts, detach removes, and
  movement relocates only entities that cross a cell boundary.
- Keep selection in the workbench. The simulation runs identically with or
  without a selection.

**Invariant.** After each flush and each position-writing system, every entity
with a position appears exactly once in the cell containing that position.
Every reverse entry points back to the same entity in that cell. Entities
without positions have no entry.

## 1. Implement and test the index independently

Use [basic_spatial_grid](../../include/antbox/core/spatial_grid.hpp) with a
dense vector of entity handles per cell. Start with 32 world units per cell
and 16 cells per chunk edge as benchmark parameters. Keep both private.

Use a reverse map from the full `ant::entity` handle to a cell coordinate and
vector slot. Start with `std::unordered_map` and measure its memory cost.
The public handle is an opaque 64-bit enum. Do not assume dense IDs or decode
private generation bits.

| Operation | Behavior |
| --- | --- |
| `insert(entity, position)` | Append to the destination cell and record the slot. |
| `remove(entity)` | Move the last handle into the vacated slot, repair its reverse entry if needed, pop the last slot and erase the departing entry. |
| `update(entity, position)` | Compare the destination with recorded membership. Return immediately for the same cell. Otherwise relocate directly to the destination. |
| `visit_candidates(region, visitor) const` | Visit handles in intersecting cells without allocating chunks or exposing mutable storage. |

Assert on duplicate insertion and unknown removal or update. Store coordinates,
never cell pointers. Allocating or erasing a chunk can move other chunks.
Track occupancy per chunk so the last departure can reclaim an empty chunk
without scanning the world. Measure allocation churn at sparse boundaries.

For small regions, enumerate requested coordinates and use const `find`.
The current `visit_existing` scans every cell in every allocated chunk, even
for a single-cell request. Defer a separate large-region strategy until
viewport queries need it.

**Tests.** Cover same-cell updates, negative coordinates, exact boundaries,
multi-chunk jumps, removal of first/middle/last occupants, moving the swapped
entity again, empty chunk reclamation and reads of absent cells. Compare
randomized insert/move/remove sequences against a simple reference model.

## 2. Wire position lifecycle into bootstrap

Register the index in the schema and install callbacks before creating any
positioned entities. Initialize the environment alongside the existing
bootstrap environments and keep it alive for the simulation's lifetime.

- `on_attach<position>` inserts the entity using its attached position.
- `on_detach<position>` removes it by handle, including during destruction.

The current executor applies environment changes first. A callback whose
required environment is missing is skipped without retry, so cover the real
single-flush bootstrap path. Callbacks run on presence transitions. Replacing
a value while the component stays present needs explicit synchronization.

**Tests.** Confirm the current three colonies and 240 ants appear exactly once
in their expected cells. Exercise detach, reattach, destruction and subsequent
creation. Verify unrelated component changes leave membership intact.

## 3. Synchronize movement

Give [move](../../src/sim/motion/move.cpp) writable access to the index.
Compute the cell before and after integration. Call `update` only on crossings
to avoid a reverse-map lookup for every ant every tick. Reuse the grid's
coordinate conversion. Future teleports and inspector edits must also update
the index before any spatial reader runs.

Start with one writer. If movement becomes parallel, collect crossings per
worker and apply them before readers run. Never mutate shared cell vectors
concurrently or during a candidate visit.

**Tests.** Update the movement fixture to install the same callbacks and
environment. Check several ticks of motion within and across cells, including
two ants leaving the same cell. Compare candidates against ECS positions.

## 4. Pick and highlight an entity

- Add a left-button press and Escape to input, respecting ImGui capture.
- Store an optional entity handle in `bench::selection`. Pick against the
  displayed camera and positions before advancing simulation ticks. Continue
  accepting clicks while paused.
- Convert the cursor to world coordinates. Search a box covering the largest
  marker and a minimum screen-space tolerance divided by zoom. Include the
  upper boundary cell when converting to the grid's half-open region.
- Resolve candidates through typed queries and test exact distances. Use the
  colony's center marker, not the territory disk. Pick the nearest qualifying
  center and break ties consistently by handle.
- Clear on an empty click, Escape or loss of the selected position. Resolve
  the handle again at render time and draw a thin ring after world objects.

**Tests.** Cover pan, zoom, cell-edge clicks, overlapping candidates, UI
capture, paused selection, and deletion. Compare indexed picks with a
brute-force reference in tests. Check the ring visually during playback.

## 5. Add read-only inspection

Show live position, velocity, steering and a link to the affiliated colony
for ants. For colonies show position, territory radius, color and population.
Use the reverse affiliation join for members. A missing required join must
not hide a colony with zero members. Avoid enumerating a large population
every frame just to draw a collapsed panel. Keep camera following, editing
and generic reflection-based inspection separate.

## Performance checks

Run release benchmarks after movement integration and again after picking.
Use seeded clustered and dispersed populations of 100k, 1M and 5M ants where
memory permits. Record hardware, compiler, cell sizes and peak memory.

Compare movement alone with movement plus index maintenance. Report bootstrap
time, crossings per tick, median and p95 tick time, memory per entity, active
chunks, candidates per click and p95 pick latency. Include a dense colony
center and empty space. Hold local density fixed while increasing distant
population to detect accidental global scans. At 60 Hz the entire simulation
has 16.7 ms per tick. Report how much the index consumes separately from
rendering. These are measurement targets, not demonstrated capacities.

For each implementation step, register new files in CMake, format changed C++
and run the full debug test suite. Use the matching release preset for timing.
