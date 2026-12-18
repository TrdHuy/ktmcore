#include <ktmcore/serialization/message.hpp>

#include <algorithm>

namespace ktmcore::serialization {
namespace {
using Kind = std::string_view;

const Value* lookup(const Object& values, std::int32_t key) {
    for (const auto& [index, value] : values) {
        if (index == key) return &value;
    }
    return nullptr;
}

Value default_value(Kind type) {
    if (type == "int" || type == "short" || type == "long" || type == "uint" || type == "date")
        return Value{std::int64_t{0}};
    if (type == "float" || type == "double") return Value{0.0};
    if (type == "bool") return Value{false};
    return {};
}

std::optional<Value> read_scalar(Kind type, const ProtoField& field) {
    if (auto n = std::get_if<std::uint64_t>(&field.value)) {
        if (type == "bool") return Value{*n != 0};
        if (type == "long") return Value{static_cast<std::int64_t>(*n)};
        if (type == "int") return Value{std::int64_t{static_cast<std::int32_t>(*n)}};
        if (type == "short") return Value{std::int64_t{static_cast<std::int16_t>(*n)}};
        if (type == "uint") return Value{std::int64_t{static_cast<std::uint32_t>(*n)}};
    } else if (auto f = std::get_if<float>(&field.value)) {
        if (type == "float") return Value{static_cast<double>(*f)};
    } else if (auto d = std::get_if<double>(&field.value)) {
        if (type == "double") return Value{*d};
    } else if (auto bytes = std::get_if<Bytes>(&field.value)) {
        if (type == "bytes") return Value{*bytes};
        if (type == "text") return Value{std::string(bytes->begin(), bytes->end())};
        if (type == "date") {
            DateFields date{};
            auto data = std::span(*bytes);
            while (!data.empty()) {
                auto part = read_field(data);
                if (!part) return std::nullopt;
                if (part->number > 2) continue;
                auto n = std::get_if<std::uint64_t>(&part->value);
                if (!n) return std::nullopt;
                if (part->number == 1) date.delta = *n;
                else date.scale = static_cast<std::uint32_t>(*n);
            }
            if (auto ticks = join_ticks(date)) return Value{*ticks};
        }
    }
    return std::nullopt;
}

// Script hosts pass any numeric type for a numeric field. Integers truncate
// toward zero, and omission looks at the value before that.
std::optional<Value> numeric(Kind type, const Value& value) {
    const auto* n = std::get_if<std::int64_t>(&value.data);
    const auto* b = std::get_if<bool>(&value.data);
    const auto* d = std::get_if<double>(&value.data);
    if (type == "float" || type == "double") {
        if (n) return Value{static_cast<double>(*n)};
        if (b) return Value{*b ? 1.0 : 0.0};
    } else if (type == "int" || type == "long" || type == "short" || type == "uint") {
        if (b) return Value{std::int64_t{*b}};
        if (d && *d >= -0x1p63 && *d < 0x1p63) return Value{static_cast<std::int64_t>(*d)};
    } else if (type == "bool") {
        if (n) return Value{*n != 0};
        if (d) return Value{*d != 0};
    }
    return std::nullopt;
}

bool write_scalar(Bytes& out, std::uint32_t number, Kind type, const Value& value, bool required) {
    if (auto converted = numeric(type, value)) {
        const auto* d = std::get_if<double>(&value.data);
        return write_scalar(out, number, type, *converted, required || (d && *d != 0));
    }
    if (auto n = std::get_if<std::int64_t>(&value.data)) {
        if (type == "date") {
            auto pair = split_ticks(*n);
            if (!pair) return false;
            Bytes data;
            if (pair->delta && !append_field(data, {1, pair->delta})) return false;
            if (pair->scale && !append_field(data, {2, std::uint64_t{pair->scale}})) return false;
            return append_field(out, {number, std::move(data)});
        }
        if (type != "int" && type != "long" && type != "short" && type != "uint") return false;
        return (!required && !*n) || append_field(out, {number, static_cast<std::uint64_t>(*n)});
    }
    if (auto b = std::get_if<bool>(&value.data); b && type == "bool") {
        return (!required && !*b) || append_field(out, {number, std::uint64_t{*b}});
    }
    if (auto d = std::get_if<double>(&value.data)) {
        if (type == "float") return (!required && !*d) || append_field(out, {number, static_cast<float>(*d)});
        if (type == "double") return (!required && !*d) || append_field(out, {number, *d});
    }
    if (auto text = std::get_if<std::string>(&value.data); text && type == "text")
        return append_field(out, {number, Bytes(text->begin(), text->end())});
    if (auto bytes = std::get_if<Bytes>(&value.data); bytes && type == "bytes")
        return append_field(out, {number, *bytes});
    return false;
}

struct Codec {
    const Schema& schema;
    unsigned depth;

    std::optional<Object> decode(Kind name, std::span<const std::uint8_t> data,
                                 std::vector<std::uint32_t> required = {}) const;
    std::optional<Bytes> encode(Kind name, const Object& values) const;

    bool read_into(Value& slot, Kind kind, const ProtoField& field) const {
        const bool repeat = kind.starts_with('*');
        if (repeat) kind.remove_prefix(1);
        std::optional<Value> value;
        if (schema.contains(kind)) {
            const auto* bytes = std::get_if<Bytes>(&field.value);
            if (!bytes) return false;
            auto object = Codec{schema, depth + 1}.decode(kind, *bytes);
            if (!object) return false;
            value = Value{std::move(*object)};
        } else {
            value = read_scalar(kind, field);
        }
        if (!value) return false;
        if (!repeat) {
            slot = std::move(*value);
            return true;
        }
        if (std::holds_alternative<std::monostate>(slot.data)) slot.data = List{};
        auto* list = std::get_if<List>(&slot.data);
        if (!list) return false;
        list->push_back(std::move(*value));
        return true;
    }

    bool read_entry(Value& slot, Kind kind, const ProtoField& field,
                    std::map<std::int32_t, std::size_t>& positions) const {
        const auto* bytes = std::get_if<Bytes>(&field.value);
        if (!bytes) return false;
        const bool repeat = kind.starts_with('*');
        bool has_key = false;
        std::int32_t key = 0;
        Value value;
        if (repeat) value.data = List{};
        auto data = std::span(*bytes);
        while (!data.empty()) {
            auto part = read_field(data);
            if (!part) return false;
            if (part->number == 1) {
                auto n = std::get_if<std::uint64_t>(&part->value);
                if (!n) return false;
                key = static_cast<std::int32_t>(*n);
                has_key = true;
            } else if (part->number == 2 && !read_into(value, kind, *part)) {
                return false;
            }
        }
        if ((repeat && !has_key) || std::holds_alternative<std::monostate>(value.data)) return false;
        if (std::holds_alternative<std::monostate>(slot.data)) slot.data = Object{};
        auto* entries = std::get_if<Object>(&slot.data);
        if (!entries) return false;
        if (positions.empty()) {
            for (std::size_t i = 0; i < entries->size(); ++i) positions.emplace((*entries)[i].first, i);
        }
        const auto [it, inserted] = positions.emplace(key, entries->size());
        if (inserted) entries->emplace_back(key, std::move(value));
        else (*entries)[it->second].second = std::move(value);
        return true;
    }

    bool write_value(Bytes& out, std::uint32_t number, Kind kind, const Value& value,
                     bool required) const {
        if (kind.starts_with('*')) {
            const auto* list = std::get_if<List>(&value.data);
            if (!list) return false;
            for (const auto& element : *list) {
                if (!write_value(out, number, kind.substr(1), element, true)) return false;
            }
            return true;
        }
        if (kind.starts_with('%')) {
            const auto* entries = std::get_if<Object>(&value.data);
            if (!entries) return false;
            for (const auto& [key, element] : *entries) {
                Bytes pair;
                if (!append_field(pair, {1, static_cast<std::uint64_t>(key)}) ||
                    !write_value(pair, 2, kind.substr(1), element, true) ||
                    !append_field(out, {number, std::move(pair)})) return false;
            }
            return true;
        }
        if (!schema.contains(kind)) return write_scalar(out, number, kind, value, required);
        const auto* child = std::get_if<Object>(&value.data);
        if (!child) return false;
        auto bytes = Codec{schema, depth + 1}.encode(kind, *child);
        return bytes && append_field(out, {number, std::move(*bytes)});
    }
};

std::optional<Object> Codec::decode(Kind name, std::span<const std::uint8_t> data,
                                    std::vector<std::uint32_t> required) const {
    if (depth > 64) return std::nullopt;
    const auto item = schema.find(name);
    if (item == schema.end()) return std::nullopt;
    const auto& [types, defaults] = item->second;
    List values(types.size());
    std::map<std::uint32_t, std::map<std::int32_t, std::size_t>> positions;
    for (std::size_t i = 0; i < types.size(); ++i) {
        const auto* initial = lookup(defaults, static_cast<std::int32_t>(i + 1));
        // An explicit default for a nested message initializes its own
        // fields too. An absent optional submessage remains null.
        if (initial && schema.contains(types[i])) {
            auto child = Codec{schema,depth+1}.decode(types[i],{},{});
            if (!child) return std::nullopt;
            values[i].data = std::move(*child);
        } else values[i] = initial ? *initial : default_value(types[i]);
    }
    while (!data.empty()) {
        auto field = read_field(data);
        if (!field) return std::nullopt;
        const auto i = field->number - 1;
        if (i >= types.size() || types[i] == "-") continue;
        std::erase(required, field->number);
        const Kind kind = types[i];
        if (kind.starts_with('%')) {
            if (!read_entry(values[i], kind.substr(1), *field, positions[i])) return std::nullopt;
        } else if (!read_into(values[i], kind, *field)) return std::nullopt;
    }
    if (!required.empty()) return std::nullopt;
    Object result;
    for (std::size_t i = 0; i < types.size(); ++i) {
        if (types[i] != "-") result.emplace_back(i + 1, std::move(values[i]));
    }
    return result;
}

std::optional<Bytes> Codec::encode(Kind name, const Object& values) const {
    if (depth > 64) return std::nullopt;
    const auto item = schema.find(name);
    if (item == schema.end()) return std::nullopt;
    Bytes out;
    const auto& types = item->second.types;
    for (std::size_t i = 0; i < types.size(); ++i) {
        if (types[i] == "-") continue;
        const auto number = static_cast<std::uint32_t>(i + 1);
        const auto* value = lookup(values, number);
        if (!value || std::holds_alternative<std::monostate>(value->data)) continue;
        if (!write_value(out, number, types[i], *value, false)) return std::nullopt;
    }
    return out;
}
} // namespace

std::optional<Object> decode_message(const Schema& schema, Kind name,
                                     std::span<const std::uint8_t> data,
                                     std::vector<std::uint32_t> required) {
    return Codec{schema, 0}.decode(name, data, std::move(required));
}

std::optional<Bytes> encode_message(const Schema& schema, Kind name, const Object& values) {
    return Codec{schema, 0}.encode(name, values);
}

std::optional<EncodedMember> encode_member(std::uint32_t number, Kind kind, const Value& value,
                                            bool omit, const Value& fallback) {
    if (std::holds_alternative<std::monostate>(value.data)) return EncodedMember{};
    if (kind != "text" && omit && value == fallback) return EncodedMember{};
    Bytes bytes;
    if (!write_scalar(bytes, number, kind, value, true)) return std::nullopt;
    auto input = std::span<const std::uint8_t>(bytes);
    if (!read_varint(input)) return std::nullopt;
    // The reference estimator budgets no more than two bytes for the field key.
    const auto payload = input.size();
    return EncodedMember{std::move(bytes), payload + (number <= 15 ? 1u : 2u), payload};
}

std::optional<std::vector<std::int32_t>> decode_direct(std::span<const std::uint8_t> data,
                                                       std::uint16_t width) {
    if (width == 0) return std::nullopt;
    std::vector<std::int32_t> result(width);
    while (!data.empty()) {
        auto key = read_varint(data);
        if (!key || (*key & 7) || *key == 0 || (*key >> 3) > width) return std::nullopt;
        auto number = read_varint(data);
        if (!number || (*number > UINT32_MAX && *number < static_cast<std::uint64_t>(INT32_MIN)))
            return std::nullopt;
        result[(*key >> 3) - 1] = static_cast<std::int32_t>(*number);
    }
    return result;
}

Bytes encode_direct(std::span<const std::int32_t> values) {
    Bytes output;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] == 0) continue;
        append_varint(output, (i + 1) << 3);
        append_varint(output, static_cast<std::uint64_t>(values[i]));
    }
    return output;
}

bool has_deflate_header(std::span<const std::uint8_t> data) {
    return data.size() > 2 && data[0] == 0x78 && ((data[0] << 8) + data[1]) % 31 == 0;
}

std::optional<Object> decode_fields(std::span<const std::uint8_t> data) {
    Object fields;
    std::map<std::uint32_t, std::size_t> positions;
    while (!data.empty()) {
        auto field = read_field(data);
        if (!field) return std::nullopt;
        Value value;
        if (auto n = std::get_if<std::uint64_t>(&field->value)) {
            value.data = static_cast<std::int64_t>(*n);
        } else if (auto bytes = std::get_if<Bytes>(&field->value)) {
            value.data = std::move(*bytes);
        } else continue;
        const auto [it, inserted] = positions.emplace(field->number, fields.size());
        if (inserted) fields.emplace_back(field->number, std::move(value));
        else fields[it->second].second = std::move(value);
    }
    return fields;
}
} // namespace ktmcore::serialization
