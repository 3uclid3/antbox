#pragma once

#include <ant/rel.hpp>

namespace antbox::sim {

struct colony;
struct colonist;

struct affiliation : ant::rel<ant::one<colony>, ant::many<colonist>>
{};

} // namespace antbox::sim
