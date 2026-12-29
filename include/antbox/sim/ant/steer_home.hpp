#pragma once

#include <ant/query_fwd.hpp>
#include <antbox/sim/ant/affiliation.hpp>

namespace antbox::sim {

struct territory;
struct position;
struct steering;

struct steer_home
{
    using query_signature = ant::query_signature<const position, steering, ant::join<affiliation, colony, const position, const territory>>;

    auto operator()(ant::query<query_signature> ants) const -> void;
};

} // namespace antbox::sim
