#include <ktmcore/serialization/message.hpp>
#include "test_support.hpp"

namespace {
using namespace ktmcore::serialization;

void scalar_messages() {
    const Schema schema{{"sample", {{"int", "text", "-", "bool", "date"},
                                    {{2, Value{std::string{"default"}}}}}}};
    const Object expected{{1, Value{std::int64_t{5}}}, {2, Value{std::string{"abc"}}},
                          {4, Value{true}}, {5, Value{std::int64_t{621355968000000000}}}};
    const Bytes wire{8,5,18,3,'a','b','c',32,1,42,0};
    require(decode_message(schema, "sample", wire) == expected, "typed field values");
    require(encode_message(schema, "sample", expected) == wire, "canonical order");
    const Bytes duplicate{8,1, 24,44, 8,5, 56,77};
    const Object defaults{{1, Value{std::int64_t{5}}}, {2, Value{std::string{"default"}}},
                          {4, Value{false}}, {5, Value{std::int64_t{0}}}};
    require(decode_message(schema, "sample", duplicate) == defaults, "defaults and duplicate tag");
    require(!decode_message(schema, "sample", duplicate, {1,2}), "required tag was missing");
    require(!decode_message(schema, "unknown", wire), "unknown message");
    require(!decode_message(schema, "sample", Bytes{10,0}), "wire type mismatch");
    require(!decode_message(schema, "sample", Bytes{42,2,16,15}), "invalid special date");
    const Object loose{{1, Value{5.9}}, {2, Value{std::string{"abc"}}}, {4, Value{std::int64_t{3}}},
                       {5, Value{std::int64_t{621355968000000000}}}};
    require(encode_message(schema, "sample", loose) == wire, "numbers convert to the field type");
    require(encode_message(schema, "sample", {{1, Value{-0.5}}}) == Bytes{8,0}, "a fraction is not omitted");
    require(encode_message(schema, "sample", {{1, Value{0.0}}}) == Bytes{}, "zero is omitted");
    require(!encode_message(schema, "sample", {{1, Value{1e30}}}), "number outside the field range");
}

void nested_collections() {
    const Schema schema{{"record", {{"*int", "%text", "%*child", "child"}, {}}},
                        {"child", {{"int"}, {}}}};
    const Value zero{std::int64_t{0}};
    const Value one{std::int64_t{1}};
    const Value child{Object{{1, one}}};
    const Object values{{1, Value{List{zero,one}}},
                        {2, Value{Object{{5, Value{std::string{"a"}}}}}},
                        {3, Value{Object{{8, Value{List{child}}}, {4, Value{List{}}}}}},
                        {4, child}};
    const Bytes bytes{8,0,8,1, 18,5,8,5,18,1,'a', 26,6,8,8,18,2,8,1, 26,2,8,4, 34,2,8,1};
    require(encode_message(schema, "record", values) == bytes, "nested message wire order");
    require(decode_message(schema, "record", bytes) == values, "map of lists and empty list");
    require(!decode_message(schema, "record", Bytes{26,0}), "missing list key");
    require(!decode_message(schema, "record", Bytes{18,2,8,1}), "missing map value");
    require(!decode_message(schema, "record", Bytes{34,1,8}), "malformed child");
}

void direct_members() {
    const auto missing = encode_member(1, "text", Value{}, false, Value{});
    require(missing && missing->bytes.empty(), "null text must be omitted");
    const Value zero{std::int64_t{0}};
    const Value five{std::int64_t{5}};
    const auto omitted = encode_member(15, "int", five, true, five);
    require(omitted && omitted->bytes.empty() && omitted->size == 0, "non-zero fallback");
    const auto required = encode_member(16, "int", zero, false, zero);
    require(required && required->bytes == Bytes{128,1,0} && required->size == 3 &&
            required->payload == 1, "required zero");
    const auto wide = encode_member(2048, "long", five, true, zero);
    require(wide && wide->size == 3 && wide->bytes.size() == 4, "legacy two-byte tag estimate");
    const auto empty = encode_member(1, "text", Value{std::string{}}, true, Value{std::string{}});
    require(empty && empty->bytes == Bytes{10,0}, "empty text");
    const std::vector<std::int32_t> values{0, 3, -1};
    const Bytes wire{16,3,24,255,255,255,255,255,255,255,255,255,1};
    require(encode_direct(values) == wire, "direct request");
    require(decode_direct(wire, 3) == values, "direct response");
    for (const auto& bad : std::vector<Bytes>{{0}, {32,1}, {10,0}, {8,128}, {8,128,128,128,128,16}}) {
        require(!decode_direct(bad, 3), "illegal direct member");
    }
}

void sdk_fields() {
    require(has_deflate_header(Bytes{0x78,0x9c,1}), "zlib header");
    require(!has_deflate_header(Bytes{0x78,0x9d,1}) && !has_deflate_header(Bytes{0x78,0x9c}),
            "invalid zlib header");
    const Bytes data{8,1, 18,2,97,98, 29,0,0,0,0, 8,2};
    const Object expected{{1, Value{std::int64_t{2}}}, {2, Value{Bytes{97,98}}}};
    require(decode_fields(data) == expected, "take last value and ignore fixed fields");
    require(!decode_fields(Bytes{8,1,16}), "no partial results on malformed input");
}
} // namespace

int main() {
    scalar_messages();
    nested_collections();
    direct_members();
    sdk_fields();
}
