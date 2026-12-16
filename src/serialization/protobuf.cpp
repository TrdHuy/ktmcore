#include <ktmcore/serialization/protobuf.hpp>
#include <bit>

namespace ktmcore::serialization {
void append_varint(Bytes& output, std::uint64_t value) {
    while (value >= 128) {
        output.push_back(static_cast<std::uint8_t>(value | 0x80));
        value >>= 7;
    }
    output.push_back(static_cast<std::uint8_t>(value));
}

std::optional<std::uint64_t> read_varint(std::span<const std::uint8_t>& input) {
    for (std::uint64_t value = 0, shift = 0; shift < 64 && !input.empty(); shift += 7) {
        const auto byte = input.front();
        input = input.subspan(1);
        if (shift == 63 && byte > 1) return std::nullopt;
        value |= static_cast<std::uint64_t>(byte & 127) << shift;
        if (byte < 128) return value;
    }
    return std::nullopt;
}

namespace {
void append_fixed(Bytes& output, std::uint64_t bits, unsigned width) {
    for (unsigned i = 0; i < width; ++i) {
        output.push_back(static_cast<std::uint8_t>(bits >> (8 * i)));
    }
}
} // namespace

bool append_field(Bytes& output, const ProtoField& field) {
    if (field.number == 0 || field.number >= (1u << 29)) return false;
    const auto tag = field.number << 3;
    if (auto number = std::get_if<std::uint64_t>(&field.value)) {
        append_varint(output, tag);
        append_varint(output, *number);
    } else if (auto value = std::get_if<double>(&field.value)) {
        append_varint(output, tag | 1);
        append_fixed(output, std::bit_cast<std::uint64_t>(*value), 8);
    } else if (auto bytes = std::get_if<Bytes>(&field.value)) {
        append_varint(output, tag | 2);
        append_varint(output, bytes->size());
        output.insert(output.end(), bytes->begin(), bytes->end());
    } else {
        append_varint(output, tag | 5);
        append_fixed(output, std::bit_cast<std::uint32_t>(std::get<float>(field.value)), 4);
    }
    return true;
}

std::optional<ProtoField> read_field(std::span<const std::uint8_t>& input) {
    const auto tag = read_varint(input);
    if (!tag || *tag < 8 || *tag > UINT32_MAX) return std::nullopt;
    const auto number = static_cast<std::uint32_t>(*tag >> 3);
    const auto type = *tag & 7;
    switch (type) {
    case 0:
        if (auto value = read_varint(input)) return ProtoField{number, *value};
        return std::nullopt;
    case 1:
    case 5: {
        const unsigned width = type == 1 ? 8 : 4;
        if (input.size() < width) return std::nullopt;
        std::uint64_t bits = 0;
        for (unsigned i = 0; i < width; ++i) bits |= std::uint64_t{input[i]} << (8 * i);
        input = input.subspan(width);
        if (type == 1) return ProtoField{number, std::bit_cast<double>(bits)};
        return ProtoField{number, std::bit_cast<float>(static_cast<std::uint32_t>(bits))};
    }
    case 2: {
        const auto size = read_varint(input);
        if (!size || *size > input.size()) return std::nullopt;
        auto bytes = input.first(static_cast<std::size_t>(*size));
        input = input.subspan(bytes.size());
        return ProtoField{number, Bytes(bytes.begin(), bytes.end())};
    }
    default:
        return std::nullopt;
    }
}
} // namespace ktmcore::serialization
