#pragma once

#include <ant/query_fwd.hpp>
#include <antbox/sim/ant/affiliation.hpp>

namespace antbox {

struct color;

namespace sim {

struct position;
struct territory;
struct velocity;

} // namespace sim

namespace bench {

using selectable_ants = ant::query_of<const sim::position, const sim::velocity, ant::join<sim::affiliation, sim::colony, const sim::territory, const color>>;
using selectable_colonies = ant::query_of<const sim::territory, const color, const sim::position>;

} // namespace bench
} // namespace antbox
