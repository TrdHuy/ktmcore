#pragma once

#include <ktmcore/serialization/protobuf.hpp>
#include <map>
#include <string>
#include <string_view>

namespace ktmcore::serialization {
struct Value;
using List = std::vector<Value>;
// Preserve map insertion order. A null value differs from an empty string,
// list or object when a field has not been supplied.
using Object = std::vector<std::pair<std::int32_t, Value>>;

struct Value {
    std::variant<std::monostate, std::int64_t, bool, double, std::string, Bytes, List, Object> data;
    bool operator==(const Value&) const = default;
};

struct Layout {
    std::vector<std::string> types;
    Object defaults;
};

using Schema = std::map<std::string, Layout, std::less<>>;

[[nodiscard]] std::optional<Object> decode_message(const Schema& schema, std::string_view name,
                                                   std::span<const std::uint8_t> data,
                                                   std::vector<std::uint32_t> required = {});
[[nodiscard]] std::optional<Bytes> encode_message(const Schema& schema, std::string_view name,
                                                  const Object& values);

[[nodiscard]] constexpr std::uint32_t dictionary_header(std::uint32_t number) {
    return (number << 3) | 2;
}

struct EncodedMember {
    Bytes bytes;
    std::size_t size;
    std::size_t payload;
};

[[nodiscard]] std::optional<EncodedMember> encode_member(std::uint32_t number,
        std::string_view kind, const Value& value, bool omit, const Value& fallback);
[[nodiscard]] std::optional<std::vector<std::int32_t>> decode_direct(
        std::span<const std::uint8_t> data, std::uint16_t width);
[[nodiscard]] Bytes encode_direct(std::span<const std::int32_t> values);
[[nodiscard]] bool has_deflate_header(std::span<const std::uint8_t> data);
[[nodiscard]] std::optional<Object> decode_fields(std::span<const std::uint8_t> data);
} // namespace ktmcore::serialization
