#include "inspector.hpp"

#include <algorithm>
#include <format>
#include <meta>
#include <string_view>
#include <utility>

#include <imgui.h>

#include <ant/env.hpp>
#include <antbox/bench/selection/selection.hpp>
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

auto draw_fields(const field_inspector::fields& fields) -> void
{
    if (ImGui::BeginTable("fields", 2, ImGuiTableFlags_SizingStretchProp))
    {
        ImGui::TableSetupColumn("Field", ImGuiTableColumnFlags_WidthStretch, 0.35F);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.65F);
        for (const auto& field : fields)
        {
            ImGui::TableNextColumn();
            ImGui::PushTextWrapPos(0.0F);
            ImGui::TextDisabled("%s", field.name.c_str());
            ImGui::PopTextWrapPos();
            ImGui::TableNextColumn();
            if (field.swatch)
            {
                const auto& c = *field.swatch;
                ImGui::ColorButton(field.name.c_str(), {c.r / 255.0F, c.g / 255.0F, c.b / 255.0F, c.a / 255.0F}, ImGuiColorEditFlags_NoDragDrop);
                ImGui::SameLine();
            }
            ImGui::TextWrapped("%s", field.value.c_str());
        }
        ImGui::EndTable();
    }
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

auto draw_inspector::operator()(ant::env_of<const selection> env) const -> void
{
    const auto selected = env.get<selection>().selected;
    if (!selected || !inspector.contains(*selected))
    {
        return;
    }

    const auto* viewport = ImGui::GetMainViewport();
    const auto size = viewport->WorkSize;
    ImGui::SetNextWindowPos({viewport->WorkPos.x + size.x - 12.0F, viewport->WorkPos.y + 12.0F}, ImGuiCond_Always, {1.0F, 0.0F});
    ImGui::SetNextWindowSize({std::min(ImGui::GetFontSize() * 19.0F, std::max(1.0F, size.x - 24.0F)), 0.0F});
    ImGui::SetNextWindowSizeConstraints({0, 0}, {size.x, std::max(1.0F, size.y - 80.0F)});
    constexpr auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::Begin("Entity inspector", nullptr, flags))
    {
        ImGui::Text("Entity #%llu", static_cast<unsigned long long>(*selected));
        ImGui::SeparatorText("Components");
        types.visit_components(inspector, *selected, [this](const_value_ref component) {
            const auto name = component_label(component.type());
            ImGui::PushID(&component.type());
            if (ImGui::CollapsingHeader(std::string{name}.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
            {
                draw_fields(formatter.inspect(component));
            }
            ImGui::PopID();
        });
    }
    ImGui::End();
}

} // namespace antbox::bench
