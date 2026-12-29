#pragma once

#include <ant/changeset_fwd.hpp>
#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>
#include <antbox/core/chrono.hpp>
#include <antbox/core/vec2.hpp>

namespace antbox {

struct application_clock;
struct graphics_context;
struct input;

namespace bench {

struct ripple
{
    vec2 screen_position{};
    chrono::clock::time_point start_time{};
    chrono::clock::time_point end_time{};
};

struct update_ripples
{
    using changeset_signature = ant::changeset_signature<ant::create, ant::attach<ripple>, ant::destroy>;

    auto operator()(ant::env_of<const input, const application_clock> env, ant::query_of<const ripple> ripples, ant::changeset<changeset_signature> changes) const -> void;
};

struct draw_ripples
{
    auto operator()(ant::env_of<graphics_context, const application_clock>, ant::query_of<const ripple> ripples) const -> void;
};

} // namespace bench
} // namespace antbox
