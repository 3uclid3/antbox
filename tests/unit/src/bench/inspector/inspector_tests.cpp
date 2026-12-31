#include <antbox/bench/inspector/field_inspector.hpp>
#include <doctest/doctest.h>

#include <string_view>
#include <vector>

#include <ant/batch.hpp>
#include <ant/database.hpp>
#include <ant/reflection/registry.hpp>
#include <ant/reflection/schema_extension.hpp>
#include <antbox/setup/bootstrap_simulation.hpp>
#include <antbox/setup/configure_lifecycle.hpp>
#include <antbox/setup/create_schema.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>

namespace antbox::bench { namespace {

using ant::reflection::const_value_ref;
using names = std::vector<std::string_view>;

auto components_of(const ant::reflection::registry& types, const ant::database& db, ant::entity entity) -> names
{
    names result;
    types.visit_components(db.inspect(), entity, [&](const_value_ref component) {
        result.push_back(component_label(component.type()));
    });
    return result;
}

TEST_CASE("inspector: ants and colonies list their own components without relationship storage")
{
    ant::reflection::registry types;
    ant::database db{create_schema(types)};
    configure_lifecycle(db);
    bootstrap_simulation(db, 1.0F / 60.0F);

    db.execute([&](ant::query_of<const sim::steering> ants, ant::query_of<const sim::territory> colonies) {
        REQUIRE(ants.begin() != ants.end());
        REQUIRE(colonies.begin() != colonies.end());
        CHECK_EQ(components_of(types, db, (*ants.begin()).entity()), names{"position", "steering", "velocity"});
        CHECK_EQ(components_of(types, db, (*colonies.begin()).entity()), names{"color", "position", "territory"});
    });
}

TEST_CASE("inspector: reflected names track changes after registration")
{
    struct temperature
    { float value; };
    ant::reflection::registry types;
    ant::database db{ant::schema::configure().extend<ant::reflection::schema_extension>(types).define<sim::position>().define<temperature>().build()};
    ant::batch changes{db.schema()};
    const auto entity = db.execute([](ant::changeset_of<ant::create, ant::attach<sim::position>> cs) {
        const auto e = cs.create();
        cs.attach<sim::position>(e);
        return e;
    },
                                   changes);
    db.flush(std::span{&changes, 1});
    CHECK_EQ(components_of(types, db, entity), names{"position"});

    db.execute([entity](ant::changeset_of<ant::detach<sim::position>, ant::attach<temperature>> cs) {
        cs.detach<sim::position>(entity);
        cs.attach<temperature>(entity, 24.0F);
    },
               changes);
    db.flush(std::span{&changes, 1});
    CHECK_EQ(components_of(types, db, entity), names{"temperature"});
    types.visit_components(db.inspect(), entity, [](const_value_ref component) {
        const auto fields = field_inspector{}.inspect(component);
        REQUIRE_EQ(fields.size(), 1);
        CHECK_EQ(fields.front().name, "value");
        CHECK_EQ(fields.front().value, "24");
    });
}

}} // namespace antbox::bench
