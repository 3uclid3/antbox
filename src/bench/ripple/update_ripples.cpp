#include <antbox/bench/ripple/update_ripples.hpp>

#include <chrono>

#include <ant/changeset.hpp>
#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/bench/ripple/ripple.hpp>

namespace antbox::bench {

auto update_ripples::operator()(ant::env_of<const input, const application_clock> env, ant::query_of<const ripple> ripples, ant::changeset<changeset_signature> changes) const -> void
{
    const auto now = env.get<application_clock>().now;
    for (auto row : ripples)
    {
        if (now >= row.get<ripple>().end_time)
        {
            changes.destroy(row.entity());
        }
    }

    const auto& mouse = env.get<input>().mouse;
    if (mouse.left.pressed)
    {
        constexpr auto duration = std::chrono::milliseconds{400};
        changes.attach<ripple>(changes.create(), ripple{.screen_position = mouse.position, .start_time = now, .end_time = now + duration});
    }
}

} // namespace antbox::bench
