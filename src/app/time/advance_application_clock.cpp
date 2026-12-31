#include <antbox/app/time/advance_application_clock.hpp>

#include <chrono>

#include <ant/env.hpp>
#include <antbox/app/time/application_clock.hpp>

namespace antbox {

auto advance_application_clock::operator()(ant::env_of<application_clock> env) const -> void
{
    auto& clock = env.get<application_clock>();
    const auto now = chrono::clock::now();
    clock.elapsed = now - clock.now;
    clock.now = now;
    clock.delta = std::chrono::duration<float>(clock.elapsed).count();
}

} // namespace antbox
