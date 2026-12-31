#include <antbox/bench/selection/draw_selection.hpp>

#include <algorithm>

#include <raylib.h>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/bench/selection/marker.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>

namespace antbox::bench {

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
