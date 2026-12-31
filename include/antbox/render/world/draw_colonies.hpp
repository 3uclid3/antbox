#pragma once

#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>

namespace antbox::sim {

struct territory;
struct position;

} // namespace antbox::sim

namespace antbox {

struct color;
struct graphics_context;

struct draw_colonies
{
    static constexpr float marker_radius = 13.0F;
    using query_signature = ant::query_signature<const sim::territory, const color, const sim::position>;

    auto operator()(ant::env_of<graphics_context> ctx, ant::query<query_signature> query) const -> void;
};

} // namespace antbox
