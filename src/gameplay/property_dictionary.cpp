#include <ktmcore/gameplay/property_dictionary.hpp>
#include "../text.hpp"
#include <cstdlib>
#include <utility>
#include <cmath>
#include <limits>

namespace ktmcore::gameplay {
namespace {
std::string_view trimmed(std::string_view text) {
    constexpr auto spaces = " \t\r\n\v\f";
    const auto start = text.find_first_not_of(spaces);
    if (start == text.npos) return {};
    return text.substr(start, text.find_last_not_of(spaces)-start+1);
}

template<class T> std::optional<T> integer_field(std::string_view field) {
    auto value = parse_integer(trimmed(field));
    if (!value || !std::in_range<T>(*value)) return {};
    return static_cast<T>(*value);
}

// The pinned client accepts decimal group separators before the fractional part.
template<class T> std::optional<T> decimal_field(std::string_view field) {
    field = trimmed(field);
    if (field.empty()) return {};
    std::string token;
    bool integral = true, digit = false;
    for (char c : field) {
        if (c == ',') {
            if (!integral || !digit) return {};
            continue;
        }
        if (c == '.' || c == 'e' || c == 'E') integral = false;
        if (c >= '0' && c <= '9') digit = true;
        if (c == 'x' || c == 'X' || c == '(') return {};
        token += c;
    }
    if (!digit) {
        auto name = std::string_view(token);
        if (name.starts_with('+') || name.starts_with('-')) name.remove_prefix(1);
        std::string lower(name);
        for (char& c : lower) if (c >= 'A' && c <= 'Z') c += 'a'-'A';
        if (lower != "nan" && lower != "infinity") return {};
    }
    char* end = nullptr;
    T value;
    if constexpr (std::is_same_v<T,float>) value = std::strtof(token.c_str(),&end);
    else value = std::strtod(token.c_str(),&end);
    if (end != token.data()+token.size()) return {};
    return value;
}
} // namespace

std::optional<PropertyDictionary> PropertyDictionary::from_portable_db_string(std::string_view input) {
    PropertyDictionary result;
    for (auto segment : split_fields(input,'|')) {
        const auto fields = split_fields(segment,'_');
        if (fields.size() != 5) continue;
        auto key = integer_field<Key>(fields[0]);
        auto type = integer_field<Key>(fields[1]);
        if (!key || !type) continue;
        const auto raw = fields[2];
        auto store = [&](auto value) { if (value) result.set(*key,*value); };
        switch (static_cast<PropertyType>(*type)) {
        case PropertyType::byte: store(integer_field<std::uint8_t>(raw)); break;
        case PropertyType::short_integer: store(integer_field<std::int16_t>(raw)); break;
        case PropertyType::integer: store(integer_field<std::int32_t>(raw)); break;
        case PropertyType::long_integer: store(integer_field<std::int64_t>(raw)); break;
        case PropertyType::single: store(decimal_field<float>(raw)); break;
        case PropertyType::real: store(decimal_field<double>(raw)); break;
        case PropertyType::text: result.set(*key,std::string(raw)); break;
        case PropertyType::modifier: {
            auto x = integer_field<int>(raw), y = integer_field<int>(fields[3]), z = integer_field<int>(fields[4]);
            if (x && y && z) result.set(*key,std::make_shared<Modifier>(Modifier{{*x,*y,*z}}));
            break;
        }
        default: break;
        }
    }
    if (!result.size()) return {};
    return result;
}

void PropertyDictionary::set(Key key, PropertyValue value) {
    if (std::holds_alternative<std::monostate>(value)) {
        remove(key);
        return;
    }
    auto [it,inserted] = indices.try_emplace(key,slots.size());
    if (!inserted) {
        slots[it->second].second = std::move(value);
    } else if (free_slots.empty()) {
        slots.emplace_back(key,std::move(value));
    } else {
        it->second = free_slots.back();
        free_slots.pop_back();
        slots[it->second] = {key,std::move(value)};
    }
}
void PropertyDictionary::remove(Key key) {
    if (auto it = indices.find(key); it != indices.end()) {
        free_slots.push_back(it->second);
        slots[it->second].second = std::monostate{};
        indices.erase(it);
    }
}
void PropertyDictionary::set_properties(const PropertyDictionary& source) {
    if (this == &source) return;
    for (const auto& [key,value] : source.slots)
        if (value.index()) set(key,value);
}
void PropertyDictionary::merge_properties(const PropertyDictionary& source, bool keep_existing) {
    if (keep_existing || this == &source) return;
    for (const auto& [key,value] : source.slots)
        if (value.index() && indices.contains(key)) set(key,value);
}

namespace {
constexpr std::string_view names[]{"Undefined","Byte","Short","Int32","Int64","Float","Double","String","KMagicAttrib"};

// Invariant general format uses the shortest digits and switches notation at
// exponent -5 or max_digits10. Fixed to_chars alone expands large round numbers.
template<class T> std::string number(T value) {
    if (std::isnan(value)) return "NaN";
    if (std::isinf(value)) return value < 0 ? "-Infinity" : "Infinity";
    char buf[64];
    auto end = std::to_chars(buf,buf+sizeof(buf),value,std::chars_format::scientific).ptr;
    std::string text(buf,end);
    auto e = text.find('e');
    int exponent{};
    std::from_chars(buf+e+2,end,exponent);
    if (text[e+1] == '-') exponent = -exponent;
    if (exponent < -4 || exponent >= std::numeric_limits<T>::max_digits10) {
        text[e] = 'E';
        return text;
    }
    const std::size_t sign = std::signbit(value) ? 1 : 0;
    text.resize(e);
    std::erase(text,'.');
    if (exponent < 0) return text.insert(sign,"0."+std::string(-exponent-1,'0'));
    auto point = sign+exponent+1;
    if (point < text.size()) text.insert(point,1,'.');
    else text.resize(point,'0');
    return text;
}
std::optional<std::string> render(const PropertyValue& value, PropertyType type, bool portable) {
    if (type == PropertyType::none) return "N/A";
    // The original diagnostic formatter unboxes a double even for a text key.
    if (type == PropertyType::text && !portable) type = PropertyType::real;
    if (value.index() != static_cast<std::size_t>(type)) return std::nullopt;
    return std::visit([portable](const auto& v) -> std::optional<std::string> {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T,ModifierRef>) {
            if (!v) return std::nullopt;
            const auto& [a,b,c] = v->values;
            const auto sep = portable ? "_" : ", ";
            auto triple = std::to_string(a)+sep+std::to_string(b)+sep+std::to_string(c);
            return portable ? triple : "{"+triple+"}";
        } else if constexpr (std::is_same_v<T,std::string>) return v;
        else if constexpr (std::is_integral_v<T>) return std::to_string(v);
        else if constexpr (std::is_floating_point_v<T>) return number(v);
        else return std::nullopt;
    },value);
}
}
std::optional<std::string> PropertyDictionary::format(const PropertyDefinitions& definitions, bool portable) const {
    std::string result;
    for (const auto& [key,value] : slots) {
        if (!value.index()) continue;
        auto it = definitions.find(key);
        if (it == definitions.end()) continue;
        const auto& [symbol,type] = it->second;
        auto text = render(value,type,portable);
        if (!text) return std::nullopt;
        auto code = static_cast<std::size_t>(type);
        if (portable) {
            if (!result.empty()) result += '|';
            result += std::to_string(key)+"_"+std::to_string(code)+"_"+*text;
            if (type != PropertyType::modifier) result += "_0_0";
        } else {
            result += "["+symbol+" ("+std::to_string(key)+") - ";
            result += names[code];
            result += "] = "+*text+", ";
        }
    }
    return result;
}
std::optional<std::string> PropertyDictionary::to_string(const PropertyDefinitions& definitions) const {
    return format(definitions,false);
}
std::optional<std::string> PropertyDictionary::to_portable_db_string(const PropertyDefinitions& definitions) const {
    return format(definitions,true);
}
}
