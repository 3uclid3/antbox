#include <antbox/render/pipeline/begin_render_rlimgui.hpp>

#include <rlImGui.h>

#include <ant/env.hpp>
#include <antbox/render/graphics_context.hpp>

namespace antbox {

auto begin_render_rlimgui::operator()(ant::env_of<graphics_context>) const -> void
{
    rlImGuiBegin();
}

} // namespace antbox
