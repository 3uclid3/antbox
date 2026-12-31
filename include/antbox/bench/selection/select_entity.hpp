#pragma once

#include <ant/env_fwd.hpp>
#include <antbox/bench/selection/selection_queries.hpp>

namespace antbox {

struct camera;
struct graphics_context;
struct input;

namespace sim { class spatial_index; }

namespace bench {

struct selection;

struct select_entity
{
    auto operator()(ant::env_of<selection, const input, const camera, const graphics_context, const sim::spatial_index> env,
                    selectable_ants ants,
                    selectable_colonies colonies) const -> void;
};

} // namespace bench
} // namespace antbox
