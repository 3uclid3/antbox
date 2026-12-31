#include <antbox/bench/ripple/draw_ripples.hpp>

#include <chrono>

#include <raylib.h>

#include <ant/env.hpp>
#include <ant/query.hpp>
#include <antbox/app/time/application_clock.hpp>
#include <antbox/bench/ripple/ripple.hpp>
#include <antbox/render/graphics_context.hpp>

namespace antbox::bench {

auto draw_ripples::operator()(ant::env_of<graphics_context, const application_clock> env, ant::query_of<const ripple> ripples) const -> void
{
    const auto now = env.get<application_clock>().now;
    for (auto row : ripples)
    {
        const auto& effect = row.get<ripple>();
        if (now < effect.start_time || now >= effect.end_time)
        {
            continue;
        }
        const std::chrono::duration<float> age = now - effect.start_time;
        const auto progress = age / (effect.end_time - effect.start_time);
        const auto center = vec2_cast<Vector2>(effect.screen_position);
        const float radius = 5.0F + 18.0F * progress;
        const auto tint = Fade(Color{255, 215, 130, 255}, 1.0F - progress);
        DrawCircleV(center, 2.0F, tint);
        DrawRing(center, radius, radius + 1.5F, 0.0F, 360.0F, 48, tint);
    }
}

} // namespace antbox::bench
