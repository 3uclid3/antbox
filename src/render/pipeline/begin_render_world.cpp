#include <antbox/render/pipeline/begin_render_world.hpp>

#include <raylib.h>

#include <ant/env.hpp>
#include <antbox/render/camera/camera.hpp>
#include <antbox/render/graphics_context.hpp>

namespace antbox {

auto begin_render_world::operator()(ant::env_of<const camera, const graphics_context> env) const -> void
{
    const camera& cam = env.get<camera>();
    const graphics_context& graphics = env.get<graphics_context>();

    // BeginMode2D resets raylib's DPI transform. Map the logical camera
    // to framebuffer pixels while keeping input and picking in screen units.
    const Vector2 dpi = GetWindowScaleDPI();
    Camera2D rl_cam{
        .offset = {
            graphics.viewport_size.x * dpi.x * 0.5f,
            graphics.viewport_size.y * dpi.y * 0.5f,
        },
        .target = vec2_cast<Vector2>(cam.target),
        .rotation = 0.0f,
        .zoom = cam.zoom * dpi.x,
    };

    BeginMode2D(rl_cam);
}

} // namespace antbox
