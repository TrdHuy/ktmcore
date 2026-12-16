#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol::detail {
using namespace serialization;
using std::int64_t;
inline const Value* field(const Object& row, int tag) {
    for (const auto& [key,value] : row) if (key == tag) return &value;
    return nullptr;
}

inline const int64_t* number(const Object& row, int tag) {
    auto value = field(row,tag);
    return value ? std::get_if<int64_t>(&value->data) : nullptr;
}

inline void write(Object& row, int tag, Value value) {
    for (auto& [key,old] : row) {
        if (key == tag) {
            old = std::move(value);
            return;
        }
    }
    row.emplace_back(tag,std::move(value));
}
} // namespace
