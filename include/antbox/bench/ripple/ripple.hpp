#pragma once

#include <antbox/core/chrono.hpp>
#include <antbox/core/vec2.hpp>

namespace antbox::bench {

struct ripple
{
    vec2 screen_position{};
    chrono::clock::time_point start_time{};
    chrono::clock::time_point end_time{};
};

} // namespace antbox::bench
