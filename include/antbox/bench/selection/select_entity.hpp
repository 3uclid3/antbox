#pragma once

#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>

namespace antbox {

struct camera;
struct graphics_context;
struct input;

namespace sim {

class spatial_index;
struct position;
struct territory;
struct velocity;

} // namespace sim

namespace bench {

struct selection;

struct select_entity
{
    using query_signature = ant::query_signature<const sim::position, const sim::territory*, const sim::velocity*>;

    auto operator()(ant::env_of<selection, const input, const camera, const graphics_context, const sim::spatial_index> env,
                    ant::query<query_signature> candidates) const -> void;
};

} // namespace bench
} // namespace antbox
