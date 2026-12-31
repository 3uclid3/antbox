#pragma once

#include <ant/env_fwd.hpp>
#include <antbox/bench/selection/selection_queries.hpp>

namespace antbox {

struct camera;
struct graphics_context;

namespace bench {

struct selection;

struct follow_selection
{
    auto operator()(ant::env_of<selection, camera, const graphics_context> env,
                    selectable_ants ants,
                    selectable_colonies colonies) const -> void;
};

} // namespace bench
} // namespace antbox
