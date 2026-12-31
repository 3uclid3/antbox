#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <ant/entity.hpp>
#include <ant/inspector.hpp>
#include <ant/reflection/relation.hpp>

namespace ant::reflection { class registry; }

namespace antbox::bench {

struct inspected_relation
{
    std::string text;
    std::optional<ant::entity> target{};
};

class relation_inspector
{
public:
    using relations = std::vector<inspected_relation>;
    using formatter = relations (*)(const ant::reflection::relation&, const ant::inspector&, ant::entity);

    relation_inspector(const ant::reflection::registry& types, ant::inspector inspector);

    template<ant::relation T>
    auto override_with(formatter format) -> void;

    [[nodiscard]] auto inspect(ant::entity entity) const -> relations;

private:
    const ant::reflection::registry& _types;
    ant::inspector _inspector;
    std::unordered_map<ant::relation_index, formatter> _overrides;
};

template<ant::relation T>
auto relation_inspector::override_with(formatter format) -> void
{
    _overrides.insert_or_assign(ant::relation_indexer::get<T>(), format);
}

} // namespace antbox::bench
