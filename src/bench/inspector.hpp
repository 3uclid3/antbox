#pragma once

#include <meta>
#include <string_view>
#include <vector>

#include <ant/env_fwd.hpp>
#include <ant/inspector.hpp>
#include <ant/schema.hpp>

namespace antbox::bench {

struct selection;

class component_catalog
{
public:
    template<typename T>
    auto define(ant::schema::builder& builder) -> void;

    template<typename Visitor>
    auto visit(const ant::inspector& inspector, ant::entity entity, Visitor visitor) const -> void;

private:
    struct entry
    {
        std::string_view name;
        bool (*has)(const ant::inspector&, ant::entity);
    };

    std::vector<entry> _entries;
};

struct draw_inspector
{
    ant::inspector inspector;
    const component_catalog& components;

    auto operator()(ant::env_of<const selection> env) const -> void;
};

template<typename T>
auto component_catalog::define(ant::schema::builder& builder) -> void
{
    builder.define<T>();
    _entries.push_back({std::meta::identifier_of(^^T), [](const ant::inspector& inspector, ant::entity entity) {
                            return inspector.has<T>(entity);
                        }});
}

template<typename Visitor>
auto component_catalog::visit(const ant::inspector& inspector, ant::entity entity, Visitor visitor) const -> void
{
    for (const auto& component : _entries)
    {
        if (component.has(inspector, entity))
        {
            visitor(component.name);
        }
    }
}

} // namespace antbox::bench
