#include <antbox/bench/selection/marker.hpp>

#include <ant/query.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/sim/markers.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>

namespace antbox::bench {

auto find_marker(ant::entity entity, selectable_ants& ants, selectable_colonies& colonies) -> std::optional<marker>
{
    if (auto row = ants.row(entity))
    {
        return marker{row->get<sim::position>().vec, ant_marker_radius};
    }
    if (auto row = colonies.row(entity))
    {
        return marker{row->get<sim::position>().vec, colony_marker_radius};
    }
    return std::nullopt;
}

} // namespace antbox::bench
