#pragma once

#include <optional>

#include <ant/env_fwd.hpp>
#include <antbox/bench/selection/selection_queries.hpp>
#include <antbox/core/vec2.hpp>

namespace antbox {

struct camera;
struct graphics_context;

namespace bench {

struct selection;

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
