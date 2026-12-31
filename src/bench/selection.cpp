#include <antbox/bench/selection.hpp>

#include <algorithm>

#include <raylib.h>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/app/input.hpp>
#include <antbox/render/camera.hpp>
#include <antbox/render/draw_ants.hpp>
#include <antbox/render/draw_colonies.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>

namespace antbox::bench {

namespace {

struct marker
{
    vec2 center;
    float radius;
};

auto find_marker(ant::entity entity, selectable_ants& ants, selectable_colonies& colonies) -> std::optional<marker>
{
    if (auto row = ants.row(entity))
    {
        return marker{row->get<sim::position>().vec, draw_ants::marker_radius};
    }
    if (auto row = colonies.row(entity))
    {
        return marker{row->get<sim::position>().vec, draw_colonies::marker_radius};
    }
    return std::nullopt;
}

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

auto draw_selection::resolve(const selection& state, float zoom, selectable_ants& ants, selectable_colonies& colonies) -> std::optional<ring>
{
    if (!state.selected)
    {
        return std::nullopt;
    }
    const auto selected = find_marker(*state.selected, ants, colonies);
    if (!selected)
    {
        return std::nullopt;
    }

    const float inner = std::max(7.0F / zoom, selected->radius + 3.0F / zoom);
    return ring{selected->center, inner, inner + 1.5F / zoom};
}

auto draw_selection::operator()(ant::env_of<graphics_context, const selection, const camera> env, selectable_ants ants, selectable_colonies colonies) const -> void
{
    const auto highlight = resolve(env.get<selection>(), env.get<camera>().zoom, ants, colonies);
    if (highlight)
    {
        DrawRing(vec2_cast<Vector2>(highlight->center), highlight->inner_radius, highlight->outer_radius, 0.0F, 360.0F, 64, Color{245, 247, 250, 225});
    }
}

} // namespace antbox::bench
