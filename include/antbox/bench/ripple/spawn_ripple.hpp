#pragma once

#include <ant/changeset_fwd.hpp>
#include <ant/env_fwd.hpp>

namespace antbox {

struct application_clock;
struct input;

namespace bench {

struct ripple;

struct spawn_ripple
{
    auto operator()(ant::env_of<const input, const application_clock> env, ant::changeset_of<ant::create, ant::attach<ripple>> changes) const -> void;
};

} // namespace bench
} // namespace antbox
