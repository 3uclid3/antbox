#pragma once

#include <ant/env_fwd.hpp>
#include <ant/inspector.hpp>
#include <antbox/bench/inspector/field_inspector.hpp>

namespace ant::reflection { class registry; }

namespace antbox::bench {

struct selection;

struct draw_inspector
{
    ant::inspector inspector;
    const ant::reflection::registry& types;
    field_inspector formatter{};

    auto operator()(ant::env_of<const selection> env) const -> void;
};

} // namespace antbox::bench
