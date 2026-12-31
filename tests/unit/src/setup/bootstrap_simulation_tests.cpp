#include <doctest/doctest.h>

#include <ant/database.hpp>
#include <ant/query.hpp>
#include <ant/schema.hpp>
#include <antbox/setup/bootstrap_simulation.hpp>
#include <antbox/setup/configure_lifecycle.hpp>
#include <antbox/setup/create_schema.hpp>
#include <antbox/sim/ant/affiliation.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/steering.hpp>

namespace antbox { namespace {
TEST_CASE("bootstrap_simulation: each colony starts with 80 ants linked back to it")
{
    ant::database db{create_schema()};
    configure_lifecycle(db);
    bootstrap_simulation(db, 1.0f / 60.0f);

    using home = ant::join<sim::affiliation, sim::colony, const sim::territory>;
    using colonists = ant::join<sim::affiliation, sim::colonist, const sim::steering, home>;
    db.execute([](ant::query_of<const sim::territory, colonists> colonies) {
        int count = 0;
        for (auto colony : colonies)
        {
            ++count;
            int population = 0;
            for (auto worker : colony.join<sim::affiliation, sim::colonist>())
            {
                ++population;
                auto parent = worker.join<sim::affiliation, sim::colony>();
                CHECK_EQ(parent.entity(), colony.entity());
            }
            CHECK_EQ(population, 80);
        }
        CHECK_EQ(count, 3);
    });
}

}} // namespace antbox
