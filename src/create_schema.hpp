#pragma once

namespace ant { class schema; }

namespace antbox {

namespace bench { class component_catalog; }

auto create_schema(bench::component_catalog& components) -> ant::schema;
auto create_schema() -> ant::schema;

} // namespace antbox
