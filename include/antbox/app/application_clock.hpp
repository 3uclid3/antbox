#pragma once

#include <antbox/core/chrono.hpp>

namespace antbox {

struct application_clock
{
    using time_point = chrono::clock::time_point;

    time_point now{};
    float delta{};
};

} // namespace antbox
