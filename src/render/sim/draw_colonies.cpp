#include <antbox/render/sim/draw_colonies.hpp>

#include <raylib.h>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/render/sim/markers.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>

namespace antbox {

auto draw_colonies::operator()(ant::env_of<graphics_context>, ant::query<query_signature> query) const -> void
{
    for (auto row : query)
    {
        const auto& home = row.get<sim::territory>();
        const auto& tint = row.get<color>();
        const auto& pos = row.get<sim::position>();
        const Vector2 center = vec2_cast<Vector2>(pos.vec);
        DrawCircleLinesV(center, home.radius, Fade(tint, 0.22F));
        DrawCircleV(center, 9.0F, tint);
        DrawCircleLinesV(center, colony_marker_radius, Fade(tint, 0.55F));
    }
}

} // namespace antbox
