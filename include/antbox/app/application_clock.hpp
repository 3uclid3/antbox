#pragma once

#include <antbox/core/chrono.hpp>

namespace antbox {

struct application_clock
{
    chrono::clock::time_point now{};
    float delta{};
};

} // namespace antbox
