#include "../../../../src/bench/inspector.hpp"
#include <doctest/doctest.h>

#include <string_view>
#include <vector>

#include <ant/batch.hpp>
#include <ant/database.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>

#include "../../../../src/bootstrap_simulation.hpp"
#include "../../../../src/create_schema.hpp"

namespace antbox::bench { namespace {

using names = std::vector<std::string_view>;

auto components_of(const component_catalog& catalog, const ant::database& db, ant::entity entity) -> names
{
    names result;
    catalog.visit(db.inspect(), entity, [&](std::string_view name) { result.push_back(name); });
    return result;
}

TEST_CASE("inspector: ants and colonies list their own components without relationship storage")
{
    component_catalog catalog;
    ant::database db{create_schema(catalog)};
    bootstrap_simulation(db, 1.0F / 60.0F);

    db.execute([&](ant::query_of<const sim::steering> ants, ant::query_of<const sim::territory> colonies) {
        REQUIRE(ants.begin() != ants.end());
        REQUIRE(colonies.begin() != colonies.end());
        CHECK_EQ(components_of(catalog, db, (*ants.begin()).entity()), names{"position", "steering", "velocity"});
        CHECK_EQ(components_of(catalog, db, (*colonies.begin()).entity()), names{"color", "position", "territory"});
    });
}

TEST_CASE("inspector: reflected names track changes after registration")
{
    struct temperature
    { float value; };
    component_catalog catalog;
    ant::schema::builder builder;
    catalog.define<sim::position>(builder);
    catalog.define<temperature>(builder);
    ant::database db{builder.build()};
    ant::batch changes{db.schema()};
    const auto entity = db.execute([](ant::changeset_of<ant::create, ant::attach<sim::position>> cs) {
        const auto e = cs.create();
        cs.attach<sim::position>(e);
        return e;
    },
                                   changes);
    db.flush(std::span{&changes, 1});
    CHECK_EQ(components_of(catalog, db, entity), names{"position"});

    db.execute([entity](ant::changeset_of<ant::detach<sim::position>, ant::attach<temperature>> cs) {
        cs.detach<sim::position>(entity);
        cs.attach<temperature>(entity, 24.0F);
    },
               changes);
    db.flush(std::span{&changes, 1});
    CHECK_EQ(components_of(catalog, db, entity), names{"temperature"});
}

}} // namespace antbox::bench
