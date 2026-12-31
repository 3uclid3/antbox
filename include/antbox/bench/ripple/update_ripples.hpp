#pragma once

#include <ant/changeset_fwd.hpp>
#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>

namespace antbox {

struct application_clock;
struct input;

namespace bench {

struct ripple;

struct update_ripples
{
    using changeset_signature = ant::changeset_signature<ant::create, ant::attach<ripple>, ant::destroy>;

    auto operator()(ant::env_of<const input, const application_clock> env, ant::query_of<const ripple> ripples, ant::changeset<changeset_signature> changes) const -> void;
};

} // namespace bench
} // namespace antbox
