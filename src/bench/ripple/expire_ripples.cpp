#include <antbox/bench/ripple/expire_ripples.hpp>

#include <ant/changeset.hpp>
#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/bench/ripple/ripple.hpp>

namespace antbox::bench {

auto expire_ripples::operator()(ant::env_of<const application_clock> env, ant::query_of<const ripple> ripples, ant::changeset_of<ant::destroy> changes) const -> void
{
    const auto now = env.get<application_clock>().now;
    for (auto row : ripples)
    {
        if (now >= row.get<ripple>().end_time)
        {
            changes.destroy(row.entity());
        }
    }
}

} // namespace antbox::bench
