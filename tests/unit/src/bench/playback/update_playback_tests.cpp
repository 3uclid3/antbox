#include <antbox/bench/playback/update_playback.hpp>
#include <doctest/doctest.h>

#include <ant/detail/store/env_registry.hpp>
#include <ant/env.hpp>
#include <ant/schema.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/bench/playback/playback.hpp>

namespace antbox::bench { namespace {

struct fixture
{
    const ant::schema schema = ant::schema::configure().define<input>().define<playback>().build();
    ant::detail::env_registry registry{schema};
    input& in = registry.set<input>();
    playback& controls = registry.set<playback>();

    auto update() -> void;
};

auto fixture::update() -> void
{
    update_playback{}(ant::env_of<const input, playback>{registry});
}

TEST_CASE_FIXTURE(fixture, "update_playback: Space toggles once per press and preserves speed")
{
    controls.set_speed(playback_speed::half);

    in.keyboard.space = {.down = true, .pressed = true};
    update();
    CHECK(controls.paused());

    in.keyboard.space = {.down = true};
    update();
    CHECK(controls.paused());

    in.keyboard.space = {.released = true};
    update();
    CHECK(controls.paused());

    in.keyboard.space = {.down = true, .pressed = true};
    update();
    CHECK_FALSE(controls.paused());
    CHECK_EQ(controls.speed(), playback_speed::half);
}

TEST_CASE_FIXTURE(fixture, "update_playback: period advances one tick per press while staying paused")
{
    controls.toggle();
    in.keyboard.period = {.down = true, .pressed = true};
    update();
    CHECK(controls.consume_step());
    CHECK(controls.paused());

    in.keyboard.period = {.down = true};
    update();
    CHECK_FALSE(controls.consume_step());

    in.keyboard.period = {.released = true};
    update();
    CHECK_FALSE(controls.consume_step());

    in.keyboard.period = {.down = true, .pressed = true};
    update();
    CHECK(controls.consume_step());
    CHECK(controls.paused());
}

TEST_CASE_FIXTURE(fixture, "update_playback: period has no effect while running")
{
    in.keyboard.period.pressed = true;
    update();
    CHECK_FALSE(controls.paused());
    CHECK_FALSE(controls.consume_step());
}

}} // namespace antbox::bench
