#include <antbox/bench/selection/select_entity.hpp>

#include <algorithm>
#include <optional>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/bench/selection/marker.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/render/sim/markers.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>

namespace antbox::bench {

namespace {

auto pick(vec2 cursor, float zoom, const sim::spatial_index& index, selectable_ants& ants, selectable_colonies& colonies) -> std::optional<ant::entity>
{
    constexpr float minimum_pixels = 6.0F;
    const float tolerance = minimum_pixels / zoom;
    const float radius = std::max({tolerance, ant_marker_radius, colony_marker_radius});
    const vec2 extent{radius, radius};
    const auto first = index.coordinate_at(cursor - extent);
    const auto last = index.coordinate_at(cursor + extent);

    std::optional<ant::entity> nearest;
    float best_squared = 0.0F;
    index.visit_candidates({first, {last.x + 1, last.y + 1}}, [&](ant::entity entity) {
        const auto candidate = find_marker(entity, ants, colonies);
        if (!candidate)
        {
            return;
        }

        const float hit_radius = std::max(tolerance, candidate->radius);
        const float squared = length_squared(candidate->center - cursor);
        if (squared > hit_radius * hit_radius)
        {
            return;
        }

        if (!nearest || squared < best_squared || (squared == best_squared && entity < *nearest))
        {
            nearest = entity;
            best_squared = squared;
        }
    });
    return nearest;
}

} // namespace

auto select_entity::operator()(ant::env_of<selection, const input, const camera, const graphics_context, const sim::spatial_index> env,
                               selectable_ants ants,
                               selectable_colonies colonies) const -> void
{
    auto& state = env.get<selection>();
    const auto& in = env.get<input>();
    if (in.keyboard.escape.pressed)
    {
        state.select(std::nullopt);
    }
    else if (in.mouse.left.pressed)
    {
        const auto& cam = env.get<camera>();
        const auto offset = in.mouse.position - env.get<graphics_context>().viewport_size * 0.5F;
        state.select(pick(cam.target + offset / cam.zoom, cam.zoom, env.get<sim::spatial_index>(), ants, colonies));
    }
    else if (state.selected && !find_marker(*state.selected, ants, colonies))
    {
        state.select(std::nullopt);
    }

    if (length_squared(in.arrow_direction()) > 0 || length_squared(in.middle_drag()) > 0)
    {
        state.following = false;
    }
    else if (in.keyboard.f.pressed)
    {
        state.toggle_follow();
    }
}

} // namespace antbox::bench
