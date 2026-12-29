#include <antbox/app/poll_input.hpp>

#include <imgui.h>
#include <raylib.h>

#include <ant/env.hpp>
#include <antbox/app/input.hpp>

namespace antbox {

namespace {

auto update_mouse_button(input::trigger& trigger, MouseButton button) -> void
{
    trigger.down = IsMouseButtonDown(button);
    trigger.pressed = IsMouseButtonPressed(button);
    trigger.released = IsMouseButtonReleased(button);
}

auto update_keyboard_button(input::trigger& trigger, KeyboardKey key) -> void
{
    trigger.down = IsKeyDown(key);
    trigger.pressed = IsKeyPressed(key);
    trigger.released = IsKeyReleased(key);
}

} // namespace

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

auto poll_input::operator()(ant::env_of<input> env) const -> void
{
    input& in = env.get<input>();
    in.mouse.position = vec2_cast<vec2>(GetMousePosition());
    in.mouse.delta = vec2_cast<vec2>(GetMouseDelta());
    in.mouse.wheel = GetMouseWheelMove();
    update_mouse_button(in.mouse.left, MOUSE_BUTTON_LEFT);
    update_mouse_button(in.mouse.middle, MOUSE_BUTTON_MIDDLE);

    update_keyboard_button(in.keyboard.escape, KEY_ESCAPE);
    update_keyboard_button(in.keyboard.arrow_left, KEY_LEFT);
    update_keyboard_button(in.keyboard.arrow_right, KEY_RIGHT);
    update_keyboard_button(in.keyboard.arrow_up, KEY_UP);
    update_keyboard_button(in.keyboard.arrow_down, KEY_DOWN);

    const ImGuiIO& io = ImGui::GetIO();
    in.apply_capture(io.WantCaptureMouse, io.WantCaptureKeyboard);
}

} // namespace antbox
