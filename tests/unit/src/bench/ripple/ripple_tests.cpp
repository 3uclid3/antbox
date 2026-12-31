#include <antbox/bench/ripple/expire_ripples.hpp>
#include <antbox/bench/ripple/ripple.hpp>
#include <antbox/bench/ripple/spawn_ripple.hpp>
#include <doctest/doctest.h>

#include <chrono>
#include <vector>

#include <ant/batch.hpp>
#include <ant/query.hpp>
#include <ant/schema.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/bench/playback/playback.hpp>
#include <antbox/setup/bootstrap_simulation.hpp>
#include <antbox/setup/configure_lifecycle.hpp>
#include <antbox/setup/create_schema.hpp>
#include <antbox/sim/spatial_index.hpp>

#include "../../system_fixture.hpp"

namespace antbox::bench { namespace {

using namespace std::chrono_literals;
using time_point = chrono::clock::time_point;

struct fixture : system_fixture
{
    fixture();
    auto tick_at(time_point now) -> std::vector<ant::entity>;
};

fixture::fixture() : system_fixture(create_schema())
{
    configure_lifecycle(db);
    bootstrap_simulation(db, 1.0F / 60.0F);
    get_env<playback>().toggle();
}

auto fixture::tick_at(time_point now) -> std::vector<ant::entity>
{
    get_env<application_clock>().now = now;
    ant::batch changes{db.schema()};
    db.execute(expire_ripples{}, changes);
    db.execute(spawn_ripple{}, changes);
    db.flush(std::span{&changes, 1});
    get_env<input>().mouse.left.pressed = false;
    return db.execute([](ant::query_of<const ripple> rows) {
        std::vector<ant::entity> result;
        for (auto row : rows)
        {
            result.push_back(row.entity());
        }
        return result;
    });
}

TEST_CASE_FIXTURE(fixture, "ripple: successive clicks expire independently while paused")
{
    auto& mouse = get_env<input>().mouse;
    const auto population = get_env<sim::spatial_index>().size();
    mouse.position = {402, 301};
    mouse.left.pressed = true;
    const auto start = time_point{} + 24h;
    const auto initial = tick_at(start);
    REQUIRE_EQ(initial.size(), 1);
    const auto first = initial.front();
    CHECK(db.inspect().get<ripple>(first)->start_time == start);

    mouse.position = {10, 20};
    mouse.left.pressed = true;
    const auto both = tick_at(start + 200ms);
    REQUIRE_EQ(both.size(), 2);
    const auto second = both.front() == first ? both.back() : both.front();
    const auto* original = db.inspect().get<ripple>(first);
    REQUIRE_NE(original, nullptr);
    CHECK_EQ(original->screen_position.x, 402.0F);
    CHECK_EQ(original->screen_position.y, 301.0F);
    CHECK(original->end_time == start + 400ms);
    CHECK(db.inspect().get<ripple>(second)->end_time == start + 600ms);
    CHECK_EQ(db.inspect().get<ripple>(second)->screen_position.x, 10.0F);
    CHECK_EQ(get_env<sim::spatial_index>().size(), population);

    CHECK_EQ(tick_at(start + 400ms), std::vector{second});
    CHECK_FALSE(db.inspect().contains(first));
    CHECK(tick_at(start + 2s).empty());
    CHECK_FALSE(db.inspect().contains(second));
}

TEST_CASE_FIXTURE(fixture, "ripple: a click on the expiry frame replaces the expired effect")
{
    const auto now = time_point{} + 10s;
    const auto expired = create_entity(ripple{.start_time = now - 400ms, .end_time = now});
    get_env<input>().mouse.left.pressed = true;

    const auto active = tick_at(now);
    REQUIRE_EQ(active.size(), 1);
    CHECK_FALSE(db.inspect().contains(expired));
    CHECK(db.inspect().get<ripple>(active.front())->start_time == now);
}

TEST_CASE("expire_ripples: expiry uses the frame timestamp without input or accumulated deltas")
{
    system_fixture world{ant::schema::builder{}.define<application_clock>().define<ripple>().build()};
    const auto start = time_point{} + 10s;
    const auto end = start + 2s;
    world.set_env(application_clock{.now = end - 1ms, .delta = 5.0F});
    const auto entity = world.create_entity(ripple{.start_time = start, .end_time = end});
    ant::batch changes{world.db.schema()};
    world.db.execute(expire_ripples{}, changes);
    world.db.flush(std::span{&changes, 1});
    CHECK(world.db.inspect().contains(entity));

    world.get_env<application_clock>() = {.now = end, .delta = 0.0F};
    world.db.execute(expire_ripples{}, changes);
    world.db.flush(std::span{&changes, 1});
    CHECK_FALSE(world.db.inspect().contains(entity));
}

TEST_CASE_FIXTURE(fixture, "ripple: captured clicks and held buttons do not spawn effects")
{
    auto& in = get_env<input>();
    in.mouse.left.pressed = true;
    in.apply_capture(true, false);
    CHECK(tick_at(time_point{}).empty());
    in.mouse.left.down = true;
    CHECK(tick_at(time_point{}).empty());
}

}} // namespace antbox::bench
