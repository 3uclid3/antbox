#pragma once

namespace antbox::bench {

enum class playback_speed
{
    quarter,
    half,
    normal,
    double_speed,
    quadruple,
};

class playback
{
public:
    auto paused() const noexcept -> bool;
    auto speed() const noexcept -> playback_speed;
    auto speed_multiplier() const noexcept -> float;

    auto toggle() noexcept -> void;
    auto set_speed(playback_speed speed) noexcept -> void;
    auto step() noexcept -> void;
    auto consume_step() noexcept -> bool;

private:
    bool _paused{};
    bool _step_pending{};
    playback_speed _speed{playback_speed::normal};
};

inline auto playback::paused() const noexcept -> bool
{
    return _paused;
}

inline auto playback::speed() const noexcept -> playback_speed
{
    return _speed;
}

inline auto playback::toggle() noexcept -> void
{
    _paused = !_paused;
}

inline auto playback::set_speed(playback_speed speed) noexcept -> void
{
    _speed = speed;
}

} // namespace antbox::bench
