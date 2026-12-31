#pragma once

#include <optional>

#include <ant/entity.hpp>

namespace antbox::bench {

struct selection
{
    std::optional<ant::entity> selected;
};

} // namespace antbox::bench
