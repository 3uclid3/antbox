#include <antbox/bench/inspector/relation_inspector.hpp>

#include <format>
#include <utility>

#include <ant/reflection/registry.hpp>
#include <antbox/sim/ant/affiliation.hpp>
#include <antbox/sim/colony/territory.hpp>

namespace antbox::bench {

namespace {

auto format_affiliation(const ant::reflection::relation& relation, const ant::inspector& inspector, ant::entity entity) -> relation_inspector::relations
{
    relation_inspector::relations result;
    const auto colonists = relation.read(inspector, entity, ant::relation_end::first);
    // A colony still has a population after its last affiliation disappears.
    if (!colonists.empty() || inspector.has<sim::territory>(entity))
    {
        result.push_back({std::format("Population  {}", colonists.size())});
    }
    const auto home = relation.read(inspector, entity, ant::relation_end::second);
    if (!home.empty())
    {
        result.push_back({std::format("Colony #{}", std::to_underlying(home.front())), home.front()});
    }
    return result;
}

auto format_default(const ant::reflection::relation& relation, const ant::inspector& inspector, ant::entity entity) -> relation_inspector::relations
{
    using enum ant::relation_end;
    relation_inspector::relations result;
    for (const auto role : {first, second})
    {
        const auto related = relation.read(inspector, entity, role);
        if (related.empty())
        {
            continue;
        }

        const auto& target = relation.end(role == first ? second : first);
        const auto label = std::format("{} ({})", relation.name(), target.name);
        if (target.cardinality == ant::cardinality::one)
        {
            const auto id = related.front();
            result.push_back({std::format("{} #{}", label, std::to_underlying(id)), id});
        }
        else
        {
            result.push_back({std::format("{}  {}", label, related.size())});
        }
    }
    return result;
}

} // namespace

relation_inspector::relation_inspector(const ant::reflection::registry& types, ant::inspector inspector)
    : _types(types)
    , _inspector(inspector)
{
    override_with<sim::affiliation>(format_affiliation);
}

auto relation_inspector::inspect(ant::entity entity) const -> relations
{
    if (!_inspector.contains(entity))
    {
        return {};
    }

    relations result;
    for (const auto& relation : _types.relations())
    {
        const auto entry = _overrides.find(relation.index());
        const auto format = entry == _overrides.end() ? format_default : entry->second;
        for (auto& row : format(relation, _inspector, entity))
        {
            result.push_back(std::move(row));
        }
    }
    return result;
}

} // namespace antbox::bench
