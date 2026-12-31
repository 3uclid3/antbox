#pragma once

#include <optional>

#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>
#include <antbox/core/vec2.hpp>

namespace antbox {

struct camera;
struct graphics_context;

namespace sim {

struct position;
struct territory;

} // namespace sim

namespace bench {

struct selection;

struct draw_selection
{
    using query_signature = ant::query_signature<const sim::position, const sim::territory*>;

    struct ring
    {
        vec2 center;
        float inner_radius;
        float outer_radius;
    };

    [[nodiscard]] static auto resolve(const selection& state, float zoom, ant::query<query_signature>& targets) -> std::optional<ring>;

    auto operator()(ant::env_of<graphics_context, const selection, const camera> env,
                    ant::query<query_signature> targets) const -> void;
};

} // namespace bench
} // namespace antbox
