#pragma once

namespace ant { class schema; }

namespace ant::reflection { class registry; }

namespace antbox {

auto create_schema(ant::reflection::registry& types) -> ant::schema;
auto create_schema() -> ant::schema;

} // namespace antbox
