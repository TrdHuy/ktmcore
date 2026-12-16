#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
using Event = std::map<std::string, serialization::Value>;

[[nodiscard]] Event round_event(std::string_view body);
[[nodiscard]] Event prayer_event(std::string_view body);
[[nodiscard]] Event shell_event(std::string_view body);
} // namespace ktmcore::protocol
