#pragma once

#include <ant/env_fwd.hpp>
#include <ant/query_fwd.hpp>

namespace antbox {

struct camera;
struct graphics_context;

namespace sim { struct position; }

namespace bench {

struct selection;

struct follow_selection
{
    auto operator()(ant::env_of<selection, camera, const graphics_context> env,
                    ant::query_of<const sim::position> positions) const -> void;
};

} // namespace bench
} // namespace antbox
