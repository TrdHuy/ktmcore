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
} // namespace

int main() {
    scalar_messages();
    nested_collections();
}
