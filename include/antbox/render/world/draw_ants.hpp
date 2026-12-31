#pragma once

#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>
#include <antbox/sim/ant/affiliation.hpp>

namespace antbox::sim {

struct territory;
struct position;
struct velocity;

} // namespace antbox::sim

namespace antbox {

struct color;
struct graphics_context;

struct draw_ants
{
    static constexpr float marker_radius = 6.0F;

    using query_signature = ant::query_signature<const sim::position, const sim::velocity, ant::join<sim::affiliation, sim::colony, const sim::territory, const color>>;

    auto operator()(ant::env_of<graphics_context> ctx, ant::query<query_signature> ants) const -> void;
};

} // namespace antbox
