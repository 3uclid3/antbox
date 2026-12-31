#include <antbox/bench/selection/follow_selection.hpp>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/sim/motion/position.hpp>

namespace antbox::bench {

auto follow_selection::operator()(ant::env_of<selection, camera, const graphics_context> env,
                                  ant::query_of<const sim::position> positions) const -> void
{
    auto& state = env.get<selection>();
    if (!state.following || !state.selected)
    {
        return;
    }

    const auto target = positions.row(*state.selected);
    if (!target)
    {
        state.select(std::nullopt);
        return;
    }

    auto& cam = env.get<camera>();
    cam.target = target->get<sim::position>().vec;
    // Stop residual pan and finish any eased zoom around the tracked point.
    cam.pan_velocity = {};
    cam.zoom_anchor = env.get<graphics_context>().viewport_size * 0.5F;
}

} // namespace antbox::bench
