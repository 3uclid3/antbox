#pragma once

namespace ant { class database; }

namespace antbox {

auto register_spatial_callbacks(ant::database& database) -> void;
auto bootstrap_simulation(ant::database& database, float delta) -> void;

} // namespace antbox
