#pragma once

#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>

namespace antbox {

struct application_clock;
struct graphics_context;

namespace bench {

struct ripple;

struct draw_ripples
{
    auto operator()(ant::env_of<graphics_context, const application_clock>, ant::query_of<const ripple> ripples) const -> void;
};

} // namespace bench
} // namespace antbox
