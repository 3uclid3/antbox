#include <antbox/bench/ripple/spawn_ripple.hpp>

#include <chrono>

#include <ant/changeset.hpp>
#include <ant/env.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/bench/ripple/ripple.hpp>

namespace antbox::bench {

auto spawn_ripple::operator()(ant::env_of<const input, const application_clock> env, ant::changeset_of<ant::create, ant::attach<ripple>> changes) const -> void
{
    const auto& mouse = env.get<input>().mouse;
    if (mouse.left.pressed)
    {
        constexpr auto duration = std::chrono::milliseconds{400};
        const auto now = env.get<application_clock>().now;
        changes.attach<ripple>(changes.create(), ripple{.screen_position = mouse.position, .start_time = now, .end_time = now + duration});
    }
}

} // namespace antbox::bench
