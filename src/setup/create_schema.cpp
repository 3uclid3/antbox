#include <antbox/setup/create_schema.hpp>

#include <ant/reflection/registry.hpp>
#include <ant/reflection/schema_extension.hpp>
#include <ant/schema.hpp>
#include <antbox/app/input/input.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/bench/playback/playback.hpp>
#include <antbox/bench/ripple/ripple.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/color.hpp>
#include <antbox/render/graphics_context.hpp>
#include <antbox/sim/ant/affiliation.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/motion/velocity.hpp>
#include <antbox/sim/spatial_index.hpp>
#include <antbox/sim/time/clock.hpp>

namespace antbox {

auto create_schema(ant::reflection::registry& types) -> ant::schema
{
    auto builder = ant::schema::configure().extend<ant::reflection::schema_extension>(types).begin();

    builder.define<application_clock>();
    builder.define<bench::playback>();
    builder.define<bench::ripple>();
    builder.define<bench::selection>();
    builder.define<camera>();
    builder.define<color>();
    builder.define<graphics_context>();
    builder.define<input>();
    builder.define<sim::affiliation>();
    builder.define<sim::clock>();
    builder.define<sim::position>();
    builder.define<sim::spatial_index>();
    builder.define<sim::steering>();
    builder.define<sim::territory>();
    builder.define<sim::velocity>();

    return builder.build();
}

auto create_schema() -> ant::schema
{
    ant::reflection::registry types;
    return create_schema(types);
}

} // namespace antbox
