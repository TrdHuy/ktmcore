#pragma once

#include <string>
#include <string_view>

namespace ktmcore::serialization {
// Legacy wire compatibility only. Never use MD5 for new integrity or password storage.
[[nodiscard]] std::string legacy_md5(std::string_view bytes);
}
