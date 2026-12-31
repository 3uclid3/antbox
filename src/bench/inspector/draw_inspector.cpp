#include <antbox/bench/inspector/draw_inspector.hpp>

#include <algorithm>
#include <string>

#include <imgui.h>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <ant/reflection/registry.hpp>
#include <antbox/bench/inspector/relation_inspector.hpp>
#include <antbox/bench/selection/marker.hpp>
#include <antbox/bench/selection/selection.hpp>
#include <antbox/sim/colony/territory.hpp>
#include <antbox/sim/motion/position.hpp>
#include <antbox/sim/motion/velocity.hpp>

namespace antbox::bench {

namespace {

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

auto draw_relations(const relation_inspector::relations& relations, selection& state, selectable_ants& ants, selectable_colonies& colonies) -> void
{
    if (relations.empty())
    {
        return;
    }

    ImGui::SeparatorText("Relationships");
    for (const auto& row : relations)
    {
        if (!row.target || !find_marker(*row.target, ants, colonies))
        {
            ImGui::TextWrapped("%s", row.text.c_str());
            continue;
        }
        if (ImGui::TextLink(row.text.c_str()))
        {
            state.select(row.target);
        }
    }
}

} // namespace

auto draw_inspector::operator()(ant::env_of<selection> env, selectable_ants ants, selectable_colonies colonies) const -> void
{
    auto& state = env.get<selection>();
    const auto selected = state.selected;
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
        if (ImGui::Button(state.following ? "Stop following (F)" : "Follow (F)", {ImGui::GetContentRegionAvail().x, 0.0F}))
        {
            state.toggle_follow();
        }
        draw_relations(relations.inspect(*selected), state, ants, colonies);
        ImGui::SeparatorText("Components");
        types.visit_components(inspector, *selected, [this](ant::reflection::const_value_ref component) {
            const auto name = component.type().name();
            ImGui::PushID(&component.type());
            if (ImGui::CollapsingHeader(std::string{name}.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
            {
                draw_fields(fields.inspect(component));
            }
            ImGui::PopID();
        });
    }
    ImGui::End();
}

} // namespace antbox::bench
