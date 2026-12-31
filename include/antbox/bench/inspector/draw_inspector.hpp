#pragma once

#include <ant/env_fwd.hpp>
#include <ant/inspector.hpp>
#include <antbox/bench/inspector/field_inspector.hpp>
#include <antbox/bench/inspector/relation_inspector.hpp>
#include <antbox/bench/selection/selection_queries.hpp>

namespace ant::reflection { class registry; }

namespace antbox::bench {

struct selection;

struct draw_inspector
{
    ant::inspector inspector;
    const ant::reflection::registry& types;
    field_inspector fields{};
    relation_inspector relations{types, inspector};

    auto operator()(ant::env_of<selection> env, selectable_ants ants, selectable_colonies colonies) const -> void;
};

} // namespace antbox::bench
