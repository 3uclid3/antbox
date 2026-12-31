#pragma once

#include <antbox/core/chrono.hpp>

namespace antbox {

struct application_clock
{
    using time_point = chrono::clock::time_point;
    using duration = chrono::clock::duration;

    time_point now{chrono::clock::now()};
    duration elapsed{};
    float delta{};
};

} // namespace antbox
