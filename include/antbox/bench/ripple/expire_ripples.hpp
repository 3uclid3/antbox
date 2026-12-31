#pragma once

#include <ant/changeset_fwd.hpp>
#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>

namespace antbox {

struct application_clock;

namespace bench {

struct ripple;

struct expire_ripples
{
    auto operator()(ant::env_of<const application_clock> env, ant::query_of<const ripple> ripples, ant::changeset_of<ant::destroy> changes) const -> void;
};

} // namespace bench
} // namespace antbox
