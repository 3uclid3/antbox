#include <antbox/sim/motion/move.hpp>
#include <doctest/doctest.h>

#include <ant/schema.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/time/clock.hpp>

#include "../../system_fixture.hpp"

namespace antbox::sim { namespace {

struct fixture : system_fixture
{
    fixture()
        : system_fixture(ant::schema::builder{}.define<clock>().define<position>().define<velocity>().define<steering>().build())
    {
    }
};

TEST_CASE_FIXTURE(fixture, "move: applies steering and advances position")
{
    set_env<clock>(clock{.delta = 0.5F});

    const ant::entity entity = create_entity<position, velocity, steering>(position(0.0f, 0.0f), velocity(10.0f, 0.0f), steering(0.0f, 10.0f));

    db.execute(move{});

    const position* pos = db.inspect().get<position>(entity);
    REQUIRE_NE(pos, nullptr);

    CHECK_GT(pos->vec.x, 0.0f);
    CHECK_GT(pos->vec.y, 0.0f);
}

}} // namespace antbox::sim
