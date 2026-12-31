#include <antbox/setup/configure_lifecycle.hpp>

#include <ant/database.hpp>
#include <ant/env.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/spatial_index.hpp>

namespace antbox {

auto configure_lifecycle(ant::database& database) -> void
{
    database.on_attach<sim::position>([](ant::entity entity, const sim::position& position, ant::env_of<sim::spatial_index> env) {
        env.get<sim::spatial_index>().insert(entity, position.vec);
    });
    database.on_detach<sim::position>([](ant::entity entity, const sim::position&, ant::env_of<sim::spatial_index> env) {
        env.get<sim::spatial_index>().remove(entity);
    });
}

} // namespace antbox
