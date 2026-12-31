#pragma once

namespace ant { class database; }

namespace antbox {

// Call once per database before creating the initial entities.
auto configure_lifecycle(ant::database& database) -> void;

} // namespace antbox
