#include <antbox/setup/configure_schedules.hpp>

#include <ant/scheduler.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/app/input/poll_input.hpp>
#include <antbox/app/time/advance_application_clock.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/app/window/poll_window.hpp>
#include <antbox/bench/inspector/draw_inspector.hpp>
#include <antbox/bench/playback/draw_playback.hpp>
#include <antbox/bench/playback/playback.hpp>
#include <antbox/bench/playback/update_playback.hpp>
#include <antbox/bench/ripple/draw_ripples.hpp>
#include <antbox/bench/ripple/expire_ripples.hpp>
#include <antbox/bench/ripple/ripple.hpp>
#include <antbox/bench/ripple/spawn_ripple.hpp>
#include <antbox/bench/selection/draw_selection.hpp>
#include <antbox/bench/selection/follow_selection.hpp>
#include <antbox/bench/selection/select_entity.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/camera/update_camera.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/render/pipeline/begin_render.hpp>
#include <antbox/render/pipeline/begin_render_rlimgui.hpp>
#include <antbox/render/pipeline/begin_render_world.hpp>
#include <antbox/render/pipeline/end_render.hpp>
#include <antbox/render/pipeline/end_render_rlimgui.hpp>
#include <antbox/render/pipeline/end_render_world.hpp>
#include <antbox/render/sim/draw_ants.hpp>
#include <antbox/render/sim/draw_colonies.hpp>
#include <antbox/sim/ant/steer_home.hpp>
#include <antbox/sim/ant/wander.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/move.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>
#include <antbox/sim/time/advance_clock.hpp>
#include <antbox/sim/time/clock.hpp>

namespace antbox {

namespace {

auto configure_application_schedule(ant::scheduler& scheduler) -> void
{
    auto clock = scheduler.stage<application_schedule::clock>();
    clock.add<advance_application_clock>();

    auto update = scheduler.stage<application_schedule::update>();

    auto window_system = update.add<poll_window>();
    auto input_system = update.add<poll_input>();

    update.add<bench::update_playback>().after(input_system);
    update.add<bench::expire_ripples>();
    update.add<bench::spawn_ripple>().after(input_system);
    auto picking = update.add<bench::select_entity>()
                       .after(window_system)
                       .after(input_system);
    update.add<update_camera>().after(picking);

    scheduler.compile<application_schedule>();
}

auto configure_simulation_schedule(ant::scheduler& scheduler) -> void
{
    auto clock = scheduler.stage<simulation_schedule::clock>();
    clock.add<sim::advance_clock>();

    auto update = scheduler.stage<simulation_schedule::update>();
    auto wander_system = update.add<sim::wander>();
    auto home_system = update.add<sim::steer_home>();
    auto move_system = update.add<sim::move>();

    move_system.after(wander_system)
        .after(home_system);

    scheduler.compile<simulation_schedule>();
}

auto configure_rendering_schedule(ant::scheduler& scheduler, bench::draw_inspector inspector) -> void
{
    // pre_render stage
    auto pre_render = scheduler.stage<rendering_schedule::pre_render>();
    pre_render.add<begin_render>();

    // pre_render_world stage
    auto pre_render_world = scheduler.stage<rendering_schedule::pre_render_world>();
    // Track the position after all simulation ticks, including a paused step.
    auto follow = pre_render_world.add<bench::follow_selection>();
    pre_render_world.add<begin_render_world>().after(follow);

    // render_world stage
    auto render_world = scheduler.stage<rendering_schedule::render_world>();
    auto colonies = render_world.add<draw_colonies>();
    auto ants = render_world.add<draw_ants>();
    render_world.add<bench::draw_selection>().after(colonies).after(ants);

    // post_render_world stage
    auto post_render_world = scheduler.stage<rendering_schedule::post_render_world>();
    auto end_world = post_render_world.add<end_render_world>();
    post_render_world.add<bench::draw_ripples>().after(end_world);

    // pre_render_imgui stage
    auto pre_render_imgui = scheduler.stage<rendering_schedule::pre_render_imgui>();
    pre_render_imgui.add<begin_render_rlimgui>();

    // render_imgui stage
    auto render_imgui = scheduler.stage<rendering_schedule::render_imgui>();
    render_imgui.add<bench::draw_playback>();
    render_imgui.add(inspector);

    // post_render_imgui stage
    auto post_render_imgui = scheduler.stage<rendering_schedule::post_render_imgui>();
    post_render_imgui.add<end_render_rlimgui>();

    // post_render stage
    auto post_render = scheduler.stage<rendering_schedule::post_render>();
    post_render.add<end_render>();

    scheduler.compile<rendering_schedule>();
}

} // namespace

auto configure_schedules(ant::scheduler& scheduler, bench::draw_inspector inspector) -> void
{
    configure_application_schedule(scheduler);
    configure_simulation_schedule(scheduler);
    configure_rendering_schedule(scheduler, inspector);
}

} // namespace antbox
