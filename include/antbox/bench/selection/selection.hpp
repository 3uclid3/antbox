#pragma once

#include <optional>

#include <ant/entity.hpp>

namespace antbox::bench {

struct selection
{
    std::optional<ant::entity> selected;
    bool following{};

    auto select(std::optional<ant::entity> entity) -> void;
    auto toggle_follow() -> void;
};

inline auto selection::select(std::optional<ant::entity> entity) -> void
{
    if (selected != entity)
    {
        selected = entity;
        following = false;
    }
}

inline auto selection::toggle_follow() -> void
{
    following = selected && !following;
}

} // namespace antbox::bench
