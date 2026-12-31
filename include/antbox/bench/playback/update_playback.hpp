#pragma once

#include <ant/env_fwd.hpp>

namespace antbox {

struct input;

namespace bench {

class playback;

struct update_playback
{
    auto operator()(ant::env_of<const input, playback> env) const -> void;
};

} // namespace bench
} // namespace antbox
