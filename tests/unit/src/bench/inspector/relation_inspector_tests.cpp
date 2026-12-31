#include <antbox/bench/inspector/relation_inspector.hpp>
#include <doctest/doctest.h>

#include <span>
#include <string_view>
#include <utility>

#include <ant/reflection/registry.hpp>
#include <ant/reflection/schema_extension.hpp>
#include <antbox/sim/ant/affiliation.hpp>
#include <antbox/sim/colony/territory.hpp>

#include "../../system_fixture.hpp"

namespace antbox::bench { namespace {

using sim::affiliation;
using sim::colonist;
using sim::colony;

TEST_CASE("relation inspector: navigation and population follow affiliation changes")
{
    ant::reflection::registry types;
    system_fixture world{ant::schema::configure().extend<ant::reflection::schema_extension>(types).define<affiliation>().define<sim::territory>().build()};
    const auto origin = world.create_entity(sim::territory{});
    const auto destination = world.create_entity(sim::territory{});
    ant::batch changes{world.db.schema()};
    const auto worker = world.db.execute([&](ant::changeset_of<ant::create, ant::link<affiliation>> cs) {
        const auto entity = cs.create();
        cs.link<affiliation, colony, colonist>(origin, entity);
        cs.link<affiliation, colony, colonist>(origin, cs.create());
        return entity;
    },
                                         changes);
    world.db.flush(std::span{&changes, 1});

    const relation_inspector inspector{types, world.db.inspect()};
    const auto check_population = [&](ant::entity home, std::string_view expected) {
        const auto rows = inspector.inspect(home);
        REQUIRE_EQ(rows.size(), 1);
        CHECK_EQ(rows.front().text, expected);
        CHECK_FALSE(rows.front().target.has_value());
    };
    check_population(origin, "Population  2");
    check_population(destination, "Population  0");
    const auto rows = inspector.inspect(worker);
    REQUIRE_EQ(rows.size(), 1);
    CHECK(rows.front().text.starts_with("Colony #"));
    CHECK(rows.front().target == origin);

    world.db.execute([&](ant::changeset_of<ant::unlink<affiliation>, ant::link<affiliation>> cs) {
        cs.unlink<affiliation, colony, colonist>(origin, worker);
        cs.link<affiliation, colony, colonist>(destination, worker);
    },
                     changes);
    world.db.flush(std::span{&changes, 1});
    check_population(origin, "Population  1");
    check_population(destination, "Population  1");
    const auto updated = inspector.inspect(worker);
    REQUIRE_EQ(updated.size(), 1);
    CHECK(updated.front().target == destination);

    SUBCASE("the last ant dies")
    {
        world.db.execute([&](ant::changeset_of<ant::destroy> cs) { cs.destroy(worker); }, changes);
        world.db.flush(std::span{&changes, 1});
        CHECK(inspector.inspect(worker).empty());
        check_population(destination, "Population  0");
    }
    SUBCASE("the colony disappears")
    {
        world.db.execute([&](ant::changeset_of<ant::destroy> cs) { cs.destroy(destination); }, changes);
        world.db.flush(std::span{&changes, 1});
        CHECK(inspector.inspect(destination).empty());
        CHECK(inspector.inspect(worker).empty());
    }
}

struct item;
struct owner;
struct ownership : ant::rel<ant::many<item>, ant::one<owner>>
{};

TEST_CASE("relation inspector: a typed override replaces affiliation and leaves other relations unchanged")
{
    ant::reflection::registry types;
    ant::database db{ant::schema::configure().extend<ant::reflection::schema_extension>(types).define<affiliation>().define<ownership>().build()};
    ant::batch changes{db.schema()};
    const auto [worker, home] = db.execute([](ant::changeset_of<ant::create, ant::link<affiliation, ownership>> cs) {
        const auto worker = cs.create();
        const auto home = cs.create();
        cs.link<affiliation, colony, colonist>(home, worker);
        cs.link<ownership, item, owner>(cs.create(), worker);
        return std::pair{worker, home};
    },
                                           changes);
    db.flush(std::span{&changes, 1});

    relation_inspector inspector{types, db.inspect()};
    inspector.override_with<affiliation>([](const ant::reflection::relation& relation, const ant::inspector& inspect, ant::entity entity) -> relation_inspector::relations {
        const auto colonies = relation.read(inspect, entity, ant::relation_end::second);
        if (colonies.empty())
        {
            return {};
        }
        return {{"Home", colonies.front()}};
    });

    const auto rows = inspector.inspect(worker);
    REQUIRE_EQ(rows.size(), 2);
    CHECK_EQ(rows[0].text, "Home");
    CHECK(rows[0].target == home);
    CHECK_EQ(rows[1].text, "ownership (item)  1");
    CHECK(inspector.inspect(home).empty());
}

TEST_CASE("relation inspector: reflected endpoint cardinality distinguishes one link from a collection of one")
{
    ant::reflection::registry types;
    ant::database db{ant::schema::configure().extend<ant::reflection::schema_extension>(types).define<ownership>().build()};
    ant::batch changes{db.schema()};
    const auto [object, holder] = db.execute([](ant::changeset_of<ant::create, ant::link<ownership>> cs) {
        const auto a = cs.create();
        const auto b = cs.create();
        cs.link<ownership, item, owner>(a, b);
        return std::pair{a, b};
    },
                                             changes);
    db.flush(std::span{&changes, 1});

    const relation_inspector inspector{types, db.inspect()};
    const auto links = inspector.inspect(object);
    REQUIRE_EQ(links.size(), 1);
    CHECK(links.front().target == holder);
    CHECK(links.front().text.starts_with("ownership (owner) #"));
    const auto counts = inspector.inspect(holder);
    REQUIRE_EQ(counts.size(), 1);
    CHECK_FALSE(counts.front().target.has_value());
    CHECK_EQ(counts.front().text, "ownership (item)  1");
}

}} // namespace antbox::bench
