#include "inspector.hpp"

#include <imgui.h>

#include <ant/env.hpp>
#include <antbox/bench/selection.hpp>

namespace antbox::bench {

auto draw_inspector::operator()(ant::env_of<const selection> env) const -> void
{
    const auto selected = env.get<selection>().selected;
    if (!selected || !inspector.contains(*selected))
    {
        return;
    }

    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos({viewport->WorkPos.x + viewport->WorkSize.x - 12.0F, viewport->WorkPos.y + 12.0F}, ImGuiCond_Always, {1.0F, 0.0F});
    ImGui::SetNextWindowSize({ImGui::GetFontSize() * 17.0F, 0.0F});
    constexpr auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::Begin("Entity inspector", nullptr, flags))
    {
        ImGui::Text("Entity #%llu", static_cast<unsigned long long>(*selected));
        ImGui::SeparatorText("Components");
        components.visit(inspector, *selected, [](std::string_view name) {
            ImGui::Bullet();
            ImGui::TextUnformatted(name.data(), name.data() + name.size());
        });
    }
    ImGui::End();
}

} // namespace antbox::bench
