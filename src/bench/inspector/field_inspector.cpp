#include <antbox/bench/inspector/field_inspector.hpp>

#include <format>
#include <meta>
#include <string_view>
#include <utility>

#include <antbox/core/vec2.hpp>
#include <antbox/sim/motion/velocity.hpp>

namespace antbox::bench {

namespace {

using ant::reflection::const_value_ref;

auto number(auto value) -> std::string
{
    return std::format("{:.5g}", value);
}

auto format_velocity(const sim::velocity& velocity) -> field_inspector::fields
{
    return {{"x", number(velocity.x)}, {"y", number(velocity.y)}, {"speed", number(length(velocity))}};
}

auto format_color(const color& tint) -> field_inspector::fields
{
    return {{"RGBA", std::format("{}, {}, {}, {}", tint.r, tint.g, tint.b, tint.a), tint}};
}

auto scalar_text(const_value_ref value) -> std::string
{
    if (const auto* flag = value.try_as<bool>())
    {
        return *flag ? "true" : "false";
    }
    template for (constexpr auto t : {^^float, ^^double, ^^long double})
    {
        using T = [:t:];
        if (const auto* scalar = value.try_as<T>())
        {
            return number(*scalar);
        }
    }
    template for (constexpr auto t : {^^char, ^^signed char, ^^unsigned char, ^^short, ^^unsigned short, ^^int, ^^unsigned int, ^^long, ^^unsigned long, ^^long long, ^^unsigned long long})
    {
        using T = [:t:];
        if (const auto* scalar = value.try_as<T>())
        {
            return std::to_string(*scalar);
        }
    }
    if (const auto* text = value.try_as<std::string>())
    {
        return *text;
    }
    if (const auto* text = value.try_as<std::string_view>())
    {
        return std::string{*text};
    }
    return std::format("<{}>", value.type().name());
}

auto child_path(std::string_view parent, std::string_view name) -> std::string
{
    return parent.empty() ? std::string{name} : std::format("{}.{}", parent, name);
}

} // namespace

auto component_label(const ant::reflection::type& type) -> std::string_view
{
    const auto name = type.name();
    const auto separator = name.rfind("::", name.find('<'));
    return separator == std::string_view::npos ? name : name.substr(separator + 2);
}

field_inspector::field_inspector()
{
    override_with(format_velocity);
    override_with(format_color);
}

auto field_inspector::inspect(const_value_ref value) const -> fields
{
    fields result;
    append(result, {}, value);
    return result;
}

auto field_inspector::append(fields& result, std::string_view path, const_value_ref value) const -> void
{
    if (const auto entry = _overrides.find(&value.type()); entry != _overrides.end())
    {
        auto custom = entry->second(value);
        for (auto& field : custom)
        {
            if (!path.empty())
            {
                field.name = child_path(path, field.name);
            }
            result.push_back(std::move(field));
        }
        return;
    }

    if (value.type().fields().empty())
    {
        result.push_back({path.empty() ? "value" : std::string{path}, scalar_text(value)});
        return;
    }

    for (const auto& field : value.type().fields())
    {
        append(result, child_path(path, field.name()), field.read(value));
    }
}

} // namespace antbox::bench
