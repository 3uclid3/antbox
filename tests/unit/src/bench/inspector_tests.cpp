#include "../../../../src/bench/inspector.hpp"
#include <doctest/doctest.h>

#include <string>
#include <string_view>
#include <vector>

#include <ant/batch.hpp>
#include <ant/database.hpp>
#include <ant/reflection/schema_extension.hpp>
#include <antbox/core/vec2.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>

#include "../../../../src/bootstrap_simulation.hpp"
#include "../../../../src/create_schema.hpp"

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

TEST_CASE("inspector: nested fields use full paths and read current values")
{
    struct sample
    {
        sim::position location;
        bool active;
        int count;
        std::string label;
    };
    sample data{{1.25F, -2.5F}, true, -4, "worker"};
    const field_inspector formatter;
    const auto fields = formatter.inspect(const_value_ref{data});
    REQUIRE_EQ(fields.size(), 5);
    CHECK_EQ(fields[0].name, "location.vec.x");
    CHECK_EQ(fields[0].value, "1.25");
    CHECK_EQ(fields[1].name, "location.vec.y");
    CHECK_EQ(fields[1].value, "-2.5");
    CHECK_EQ(fields[2].value, "true");
    CHECK_EQ(fields[3].value, "-4");
    CHECK_EQ(fields[4].value, "worker");
    data.location.vec.x = 42;
    const auto updated = formatter.inspect(const_value_ref{data});
    CHECK_EQ(updated.front().value, "42");
}

TEST_CASE("inspector: velocity adds speed and color supplies a swatch")
{
    const field_inspector formatter;
    const sim::velocity velocity{3, 4};
    const auto fields = formatter.inspect(const_value_ref{velocity});
    REQUIRE_EQ(fields.size(), 3);
    CHECK_EQ(fields[2].name, "speed");
    CHECK_EQ(fields[2].value, "5");

    const color tint{1, 127, 240, 255};
    const auto rgba = formatter.inspect(const_value_ref{tint});
    REQUIRE_EQ(rgba.size(), 1);
    CHECK_EQ(rgba.front().value, "1, 127, 240, 255");
    REQUIRE(rgba.front().swatch.has_value());
    CHECK_EQ(rgba.front().swatch->g, 127);
}

TEST_CASE("inspector: a typed override also replaces nested fields")
{
    field_inspector formatter;
    formatter.override_with(+[](const vec2& value) -> field_inspector::fields {
        return {{"length", std::to_string(static_cast<int>(length(value)))}};
    });
    const sim::position position{3, 4};
    const auto fields = formatter.inspect(const_value_ref{position});
    REQUIRE_EQ(fields.size(), 1);
    CHECK_EQ(fields[0].name, "vec.length");
    CHECK_EQ(fields[0].value, "5");
}

TEST_CASE("inspector: opaque fields show their type without dereferencing pointers")
{
    struct sample
    { int* target; };
    const sample data{};
    const auto fields = field_inspector{}.inspect(const_value_ref{data});
    REQUIRE_EQ(fields.size(), 1);
    CHECK_EQ(fields.front().name, "target");
    CHECK(fields.front().value.contains("int"));
    CHECK(fields.front().value.contains("*"));
}

}} // namespace antbox::bench
