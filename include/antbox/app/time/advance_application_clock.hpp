#pragma once

#include <ant/env_fwd.hpp>

namespace antbox {

struct application_clock;

struct advance_application_clock
{
    auto operator()(ant::env_of<application_clock> env) const -> void;
};

} // namespace antbox
