#include <antbox/app/input/input.hpp>
#include <doctest/doctest.h>

namespace antbox { namespace {

TEST_CASE("input: mouse capture preserves cursor position and keyboard input")
{
    input in{};
    in.mouse.position = {42, 17};
    in.mouse.delta = {3, -2};
    in.mouse.wheel = 1;
    in.mouse.left.pressed = true;
    in.mouse.middle.down = true;
    in.keyboard.escape.pressed = true;

    in.apply_capture(true, false);

    CHECK_EQ(in.mouse.position.x, 42);
    CHECK_EQ(in.mouse.position.y, 17);
    CHECK_EQ(in.mouse.delta.x, 0);
    CHECK_EQ(in.mouse.delta.y, 0);
    CHECK_EQ(in.mouse.wheel, 0);
    CHECK_FALSE(in.mouse.left.pressed);
    CHECK_FALSE(in.mouse.middle.down);
    CHECK(in.keyboard.escape.pressed);
}

TEST_CASE("input: keyboard capture clears keys and preserves mouse input")
{
    input in{};
    in.keyboard.escape.pressed = true;
    in.keyboard.space.pressed = true;
    in.keyboard.period.pressed = true;
    in.keyboard.arrow_left.down = true;
    in.mouse.left.released = true;

    in.apply_capture(false, true);

    CHECK_FALSE(in.keyboard.escape.pressed);
    CHECK_FALSE(in.keyboard.space.pressed);
    CHECK_FALSE(in.keyboard.period.pressed);
    CHECK_FALSE(in.keyboard.arrow_left.down);
    CHECK(in.mouse.left.released);
}

}} // namespace antbox
