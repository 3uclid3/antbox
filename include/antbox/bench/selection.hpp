#pragma once

#include <optional>

#include <ant/entity.hpp>
#include <ant/env_fwd.hpp>
#include <antbox/core/vec2.hpp>
#include <antbox/render/draw_ants.hpp>
#include <antbox/render/draw_colonies.hpp>

namespace antbox {

struct camera;
struct input;
namespace sim { class spatial_index; }

namespace bench {

struct selection
{
    std::optional<ant::entity> selected;
};

struct select_entity
{
    auto operator()(ant::env_of<selection, const input, const camera, const graphics_context, const sim::spatial_index> env,
                    ant::query<draw_ants::query_signature> ants,
                    ant::query<draw_colonies::query_signature> colonies) const -> void;
};

struct draw_selection
{
    struct ring
    {
        vec2 center;
        float inner_radius;
        float outer_radius;
    };

    [[nodiscard]] static auto resolve(const selection& state, float zoom, ant::query<draw_ants::query_signature>& ants, ant::query<draw_colonies::query_signature>& colonies) -> std::optional<ring>;

    auto operator()(ant::env_of<graphics_context, const selection, const camera> env,
                    ant::query<draw_ants::query_signature> ants,
                    ant::query<draw_colonies::query_signature> colonies) const -> void;
};

} // namespace bench
} // namespace antbox
