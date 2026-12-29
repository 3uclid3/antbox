#include <antbox/sim/spatial_index.hpp>

#include <ant/detail/core/assert.hpp>

namespace antbox::sim {

auto spatial_index::coordinate_at(vec2 position) noexcept -> grid_coordinate
{
    return grid_type::coordinate_at(position);
}

auto spatial_index::size() const noexcept -> std::size_t
{
    return _memberships.size();
}

auto spatial_index::chunk_count() const noexcept -> std::size_t
{
    return _grid.chunk_count();
}

auto spatial_index::insert(ant::entity entity, vec2 position) -> void
{
    auto [entry, inserted] = _memberships.try_emplace(entity);
    ANT_ASSERT(inserted, "Entity already indexed");
    if (inserted)
        entry->second = append(entity, coordinate_at(position));
}

auto spatial_index::update(ant::entity entity, vec2 position) -> void
{
    const auto entry = _memberships.find(entity);
    ANT_ASSERT(entry != _memberships.end(), "Cannot update an unindexed entity");
    if (entry == _memberships.end())
        return;

    const auto destination = coordinate_at(position);
    if (destination == entry->second.cell)
        return;

    // Populate first so a move within an otherwise empty chunk keeps it alive.
    const auto next = append(entity, destination);
    erase(entry->second);
    entry->second = next;
}

auto spatial_index::remove(ant::entity entity) -> void
{
    const auto entry = _memberships.find(entity);
    ANT_ASSERT(entry != _memberships.end(), "Cannot remove an unindexed entity");
    if (entry == _memberships.end())
        return;

    erase(entry->second);
    _memberships.erase(entry);
}

auto spatial_index::append(ant::entity entity, grid_coordinate cell) -> membership
{
    auto& entities = _grid.ensure(cell);
    if (entities.empty())
        ++_occupied_cells[grid_type::chunk_coordinate_at(cell)];

    entities.push_back(entity);
    return {cell, entities.size() - 1};
}

auto spatial_index::erase(membership location) -> void
{
    auto& entities = *_grid.find(location.cell);
    if (location.slot != entities.size() - 1)
    {
        const auto moved = entities.back();
        entities[location.slot] = moved;
        _memberships.at(moved).slot = location.slot;
    }
    entities.pop_back();

    if (!entities.empty())
        return;

    const auto chunk = grid_type::chunk_coordinate_at(location.cell);
    const auto occupied = _occupied_cells.find(chunk);
    if (--occupied->second == 0)
    {
        _occupied_cells.erase(occupied);
        _grid.erase_chunk(chunk);
    }
}

} // namespace antbox::sim
