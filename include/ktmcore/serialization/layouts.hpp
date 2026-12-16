#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::serialization {
// A client supplies descriptors and field defaults, keeping its catalog outside
// the library. Resolve forward references only after every name is available.
struct Descriptor {
    std::string name, fields;
    Object defaults;
};
[[nodiscard]] std::optional<Schema> build_schema(std::vector<Descriptor> descriptors);
} // namespace ktmcore::serialization
