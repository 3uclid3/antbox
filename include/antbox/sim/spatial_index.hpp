#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <unordered_map>
#include <vector>

#include <ant/entity.hpp>
#include <antbox/core/spatial_grid.hpp>

namespace antbox::sim {

class spatial_index
{
public:
    [[nodiscard]] static auto coordinate_at(vec2 position) noexcept -> grid_coordinate;
    [[nodiscard]] auto size() const noexcept -> std::size_t;
    [[nodiscard]] auto chunk_count() const noexcept -> std::size_t;

    // Insert once per handle. Update and remove require an indexed handle.
    auto insert(ant::entity entity, vec2 position) -> void;
    auto update(ant::entity entity, vec2 position) -> void;
    auto remove(ant::entity entity) -> void;

    // Visits whole cells in [min, max). Do not mutate the index during a visit.
    template<typename Visitor>
    requires std::invocable<Visitor&, const ant::entity&>
    auto visit_candidates(grid_region region, Visitor&& visitor) const -> void;

private:
    using grid_type = basic_spatial_grid<std::vector<ant::entity>, 32, 16>;

    struct membership
    {
        grid_coordinate cell;
        std::size_t slot;
    };

    auto append(ant::entity entity, grid_coordinate cell) -> membership;
    auto erase(membership location) -> void;

    grid_type _grid;
    std::unordered_map<ant::entity, membership> _memberships;
    std::unordered_map<grid_coordinate, std::size_t, grid_type::coordinate_hash> _occupied_cells;
};

template<typename Visitor>
requires std::invocable<Visitor&, const ant::entity&>
auto spatial_index::visit_candidates(grid_region region, Visitor&& visitor) const -> void
{
    if (region.min.x >= region.max.x || region.min.y >= region.max.y)
        return;

    for (auto y = region.min.y; y < region.max.y; ++y)
    {
        for (auto x = region.min.x; x < region.max.x; ++x)
        {
            if (const auto* entities = _grid.find({x, y}))
            {
                for (const auto& entity : *entities)
                    std::invoke(visitor, entity);
            }
        }
    }
}

} // namespace antbox::sim
