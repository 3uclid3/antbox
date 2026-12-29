#include <antbox/sim/ant/steer_home.hpp>
#include <doctest/doctest.h>

#include <ant/query.hpp>
#include <ant/schema.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>

#include "../../system_fixture.hpp"

namespace antbox::sim { namespace {

struct fixture : system_fixture
{
    fixture();
    auto assign(ant::entity home) -> void;

    ant::entity worker = create_entity(position(90.0f, 0.0f), steering{});
};

fixture::fixture()
    : system_fixture(ant::schema::builder{}.define<position>().define<steering>().define<affiliation>().define<territory>().build())
{}

auto fixture::assign(ant::entity home) -> void
{
    ant::change_accumulator changes{db.schema()};
    db.execute([&](ant::changeset_of<ant::link<affiliation>> cs) {
        cs.link<affiliation, colony, colonist>(home, worker);
    },
               changes);
    db.flush(std::span{&changes, 1});
}

TEST_CASE_FIXTURE(fixture, "steer_home: adds an inward influence near the colony edge")
{
    assign(create_entity(position(0.0f, 0.0f), territory(100.0f)));
    db.execute(steer_home{});

    const steering* result = db.inspect().get<steering>(worker);
    REQUIRE_NE(result, nullptr);
    CHECK_LT(result->x, 0.0f);
    CHECK_EQ(result->y, doctest::Approx(0.0f));
}

TEST_CASE_FIXTURE(fixture, "steer_home: follows the new colony after reassignment")
{
    const auto origin = create_entity(position(0.0f, 0.0f), territory(100.0f));
    assign(origin);
    const auto destination = create_entity(position(180.0f, 0.0f), territory(100.0f));
    ant::change_accumulator changes{db.schema()};
    db.execute([&](ant::changeset_of<ant::unlink<affiliation>, ant::link<affiliation>> cs) {
        cs.unlink<affiliation, colony, colonist>(origin, worker);
        cs.link<affiliation, colony, colonist>(destination, worker);
    },
               changes);
    db.flush(std::span{&changes, 1});
    db.execute(steer_home{});

    const steering* result = db.inspect().get<steering>(worker);
    REQUIRE_NE(result, nullptr);
    CHECK_GT(result->x, 0.0f);
    CHECK_EQ(result->y, doctest::Approx(0.0f));
}

}} // namespace antbox::sim
