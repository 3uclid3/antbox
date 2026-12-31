#include <antbox/bench/selection/draw_selection.hpp>
#include <antbox/bench/selection/follow_selection.hpp>
#include <antbox/bench/selection/select_entity.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <doctest/doctest.h>

#include <algorithm>
#include <random>

#include <ant/batch.hpp>
#include <ant/query.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/bench/playback/playback.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/camera/update_camera.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/render/sim/markers.hpp>
#include <antbox/setup/bootstrap_simulation.hpp>
#include <antbox/setup/configure_lifecycle.hpp>
#include <antbox/setup/create_schema.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/move.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>
#include <antbox/sim/time/clock.hpp>

#include "../../system_fixture.hpp"

namespace antbox::bench { namespace {

struct fixture : system_fixture
{
    fixture();
    auto colony(float x, float y) -> ant::entity;
    auto worker_at_origin() -> ant::entity;
    auto click(vec2 screen) -> std::optional<ant::entity>;
    auto frame(int ticks = 0) -> void;
    auto highlight() -> std::optional<draw_selection::ring>;
};

fixture::fixture() : system_fixture(create_schema())
{
    configure_lifecycle(db);
    set_env(selection{}, camera{}, input{}, graphics_context{.viewport_size = {800, 600}}, application_clock{.delta = 1.0F / 60.0F}, sim::spatial_index{}, playback{}, sim::clock{.delta = 1.0F});
}

auto fixture::colony(float x, float y) -> ant::entity
{
    return create_entity(sim::position{x, y}, sim::territory{180.0F});
}

auto fixture::worker_at_origin() -> ant::entity
{
    return create_entity(sim::position{0, 0}, sim::velocity{40, 0}, sim::steering{});
}

auto fixture::click(vec2 screen) -> std::optional<ant::entity>
{
    auto& mouse = get_env<input>().mouse;
    mouse.position = screen;
    mouse.left.pressed = true;
    db.execute(select_entity{});
    mouse.left.pressed = false;
    return get_env<selection>().selected;
}

auto fixture::frame(int ticks) -> void
{
    db.execute(select_entity{});
    db.execute(update_camera{});
    for (int i = 0; i < ticks; ++i)
    {
        db.execute(sim::move{});
    }
    db.execute(follow_selection{});
    get_env<input>() = {};
}

auto fixture::highlight() -> std::optional<draw_selection::ring>
{
    return db.execute([](ant::env_of<const selection, const camera> env, ant::query<draw_selection::query_signature> targets) {
        return draw_selection::resolve(env.get<selection>(), env.get<camera>().zoom, targets);
    });
}

TEST_CASE_FIXTURE(fixture, "selection: paused picking uses the displayed pan and zoom and ignores territory")
{
    get_env<playback>().toggle();
    auto& cam = get_env<camera>();
    cam.target = {-100, 70};
    cam.zoom = 2;
    const auto home = colony(-50, 45);
    CHECK(click({500, 250}) == home);
    CHECK(click({526, 250}) == home);
    CHECK_FALSE(click({527, 250}).has_value());
    CHECK_FALSE(highlight().has_value());
}

TEST_CASE_FIXTURE(fixture, "selection: six pixel tolerance includes the upper boundary cell and excludes square corners")
{
    get_env<camera>().zoom = 0.25F;
    const auto home = colony(32, 0);
    CHECK(click({402, 300}) == home);
    CHECK_FALSE(click({402, 301}).has_value());
    CHECK_FALSE(click({401, 300}).has_value());
}

TEST_CASE_FIXTURE(fixture, "selection: closest visible center wins with stable handle ties")
{
    create_entity(sim::position{0, 0});
    const auto right = colony(3, 0);
    const auto left = colony(-3, 0);
    CHECK(click({400, 300}) == std::min(left, right));
    CHECK(click({399, 300}) == left);
    CHECK(click({401, 300}) == right);
}

TEST_CASE_FIXTURE(fixture, "selection: picking and ring size do not require color or affiliation")
{
    const auto worker = create_entity(sim::position{10, 0}, sim::velocity{});
    const auto home = colony(80, 0);
    REQUIRE(click({416, 300}) == worker);
    const auto small = highlight();
    REQUIRE(small.has_value());
    CHECK_EQ(small->inner_radius, ant_marker_radius + 3.0F);
    CHECK_FALSE(click({417, 300}).has_value());

    REQUIRE(click({493, 300}) == home);
    const auto large = highlight();
    REQUIRE(large.has_value());
    CHECK_EQ(large->inner_radius, colony_marker_radius + 3.0F);
}

TEST_CASE_FIXTURE(fixture, "follow: an already selected entity needs only a position")
{
    const auto target = create_entity(sim::position{50, -10});
    auto& state = get_env<selection>();
    state.select(target);
    get_env<input>().keyboard.f.pressed = true;
    frame();
    CHECK(state.following);
    CHECK_EQ(get_env<camera>().target.x, 50);
    CHECK_EQ(get_env<camera>().target.y, -10);
}

TEST_CASE_FIXTURE(fixture, "selection: captured clicks and Escape preserve selection until an uncaptured press")
{
    const auto home = colony(0, 0);
    REQUIRE(click({400, 300}) == home);
    auto& in = get_env<input>();
    in.mouse.position = {0, 0};
    in.mouse.left.pressed = true;
    in.apply_capture(true, false);
    db.execute(select_entity{});
    CHECK(get_env<selection>().selected == home);

    in.keyboard.escape.pressed = true;
    in.apply_capture(false, true);
    db.execute(select_entity{});
    CHECK(get_env<selection>().selected == home);
    in.keyboard.escape.pressed = true;
    db.execute(select_entity{});
    CHECK_FALSE(get_env<selection>().selected.has_value());
}

TEST_CASE_FIXTURE(fixture, "selection: deletion or position loss suppresses the ring and clears the handle")
{
    const auto home = colony(0, 0);
    REQUIRE(click({400, 300}) == home);
    REQUIRE(highlight().has_value());
    get_env<selection>().toggle_follow();
    ant::batch changes{db.schema()};
    SUBCASE("destroy")
    {
        db.execute([home](ant::changeset_of<ant::destroy> cs) { cs.destroy(home); }, changes);
    }
    SUBCASE("detach")
    {
        db.execute([home](ant::changeset_of<ant::detach<sim::position>> cs) { cs.detach<sim::position>(home); }, changes);
    }
    db.flush(std::span{&changes, 1});
    CHECK_FALSE(highlight().has_value());
    db.execute(select_entity{});
    CHECK_FALSE(get_env<selection>().selected.has_value());
    CHECK_FALSE(get_env<selection>().following);
}

TEST_CASE_FIXTURE(fixture, "follow: losing the target between picking and rendering leaves the camera in place")
{
    const auto home = colony(50, 0);
    REQUIRE(click({450, 300}) == home);
    get_env<input>().keyboard.f.pressed = true;
    frame();
    REQUIRE_EQ(get_env<camera>().target.x, 50);

    db.execute(select_entity{});
    ant::batch changes{db.schema()};
    db.execute([home](ant::changeset_of<ant::destroy> cs) { cs.destroy(home); }, changes);
    db.flush(std::span{&changes, 1});
    db.execute(follow_selection{});
    CHECK_FALSE(get_env<selection>().selected.has_value());
    CHECK_FALSE(get_env<selection>().following);
    CHECK_EQ(get_env<camera>().target.x, 50);
}

TEST_CASE_FIXTURE(fixture, "selection: ant ring follows movement and keeps a constant screen thickness")
{
    const auto worker = worker_at_origin();
    REQUIRE(click({400, 300}) == worker);
    db.execute(sim::move{});
    for (float zoom : {0.1F, 1.0F, 8.0F})
    {
        get_env<camera>().zoom = zoom;
        const auto ring = highlight();
        REQUIRE(ring.has_value());
        CHECK_EQ(ring->center.x, 40.0F);
        CHECK_EQ(ring->center.y, 0.0F);
        CHECK_GT(ring->inner_radius, ant_marker_radius);
        CHECK_EQ((ring->outer_radius - ring->inner_radius) * zoom, doctest::Approx(1.5F));
    }
}

TEST_CASE_FIXTURE(fixture, "follow: F tracks the latest ant position after one or more ticks and toggles off")
{
    const auto worker = worker_at_origin();
    auto& in = get_env<input>();
    const auto& cam = get_env<camera>();
    in.keyboard.f.pressed = true;
    frame();
    REQUIRE(click({400, 300}) == worker);
    CHECK_FALSE(get_env<selection>().following);

    in.keyboard.f.pressed = true;
    in.apply_capture(false, true);
    frame(1);
    CHECK_EQ(cam.target.x, 0);
    in.keyboard.f.pressed = true;
    frame();
    CHECK_EQ(cam.target.x, 40);
    in.keyboard.f.down = true;
    frame(1);
    CHECK_EQ(cam.target.x, 80);
    frame(3);
    CHECK_EQ(cam.target.x, 200);
    in.keyboard.f.pressed = true;
    frame(1);
    CHECK_EQ(cam.target.x, 200);
    CHECK(get_env<selection>().selected == worker);
}

TEST_CASE_FIXTURE(fixture, "follow: paused zoom stays centered on the colony without drifting on release")
{
    get_env<playback>().toggle();
    const auto home = colony(-80, 60);
    REQUIRE(click({320, 360}) == home);
    auto& cam = get_env<camera>();
    cam.pan_velocity = {300, 100};
    auto& in = get_env<input>();
    in.keyboard.f.pressed = true;
    frame();
    in.mouse.position = {700, 100};
    in.mouse.wheel = 1;
    frame();
    CHECK_GT(cam.zoom, 1);
    CHECK_EQ(cam.target.x, -80);
    CHECK_EQ(cam.target.y, 60);
    in.keyboard.f.pressed = true;
    frame();
    CHECK_EQ(cam.target.x, -80);
    CHECK_EQ(cam.target.y, 60);
}

TEST_CASE_FIXTURE(fixture, "follow: manual panning takes over immediately and preserves selection")
{
    const auto home = colony(50, 0);
    REQUIRE(click({450, 300}) == home);
    auto& in = get_env<input>();
    in.keyboard.f.pressed = true;
    frame();
    in.mouse.middle.down = true;
    frame();
    REQUIRE(get_env<selection>().following);
    SUBCASE("keyboard")
    {
        in.keyboard.arrow_right.down = true;
        frame();
        CHECK_GT(get_env<camera>().target.x, 50);
    }
    SUBCASE("drag")
    {
        in.mouse.middle.down = true;
        in.mouse.delta = {10, 0};
        frame();
        CHECK_EQ(get_env<camera>().target.x, 40);
    }
    CHECK_FALSE(get_env<selection>().following);
    CHECK(get_env<selection>().selected == home);
}

TEST_CASE_FIXTURE(fixture, "follow: changing or clearing selection leaves the camera in place")
{
    const auto home = colony(50, 0);
    const auto other = colony(120, 0);
    REQUIRE(click({450, 300}) == home);
    get_env<selection>().toggle_follow();
    frame();
    SUBCASE("another colony") { CHECK(click({470, 300}) == other); }
    SUBCASE("empty space") { CHECK_FALSE(click({0, 0}).has_value()); }
    SUBCASE("Escape") { get_env<input>().keyboard.escape.pressed = true; }
    frame();
    CHECK_FALSE(get_env<selection>().following);
    CHECK_EQ(get_env<camera>().target.x, 50);
}

TEST_CASE("selection: indexed picks agree with a screen-space scan of the initial population")
{
    system_fixture world{create_schema()};
    configure_lifecycle(world.db);
    bootstrap_simulation(world.db, 1.0F / 60.0F);
    world.get_env<graphics_context>().viewport_size = {800, 600};
    auto& cam = world.get_env<camera>();
    auto& mouse = world.get_env<input>().mouse;
    mouse.left.pressed = true;
    std::mt19937 random{42};
    std::uniform_int_distribution<int> offset(-60, 60);
    for (float zoom : {0.25F, 1.0F, 4.0F})
    {
        cam.zoom = zoom;
        cam.target = {-230, -100};
        for (int i = 0; i < 60; ++i)
        {
            mouse.position = vec2{400, 300} + vec2{float(offset(random)), float(offset(random))} * zoom;
            std::optional<ant::entity> expected;
            float best = 0;
            world.db.execute([&](ant::query_of<const sim::position, const sim::velocity> ants, ant::query_of<const sim::position, const sim::territory> colonies) {
                auto scan = [&](auto& rows, float radius) {
                    for (auto row : rows)
                    {
                        const auto center = vec2{400, 300} + (row.template get<sim::position>().vec - cam.target) * zoom;
                        const float d = distance(center, mouse.position);
                        if (d <= std::max(6.0F, radius * zoom) && (!expected || d < best || (d == best && row.entity() < *expected)))
                        {
                            expected = row.entity();
                            best = d;
                        }
                    }
                };
                scan(ants, ant_marker_radius);
                scan(colonies, colony_marker_radius);
            });
            world.db.execute(select_entity{});
            CHECK(world.get_env<selection>().selected == expected);
        }
    }
}

}} // namespace antbox::bench
