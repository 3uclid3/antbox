#include "bootstrap_simulation.hpp"

#include <random>

#include <ant/batch.hpp>
#include <ant/changeset.hpp>
#include <ant/database.hpp>
#include <ant/env.hpp>
#include <antbox/app/application_clock.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/bench/playback/playback.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/sim/ant/affiliation.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>
#include <antbox/sim/time/clock.hpp>

namespace antbox {

using bootstrap_changeset_signature = ant::changeset_signature<
    ant::create,
    ant::link<sim::affiliation>,
    ant::attach<
        sim::position,
        sim::velocity,
        sim::steering,
        sim::territory,
        color>,
    ant::set_env<
        application_clock,
        camera,
        sim::clock,
        graphics_context,
        input,
        bench::playback,
        bench::selection,
        sim::spatial_index>>;

constexpr std::array centers{
    sim::position{-230.0f, -100.0f},
    sim::position{230.0f, -100.0f},
    sim::position{0.0f, 170.0f},
};

constexpr std::array colors{
    color::red,
    color::green,
    color::blue,
};

auto register_spatial_callbacks(ant::database& database) -> void
{
    database.on_attach<sim::position>([](ant::entity entity, sim::position& position, ant::env_of<sim::spatial_index> env) {
        env.get<sim::spatial_index>().insert(entity, position.vec);
    });
    database.on_detach<sim::position>([](ant::entity entity, const sim::position&, ant::env_of<sim::spatial_index> env) {
        env.get<sim::spatial_index>().remove(entity);
    });
}

auto bootstrap_simulation(ant::database& database, float delta) -> void
{
    register_spatial_callbacks(database);

    ant::batch changes{database.schema()};
    database.execute([delta](ant::changeset<bootstrap_changeset_signature> cs) {
        cs.set_env<camera>();
        cs.set_env<sim::clock>(sim::clock{.delta = delta});
        cs.set_env<application_clock>();
        cs.set_env<graphics_context>(graphics_context{.clear_color = {24, 27, 33, 255}});
        cs.set_env<input>();
        cs.set_env<bench::playback>();
        cs.set_env<bench::selection>();
        cs.set_env<sim::spatial_index>();

        std::array<ant::entity, centers.size()> colonies;
        std::mt19937 random{0xA17B0U};
        std::uniform_real_distribution<float> angle_distribution{0.0f, 2.0f * std::numbers::pi_v<float>};
        std::uniform_real_distribution<float> radius_distribution{0.0f, 40.0f};

        for (std::size_t index = 0; index < colonies.size(); ++index)
        {
            colonies[index] = cs.create();
            cs.attach<sim::position>(colonies[index], centers[index]);
            cs.attach<sim::territory>(colonies[index], 180.0f);
            cs.attach<color>(colonies[index], colors[index]);
        }

        for (std::size_t colony_index = 0; colony_index < colonies.size(); ++colony_index)
        {
            const ant::entity home = colonies[colony_index];
            const sim::position& center = centers[colony_index];
            for (std::size_t index = 0; index < 80; ++index)
            {
                const float angle = angle_distribution(random);
                const float radius = radius_distribution(random);
                const ant::entity entity = cs.create();
                cs.attach<sim::position>(entity, center.vec.x + std::cos(angle) * radius, center.vec.y + std::sin(angle) * radius);
                cs.attach<sim::velocity>(entity, std::cos(angle) * 52.0f, std::sin(angle) * 52.0f);
                cs.attach<sim::steering>(entity);
                cs.link<sim::affiliation, sim::colony, sim::colonist>(home, entity);
            }
        }
    },
                     changes);
    database.flush(std::span{&changes, 1U});
}

} // namespace antbox
