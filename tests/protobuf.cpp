#include <ktmcore/serialization/protobuf.hpp>
#include "test_support.hpp"

namespace {
using namespace ktmcore::serialization;

void varint_vectors() {
    for (const auto& [number, wire] : std::vector<std::pair<std::uint64_t, Bytes>>{
            {0, {0}}, {127, {127}}, {128, {128, 1}}, {300, {172, 2}},
            {UINT64_MAX, {255,255,255,255,255,255,255,255,255,1}},
            {UINT64_C(1) << 63, {128,128,128,128,128,128,128,128,128,1}}}) {
        Bytes data;
        append_varint(data, number);
        require(data == wire, "protobuf unsigned or negative int64 encoding");
        auto input = std::span(wire);
        require(read_varint(input) == number && input.empty(), "varint decode");
    }
    for (const auto& bad : std::vector<Bytes>{{}, {128}, {128,128,128,128,128,128,128,128,128,2},
                                              {128,128,128,128,128,128,128,128,128,128,0}}) {
        auto input = std::span(bad);
        require(!read_varint(input), "truncated or overflowing varint");
    }
}

void protobuf_field_stream() {
    const Bytes wire{8,150,1, 17,0,0,0,0,0,0,240,63, 26,2,0,255, 37,0,0,128,63,
                     8,0, 130,1,0};
    const std::vector<ProtoField> fields{{1, std::uint64_t{150}}, {2, 1.0}, {3, Bytes{0,255}},
                                          {4, 1.0f}, {1, std::uint64_t{0}}, {16, Bytes{}}};
    auto input = std::span(wire);
    Bytes encoded;
    for (const auto& field : fields) {
        require(read_field(input) == field, "fixed, repeated or length-delimited field");
        require(append_field(encoded, field), "valid field rejected");
    }
    require(input.empty() && encoded == wire, "field order or wire type");
    for (const auto& invalid : std::vector<Bytes>{{0}, {7}, {8}, {9,1}, {10,3,1}, {11},
             {12}, {13,0}, {14}, {15}, {128,128,128,128,16,0},
             {10,255,255,255,255,255,255,255,255,255,1}}) {
        auto bytes = std::span(invalid);
        require(!read_field(bytes), "invalid tag, type or size");
    }
    require(!append_field(encoded, {0, Bytes{}}), "zero field number");
    require(!append_field(encoded, {1u << 29, Bytes{}}), "field number overflow");
    require(encoded == wire, "invalid append altered the buffer");
}

void timestamp_fields() {
    constexpr std::int64_t epoch = 621355968000000000;
    constexpr std::int64_t last = 3155378975999999999;
    for (const auto& [ticks, expected] : std::vector<std::pair<std::int64_t, DateFields>>{
         {0, {1,15}}, {last, {2,15}}, {epoch, {0,0}}, {epoch + 864000000000, {2,0}},
         {epoch - 36000000000, {1,1}}, {epoch + 600000000, {2,2}},
         {epoch - 10000000, {1,3}}, {epoch + 30000, {6,4}}, {epoch - 2, {3,5}},
         {1, {1242711935999999997,5}}, {last - 1, {5068046015999999996,5}}}) {
        require(split_ticks(ticks) == expected, "date scale or zigzag");
        require(join_ticks(expected) == ticks, "date tick round trip");
    }
    for (auto fields : std::vector<DateFields>{{0,15}, {3,15}, {1,6}, {UINT64_MAX,5},
                                               {1242711936000000001,5}, {5068046016000000000,5}}) {
        require(!join_ticks(fields), "out-of-range date accepted");
    }
    require(!split_ticks(-1) && !split_ticks(last + 1), "date out of domain");
}
} // namespace

int main() {
    varint_vectors();
    protobuf_field_stream();
    timestamp_fields();
}
