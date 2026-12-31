#include <doctest/doctest.h>

#include <utility>

#include <ant/batch.hpp>
#include <ant/changeset.hpp>
#include <ant/database.hpp>
#include <ant/query.hpp>
#include <ant/schema.hpp>
#include <antbox/setup/bootstrap_simulation.hpp>
#include <antbox/setup/configure_lifecycle.hpp>
#include <antbox/setup/create_schema.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/steering.hpp>
#include <antbox/sim/spatial_index.hpp>

#include "../system_fixture.hpp"

namespace antbox { namespace {
auto occurrences(const sim::spatial_index& index, ant::entity entity, vec2 position) -> int
{
    const auto cell = sim::spatial_index::coordinate_at(position);
    int count = 0;
    index.visit_candidates({cell, {cell.x + 1, cell.y + 1}}, [&](ant::entity candidate) {
        if (candidate == entity)
            ++count;
    });
    return count;
}

TEST_CASE("configure_lifecycle: the initial flush indexes every positioned entity exactly once")
{
    ant::database db{create_schema()};
    configure_lifecycle(db);
    bootstrap_simulation(db, 1.0f / 60.0f);

    const auto* index = db.inspect().get_env<sim::spatial_index>();
    REQUIRE_NE(index, nullptr);
    CHECK_EQ(index->size(), 243);
    db.execute([&](ant::query_of<const sim::position> positions) {
        std::size_t count = 0;
        for (auto row : positions)
        {
            ++count;
            CHECK_EQ(occurrences(*index, row.entity(), row.get<sim::position>().vec), 1);
        }
        CHECK_EQ(count, index->size());
    });
}

struct spatial_fixture : system_fixture
{
    spatial_fixture();

    template<typename Function>
    auto apply(Function function) -> void;
};

spatial_fixture::spatial_fixture()
    : system_fixture(ant::schema::builder{}.define<sim::position>().define<sim::steering>().define<sim::spatial_index>().build())
{
    configure_lifecycle(db);
    set_env(sim::spatial_index{});
}

template<typename Function>
auto spatial_fixture::apply(Function function) -> void
{
    ant::batch changes{db.schema()};
    db.execute(std::move(function), changes);
    db.flush(std::span{&changes, 1});
}

TEST_CASE_FIXTURE(spatial_fixture, "configure_lifecycle: detaching and reattaching position changes the indexed cell")
{
    const auto entity = create_entity(sim::position{-32.0f, 0.0f}, sim::steering{});
    const auto& index = get_env<sim::spatial_index>();
    CHECK_EQ(occurrences(index, entity, {-32.0f, 0.0f}), 1);

    apply([entity](ant::changeset_of<ant::detach<sim::position>> cs) {
        cs.detach<sim::position>(entity);
    });
    CHECK(db.inspect().contains(entity));
    CHECK_EQ(index.size(), 0);
    CHECK_EQ(occurrences(index, entity, {-32.0f, 0.0f}), 0);

    apply([entity](ant::changeset_of<ant::attach<sim::position>> cs) {
        cs.attach<sim::position>(entity, 700.0f, 2.0f);
    });
    CHECK_EQ(index.size(), 1);
    CHECK_EQ(occurrences(index, entity, {700.0f, 2.0f}), 1);
}

TEST_CASE_FIXTURE(spatial_fixture, "configure_lifecycle: unrelated component changes preserve membership")
{
    const auto entity = create_entity(sim::position{});
    const auto& index = get_env<sim::spatial_index>();
    apply([entity](ant::changeset_of<ant::attach<sim::steering>> cs) {
        cs.attach<sim::steering>(entity);
    });
    CHECK_EQ(index.size(), 1);
    CHECK_EQ(occurrences(index, entity, {}), 1);
    apply([entity](ant::changeset_of<ant::detach<sim::steering>> cs) {
        cs.detach<sim::steering>(entity);
    });
    CHECK_EQ(index.size(), 1);
    CHECK_EQ(occurrences(index, entity, {}), 1);
}

TEST_CASE_FIXTURE(spatial_fixture, "configure_lifecycle: destruction removes the handle before subsequent creation")
{
    const auto entity = create_entity(sim::position{});
    const auto survivor = create_entity(sim::position{});
    const auto& index = get_env<sim::spatial_index>();
    apply([entity](ant::changeset_of<ant::destroy> cs) {
        cs.destroy(entity);
    });
    CHECK_EQ(index.size(), 1);
    CHECK_EQ(occurrences(index, entity, {}), 0);
    CHECK_EQ(occurrences(index, survivor, {}), 1);

    const auto replacement = create_entity(sim::position{60.0f, 0.0f});
    CHECK_EQ(index.size(), 2);
    CHECK_EQ(occurrences(index, replacement, {60.0f, 0.0f}), 1);
    CHECK_EQ(occurrences(index, survivor, {}), 1);
}

}} // namespace antbox
