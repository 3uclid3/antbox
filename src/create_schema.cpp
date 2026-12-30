#include "create_schema.hpp"
#include "bench/inspector.hpp"

#include <ant/schema.hpp>
#include <antbox/app/application_clock.hpp>
#include <antbox/app/input.hpp>
#include <antbox/bench/playback.hpp>
#include <antbox/bench/ripple.hpp>
#include <antbox/bench/selection.hpp>
#include <antbox/render/camera.hpp>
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

auto create_schema(bench::component_catalog& components) -> ant::schema
{
    ant::schema::builder builder;

    builder.define<application_clock>();
    builder.define<bench::playback>();
    components.define<bench::ripple>(builder);
    builder.define<bench::selection>();
    builder.define<camera>();
    components.define<color>(builder);
    builder.define<graphics_context>();
    builder.define<input>();
    builder.define<sim::affiliation>();
    builder.define<sim::clock>();
    components.define<sim::position>(builder);
    builder.define<sim::spatial_index>();
    components.define<sim::steering>(builder);
    components.define<sim::territory>(builder);
    components.define<sim::velocity>(builder);

    return builder.build();
}

auto create_schema() -> ant::schema
{
    bench::component_catalog components;
    return create_schema(components);
}

} // namespace antbox
