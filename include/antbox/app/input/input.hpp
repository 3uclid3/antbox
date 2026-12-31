#pragma once

#include <antbox/core/vec2.hpp>

namespace antbox {

struct input
{
    struct trigger
    {
        bool down{};     // Held: continuous movement
        bool pressed{};  // Became down this frame: toggles/actions
        bool released{}; // Became up this frame
    };

    struct
    {
        vec2 position{}; // Always populated
        vec2 delta{};    // Zero when captured
        float wheel{};   // Zero when captured
        trigger left{};
        trigger middle{}; // Cleared when captured
    } mouse;

    struct
    {
        trigger escape{};
        trigger f{};
        trigger space{};
        trigger period{};
        trigger arrow_left{};
        trigger arrow_right{};
        trigger arrow_up{};
        trigger arrow_down{};
    } keyboard;

    auto apply_capture(bool mouse_captured, bool keyboard_captured) -> void;
    [[nodiscard]] auto arrow_direction() const -> vec2;
    [[nodiscard]] auto middle_drag() const -> vec2;
};

} // namespace antbox
