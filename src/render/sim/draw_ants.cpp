#include <antbox/render/sim/draw_ants.hpp>

#include <cmath>

#include <raylib.h>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/render/sim/markers.hpp>
#include <antbox/sim/ant/affiliation.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>

namespace antbox {

auto draw_ants::operator()(ant::env_of<graphics_context>, ant::query<query_signature> ants) const -> void
{
    for (auto ant : ants)
    {
        const auto& pos = ant.get<sim::position>();
        const auto& vel = ant.get<sim::velocity>();
        auto home = ant.join<sim::affiliation, sim::colony>();
        const color tint = home.get<color>();
        const float heading = std::atan2(vel.y, vel.x);
        const Vector2 center = vec2_cast<Vector2>(pos.vec);
        const Vector2 nose{center.x + std::cos(heading) * ant_marker_radius, center.y + std::sin(heading) * ant_marker_radius};
        DrawLineEx(center, nose, 2.0f, tint);
        DrawCircleV(center, 2.3f, tint);
    }
}

} // namespace antbox
