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
#include <antbox/render/world/draw_ants.hpp>
#include <antbox/render/world/draw_colonies.hpp>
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
    const float radius = std::max({tolerance, draw_ants::marker_radius, draw_colonies::marker_radius});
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
    auto& selected = env.get<selection>().selected;
    const auto& in = env.get<input>();
    if (in.keyboard.escape.pressed)
    {
        selected.reset();
    }
    else if (in.mouse.left.pressed)
    {
        const auto& cam = env.get<camera>();
        const auto offset = in.mouse.position - env.get<graphics_context>().viewport_size * 0.5F;
        selected = pick(cam.target + offset / cam.zoom, cam.zoom, env.get<sim::spatial_index>(), ants, colonies);
    }
    else if (selected && !find_marker(*selected, ants, colonies))
    {
        selected.reset();
    }
}

} // namespace antbox::bench
