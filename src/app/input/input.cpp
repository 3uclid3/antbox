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

} // namespace antbox
