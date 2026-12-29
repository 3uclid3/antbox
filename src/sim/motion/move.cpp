#include <antbox/sim/motion/move.hpp>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/core/vec2.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>
#include <antbox/sim/time/clock.hpp>

namespace antbox::sim {

auto move::operator()(ant::env_of<const clock, spatial_index> env, ant::query_of<position, velocity, const steering> query) const -> void
{
    const float delta = env.get<clock>().delta;
    auto& index = env.get<spatial_index>();
    for (auto row : query)
    {
        auto& pos = row.get<position>();
        auto& vel = row.get<velocity>();
        const auto& steer = row.get<steering>();

        const float speed = length(vel);
        vel.x += steer.x * delta;
        vel.y += steer.y * delta;

        const float steered_speed = length(vel);
        if (speed > 0.0F && steered_speed > 0.0F)
        {
            vel.x *= speed / steered_speed;
            vel.y *= speed / steered_speed;
        }

        const auto previous_cell = spatial_index::coordinate_at(pos.vec);
        pos.vec.x += vel.x * delta;
        pos.vec.y += vel.y * delta;
        if (spatial_index::coordinate_at(pos.vec) != previous_cell)
            index.update(row.entity(), pos.vec);
    }
}

} // namespace antbox::sim
