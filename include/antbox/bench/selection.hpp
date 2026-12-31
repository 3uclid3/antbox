#pragma once

#include <optional>

#include <ant/entity.hpp>
#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>
#include <antbox/core/vec2.hpp>
#include <antbox/sim/ant/affiliation.hpp>

namespace antbox {

struct camera;
struct color;
struct graphics_context;
struct input;

namespace sim {

struct position;
class spatial_index;
struct territory;
struct velocity;

} // namespace sim

namespace bench {

struct selection
{
    std::optional<ant::entity> selected;
};

using selectable_ants = ant::query_of<const sim::position, const sim::velocity, ant::join<sim::affiliation, sim::colony, const sim::territory, const color>>;
using selectable_colonies = ant::query_of<const sim::territory, const color, const sim::position>;

struct select_entity
{
    auto operator()(ant::env_of<selection, const input, const camera, const graphics_context, const sim::spatial_index> env,
                    selectable_ants ants,
                    selectable_colonies colonies) const -> void;
};

struct draw_selection
{
    struct ring
    {
        vec2 center;
        float inner_radius;
        float outer_radius;
    };

    [[nodiscard]] static auto resolve(const selection& state, float zoom, selectable_ants& ants, selectable_colonies& colonies) -> std::optional<ring>;

    auto operator()(ant::env_of<graphics_context, const selection, const camera> env,
                    selectable_ants ants,
                    selectable_colonies colonies) const -> void;
};

} // namespace bench
} // namespace antbox
