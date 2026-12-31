#include <antbox/app/input/input.hpp>

namespace antbox {

auto input::apply_capture(bool mouse_captured, bool keyboard_captured) -> void
{
    if (mouse_captured)
    {
        mouse = {.position = mouse.position};
    }
    if (keyboard_captured)
    {
        keyboard = {};
    }
}

auto input::arrow_direction() const -> vec2
{
    return {
        static_cast<float>(keyboard.arrow_right.down) - static_cast<float>(keyboard.arrow_left.down),
        static_cast<float>(keyboard.arrow_down.down) - static_cast<float>(keyboard.arrow_up.down),
    };
}

auto input::middle_drag() const -> vec2
{
    return mouse.middle.down ? mouse.delta : vec2{};
}

} // namespace antbox
