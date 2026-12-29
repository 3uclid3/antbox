#include <antbox/sim/spatial_index.hpp>
#include <doctest/doctest.h>

#include <algorithm>
#include <map>
#include <random>
#include <vector>

namespace antbox::sim { namespace {

auto candidates(const spatial_index& index, grid_region region) -> std::vector<ant::entity>
{
    std::vector<ant::entity> result;
    index.visit_candidates(region, [&](ant::entity entity) { result.push_back(entity); });
    std::ranges::sort(result);
    return result;
}

TEST_CASE("spatial_index: half-open regions select complete cells across zero and exact boundaries")
{
    spatial_index index;
    constexpr ant::entity a{1}, b{2}, c{3}, d{4};
    index.insert(a, {-32.0F, -0.01F});
    index.insert(b, {-32.01F, -0.01F});
    index.insert(c, {0.0F, 31.99F});
    index.insert(d, {0.0F, 32.0F});

    CHECK_EQ(spatial_index::coordinate_at({-32.0F, -0.01F}), grid_coordinate{-1, -1});
    CHECK_EQ(candidates(index, {{-1, -1}, {1, 1}}), std::vector{a, c});
    CHECK_EQ(candidates(index, {{-2, -1}, {0, 0}}), std::vector{a, b});
    CHECK_EQ(candidates(index, {{0, 1}, {1, 2}}), std::vector{d});
}

TEST_CASE("spatial_index: empty regions and missing cells never allocate chunks")
{
    spatial_index index;
    CHECK(candidates(index, {{-1, -1}, {1, 1}}).empty());
    CHECK_EQ(index.chunk_count(), 0);

    index.insert(ant::entity{1}, {});
    CHECK(candidates(index, {{0, 0}, {0, 1}}).empty());
    CHECK(candidates(index, {{0, 1}, {1, 0}}).empty());
    CHECK(candidates(index, {{1, 0}, {2, 1}}).empty());
    CHECK(candidates(index, {{100, 100}, {102, 102}}).empty());
    CHECK_EQ(index.chunk_count(), 1);
}

TEST_CASE("spatial_index: same-cell movement preserves distinct full-width handles")
{
    spatial_index index;
    constexpr ant::entity a{1}, b{0x1'0000'0001ULL};
    index.insert(a, {});
    index.insert(b, {});
    index.update(a, {31.99F, 31.99F});
    CHECK_EQ(index.size(), 2);
    CHECK_EQ(candidates(index, {{0, 0}, {1, 1}}), std::vector{a, b});

    index.remove(b);
    CHECK_EQ(candidates(index, {{0, 0}, {1, 1}}), std::vector{a});
}

TEST_CASE("spatial_index: first, middle and last removal preserve the surviving entities' slots")
{
    spatial_index index;
    constexpr ant::entity a{1}, b{2}, c{3}, d{4};
    for (auto entity : {a, b, c, d})
        index.insert(entity, {});

    index.remove(b);
    index.update(d, {32.0F, 0.0F});
    CHECK_EQ(candidates(index, {{0, 0}, {1, 1}}), std::vector{a, c});
    CHECK_EQ(candidates(index, {{1, 0}, {2, 1}}), std::vector{d});

    index.remove(a);
    index.update(c, {32.0F, 0.0F});
    index.remove(c);
    CHECK_EQ(candidates(index, {{0, 0}, {2, 1}}), std::vector{d});
    CHECK_EQ(index.size(), 1);
    index.remove(d);
    CHECK_EQ(index.size(), 0);
    CHECK_EQ(index.chunk_count(), 0);
}

TEST_CASE("spatial_index: distant moves reclaim a chunk only after its final occupant leaves")
{
    spatial_index index;
    constexpr ant::entity a{1}, b{2};
    index.insert(a, {});
    index.insert(b, {511.0F, 511.0F});
    CHECK_EQ(index.chunk_count(), 1);

    index.update(a, {-4096.0F, 512.0F});
    CHECK_EQ(index.chunk_count(), 2);
    CHECK_EQ(candidates(index, {{0, 0}, {16, 16}}), std::vector{b});
    index.update(b, {-4096.0F, 512.0F});
    CHECK_EQ(index.chunk_count(), 1);
    CHECK_EQ(candidates(index, {{-128, 16}, {-127, 17}}), std::vector{a, b});

    index.remove(a);
    index.update(b, {});
    CHECK_EQ(index.chunk_count(), 1);
    CHECK_EQ(candidates(index, {{0, 0}, {1, 1}}), std::vector{b});
}

TEST_CASE("spatial_index: seeded mutations match a linear reference scan")
{
    spatial_index index;
    std::map<ant::entity, grid_coordinate> reference;
    std::mt19937 random{0xA17B0U};
    std::uniform_int_distribution<int> cell(-4, 4);
    std::uniform_int_distribution<unsigned> id(1, 100);

    for (int step = 0; step < 1000; ++step)
    {
        CAPTURE(step);
        const ant::entity entity{id(random)};
        const grid_coordinate target{cell(random), cell(random)};
        const vec2 position{32.0F * static_cast<float>(target.x), 32.0F * static_cast<float>(target.y)};
        if (!reference.contains(entity))
        {
            index.insert(entity, position);
            reference.emplace(entity, target);
        }
        else if (random() % 3 == 0)
        {
            index.remove(entity);
            reference.erase(entity);
        }
        else
        {
            index.update(entity, position);
            reference.at(entity) = target;
        }

        CHECK_EQ(index.size(), reference.size());
        const grid_coordinate lower{cell(random), cell(random)};
        const grid_region region{lower, {lower.x + 4, lower.y + 4}};
        std::vector<ant::entity> expected;
        for (const auto& [handle, coordinate] : reference)
        {
            if (coordinate.x >= lower.x && coordinate.x < region.max.x && coordinate.y >= lower.y && coordinate.y < region.max.y)
                expected.push_back(handle);
        }
        REQUIRE_EQ(candidates(index, region), expected);
    }
}

}} // namespace antbox::sim
