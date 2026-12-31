#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <ant/env_fwd.hpp>
#include <ant/inspector.hpp>
#include <ant/reflection/registry.hpp>
#include <antbox/render/color.hpp>

namespace antbox::bench {

struct selection;

[[nodiscard]] auto component_label(const ant::reflection::type& type) -> std::string_view;

struct inspected_field
{
    std::string name;
    std::string value;
    std::optional<color> swatch{};
};

class field_inspector
{
public:
    using fields = std::vector<inspected_field>;

    field_inspector();

    template<typename T>
    auto override_with(fields (*format)(const T&)) -> void;

    [[nodiscard]] auto inspect(ant::reflection::const_value_ref value) const -> fields;

private:
    auto append(fields& result, std::string_view path, ant::reflection::const_value_ref value) const -> void;

    using formatter = std::function<fields(ant::reflection::const_value_ref)>;
    std::unordered_map<const ant::reflection::type*, formatter> _overrides;
};

template<typename T>
auto field_inspector::override_with(fields (*format)(const T&)) -> void
{
    _overrides.insert_or_assign(&ant::reflection::type_of<T>, [format](ant::reflection::const_value_ref value) {
        return format(*value.try_as<T>());
    });
}

struct draw_inspector
{
    ant::inspector inspector;
    const ant::reflection::registry& types;
    field_inspector formatter{};

    auto operator()(ant::env_of<const selection> env) const -> void;
};

} // namespace antbox::bench
