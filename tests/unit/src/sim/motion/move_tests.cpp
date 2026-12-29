#include <antbox/sim/motion/move.hpp>
#include <doctest/doctest.h>

#include <ant/schema.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>
#include <antbox/sim/time/clock.hpp>

#include "../../../../../src/bootstrap_simulation.hpp"
#include "../../system_fixture.hpp"

namespace antbox::sim { namespace {

struct fixture : system_fixture
{
    fixture();
    auto check_membership(ant::entity entity) -> void;
};

fixture::fixture()
    : system_fixture(ant::schema::builder{}.define<clock>().define<position>().define<velocity>().define<steering>().define<spatial_index>().build())
{
    register_spatial_callbacks(db);
    set_env(clock{.delta = 0.5F}, spatial_index{});
}

auto fixture::check_membership(ant::entity entity) -> void
{
    const auto* pos = db.inspect().get<position>(entity);
    REQUIRE_NE(pos, nullptr);
    const auto cell = spatial_index::coordinate_at(pos->vec);
    const auto& index = get_env<spatial_index>();
    int matches = 0;
    index.visit_candidates({cell, {cell.x + 1, cell.y + 1}}, [&](ant::entity candidate) {
        if (candidate == entity)
            ++matches;
    });
    CHECK_EQ(matches, 1);
}

TEST_CASE_FIXTURE(fixture, "move: applies steering and advances position")
{
    const ant::entity entity = create_entity<position, velocity, steering>(position(0.0f, 0.0f), velocity(10.0f, 0.0f), steering(0.0f, 10.0f));

    db.execute(move{});

    const position* pos = db.inspect().get<position>(entity);
    REQUIRE_NE(pos, nullptr);

    CHECK_GT(pos->vec.x, 0.0f);
    CHECK_GT(pos->vec.y, 0.0f);
    check_membership(entity);
}

TEST_CASE_FIXTURE(fixture, "move: the index follows successive ticks within and across cells")
{
    const auto entity = create_entity(position(-16.0F, 0.0F), velocity(16.0F, 0.0F), steering{});
    for (int tick = 1; tick <= 10; ++tick)
    {
        CAPTURE(tick);
        db.execute(move{});
        const auto* pos = db.inspect().get<position>(entity);
        REQUIRE_NE(pos, nullptr);
        CHECK_EQ(pos->vec.x, -16.0F + 8.0F * tick);
        check_membership(entity);

        int total = 0;
        get_env<spatial_index>().visit_candidates({{-1, 0}, {3, 1}}, [&](ant::entity) { ++total; });
        CHECK_EQ(total, 1);
    }
}

TEST_CASE_FIXTURE(fixture, "move: two entities leave the same cell for different chunks in one tick")
{
    const auto left = create_entity(position(1.0F, 0.0F), velocity(-4.0F, 0.0F), steering{});
    const auto right = create_entity(position(31.0F, 0.0F), velocity(1024.0F, 0.0F), steering{});

    db.execute(move{});

    check_membership(left);
    check_membership(right);
    const auto& index = get_env<spatial_index>();
    CHECK_EQ(index.size(), 2);
    CHECK_EQ(index.chunk_count(), 2);
    index.visit_candidates({{0, 0}, {1, 1}}, [](ant::entity) { FAIL("The starting cell should be empty"); });
}

}} // namespace antbox::sim
