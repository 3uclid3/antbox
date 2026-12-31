#include <antbox/bench/inspector/field_inspector.hpp>
#include <doctest/doctest.h>

#include <string>

#include <antbox/core/vec2.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>

namespace antbox::bench { namespace {

using ant::reflection::const_value_ref;

TEST_CASE("field_inspector: nested fields use full paths and read current values")
{
    struct sample
    {
        sim::position location;
        bool active;
        int count;
        std::string label;
    };
    sample data{{1.25F, -2.5F}, true, -4, "worker"};
    const field_inspector formatter;
    const auto fields = formatter.inspect(const_value_ref{data});
    REQUIRE_EQ(fields.size(), 5);
    CHECK_EQ(fields[0].name, "location.vec.x");
    CHECK_EQ(fields[0].value, "1.25");
    CHECK_EQ(fields[1].name, "location.vec.y");
    CHECK_EQ(fields[1].value, "-2.5");
    CHECK_EQ(fields[2].value, "true");
    CHECK_EQ(fields[3].value, "-4");
    CHECK_EQ(fields[4].value, "worker");
    data.location.vec.x = 42;
    const auto updated = formatter.inspect(const_value_ref{data});
    CHECK_EQ(updated.front().value, "42");
}

TEST_CASE("field_inspector: velocity adds speed and color supplies a swatch")
{
    const field_inspector formatter;
    const sim::velocity velocity{3, 4};
    const auto fields = formatter.inspect(const_value_ref{velocity});
    REQUIRE_EQ(fields.size(), 3);
    CHECK_EQ(fields[2].name, "speed");
    CHECK_EQ(fields[2].value, "5");

    const color tint{1, 127, 240, 255};
    const auto rgba = formatter.inspect(const_value_ref{tint});
    REQUIRE_EQ(rgba.size(), 1);
    CHECK_EQ(rgba.front().value, "1, 127, 240, 255");
    REQUIRE(rgba.front().swatch.has_value());
    CHECK_EQ(rgba.front().swatch->g, 127);
}

TEST_CASE("field_inspector: a typed override also replaces nested fields")
{
    field_inspector formatter;
    formatter.override_with(+[](const vec2& value) -> field_inspector::fields {
        return {{"length", std::to_string(static_cast<int>(length(value)))}};
    });
    const sim::position position{3, 4};
    const auto fields = formatter.inspect(const_value_ref{position});
    REQUIRE_EQ(fields.size(), 1);
    CHECK_EQ(fields[0].name, "vec.length");
    CHECK_EQ(fields[0].value, "5");
}

TEST_CASE("field_inspector: opaque fields show their type without dereferencing pointers")
{
    struct sample
    { int* target; };
    const sample data{};
    const auto fields = field_inspector{}.inspect(const_value_ref{data});
    REQUIRE_EQ(fields.size(), 1);
    CHECK_EQ(fields.front().name, "target");
    CHECK(fields.front().value.contains("int"));
    CHECK(fields.front().value.contains("*"));
}

}} // namespace antbox::bench
