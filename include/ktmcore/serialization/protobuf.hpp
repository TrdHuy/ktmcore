#pragma once

#include <ktmcore/serialization/bytes.hpp>
#include <optional>
#include <span>
#include <variant>

namespace ktmcore::serialization {
void append_varint(Bytes& output, std::uint64_t value);
[[nodiscard]] std::optional<std::uint64_t> read_varint(std::span<const std::uint8_t>& input);

// Each occurrence is independent. The schema layer decides defaults, required
// fields, repeated values and how to interpret length-delimited data.
struct ProtoField {
    std::uint32_t number;
    std::variant<std::uint64_t, double, Bytes, float> value;
    bool operator==(const ProtoField&) const = default;
};

[[nodiscard]] bool append_field(Bytes& output, const ProtoField& field);
// Read until input is empty. On error discard this message, including unread bytes.
[[nodiscard]] std::optional<ProtoField> read_field(std::span<const std::uint8_t>& input);

// protobuf-net DateTime uses a zigzag-encoded delta from the Unix epoch.
struct DateFields {
    std::uint64_t delta;
    std::uint32_t scale;
    bool operator==(const DateFields&) const = default;
};

[[nodiscard]] std::optional<DateFields> split_ticks(std::int64_t ticks);
[[nodiscard]] std::optional<std::int64_t> join_ticks(DateFields value);
} // namespace ktmcore::serialization
