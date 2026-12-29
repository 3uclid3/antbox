#include <antbox/sim/ant/steer_home.hpp>

#include <algorithm>

#include <ant/query.hpp>
#include <antbox/core/vec2.hpp>
#include <antbox/sim/ant/affiliation.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>

namespace antbox::sim {

auto steer_home::operator()(ant::query<query_signature> ants) const -> void
{
    for (auto ant : ants)
    {
        auto home = ant.join<affiliation, colony>();

        const auto& ant_position = ant.get<position>();
        const auto& home_position = home.get<position>();
        const auto& home_territory = home.get<territory>();
        auto& steer = ant.get<steering>();

        const vec2 displacement = home_position.vec - ant_position.vec;
        const float distance = length(displacement);
        const float edge = home_territory.radius * 0.8F;
        if (distance <= edge || distance == 0.0F)
            continue;

        const float strength = std::clamp((distance - edge) / (home_territory.radius - edge), 0.0F, 1.0F);
        steer.x += displacement.x / distance * strength * 140.0F;
        steer.y += displacement.y / distance * strength * 140.0F;
    }
}

} // namespace antbox::sim
