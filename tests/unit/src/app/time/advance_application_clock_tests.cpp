#include <antbox/app/time/advance_application_clock.hpp>
#include <doctest/doctest.h>

#include <chrono>

#include <ant/schema.hpp>
#include <antbox/app/time/application_clock.hpp>

#include "../../system_fixture.hpp"

namespace antbox { namespace {

TEST_CASE("advance_application_clock: the first and subsequent frames use the stored timestamp")
{
    system_fixture world{ant::schema::builder{}.define<application_clock>().build()};
    const auto start = chrono::clock::now() - std::chrono::milliseconds{125};
    world.set_env(application_clock{.now = start});

    world.db.execute(advance_application_clock{});
    const auto& clock = world.get_env<application_clock>();
    CHECK(clock.elapsed >= std::chrono::milliseconds{125});
    CHECK(clock.elapsed == clock.now - start);
    CHECK_EQ(clock.delta, std::chrono::duration<float>(clock.elapsed).count());

    const auto previous = clock.now;
    world.db.execute(advance_application_clock{});
    CHECK(clock.elapsed == clock.now - previous);
    CHECK_EQ(clock.delta, std::chrono::duration<float>(clock.elapsed).count());
}

}} // namespace antbox
