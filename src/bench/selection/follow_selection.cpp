#include <antbox/bench/selection/follow_selection.hpp>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/bench/selection/marker.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>

namespace antbox::bench {

auto follow_selection::operator()(ant::env_of<selection, camera, const graphics_context> env,
                                  selectable_ants ants,
                                  selectable_colonies colonies) const -> void
{
    auto& state = env.get<selection>();
    if (!state.following || !state.selected)
    {
        return;
    }

    const auto target = find_marker(*state.selected, ants, colonies);
    if (!target)
    {
        state.select(std::nullopt);
        return;
    }

    auto& cam = env.get<camera>();
    cam.target = target->center;
    // Stop residual pan and finish any eased zoom around the tracked point.
    cam.pan_velocity = {};
    cam.zoom_anchor = env.get<graphics_context>().viewport_size * 0.5F;
}

} // namespace antbox::bench
