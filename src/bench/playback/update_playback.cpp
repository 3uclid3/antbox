#include <antbox/bench/playback/update_playback.hpp>

#include <ant/env.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/bench/playback/playback.hpp>

namespace antbox::bench {

auto update_playback::operator()(ant::env_of<const input, playback> env) const -> void
{
    const auto& keyboard = env.get<input>().keyboard;
    auto& controls = env.get<playback>();
    if (keyboard.space.pressed)
    {
        controls.toggle();
    }
    else if (keyboard.period.pressed && controls.paused())
    {
        controls.step();
    }
}

} // namespace antbox::bench
