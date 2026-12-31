#pragma once

#include <optional>

#include <ant/entity.hpp>
#include <antbox/bench/selection/selection_queries.hpp>
#include <antbox/core/vec2.hpp>

namespace antbox::bench {

struct marker
{
    vec2 center;
    float radius;
};

[[nodiscard]] auto find_marker(ant::entity entity, selectable_ants& ants, selectable_colonies& colonies) -> std::optional<marker>;

} // namespace antbox::bench
