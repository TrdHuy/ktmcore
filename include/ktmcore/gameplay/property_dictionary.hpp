#pragma once
#include <ktmcore/gameplay/spells.hpp>
#include <memory>
#include <string_view>
#include <type_traits>
#include <variant>

namespace ktmcore::gameplay {
// Wire codes are also the indices of the corresponding PropertyValue alternatives.
enum class PropertyType { none, byte, short_integer, integer, long_integer, single, real, text, modifier };
using ModifierRef = std::shared_ptr<Modifier>;
using PropertyValue = std::variant<std::monostate,std::uint8_t,std::int16_t,std::int32_t,
                                   std::int64_t,float,double,std::string,ModifierRef>;
struct PropertyDefinition {
    std::string symbol;
    PropertyType type{PropertyType::modifier};
};
using PropertyDefinitions = std::unordered_map<int,PropertyDefinition>;

// The typed dictionary is for property exchange, not for computing skill bonuses.
// Shared modifiers preserve identity on assignment, unlike spell display snapshots.
class PropertyDictionary {
public:
    using Key = std::int16_t;
    template<class T> T get(Key key, T fallback) const {
        const auto it = indices.find(key);
        if (it != indices.end()) {
            if (auto value = std::get_if<T>(&slots[it->second].second)) {
                if constexpr (std::is_same_v<T,ModifierRef>) {
                    if (!*value) return fallback;
                }
                return *value;
            }
        }
        return fallback;
    }
    std::size_t size() const { return indices.size(); }
    static std::optional<PropertyDictionary> from_portable_db_string(std::string_view input);
    void set(Key key, PropertyValue value);
    void remove(Key key);
    void set_properties(const PropertyDictionary& source);
    void merge_properties(const PropertyDictionary& source, bool keep_existing);

    // Empty string means no defined keys. nullopt reports an invalid source cast.
    std::optional<std::string> to_string(const PropertyDefinitions& definitions) const;
    std::optional<std::string> to_portable_db_string(const PropertyDefinitions& definitions) const;

private:
    // Enumeration follows slot order. Removed slots are reused newest first.
    std::vector<std::pair<Key,PropertyValue>> slots;
    std::vector<std::size_t> free_slots;
    std::unordered_map<Key,std::size_t> indices;
    std::optional<std::string> format(const PropertyDefinitions&, bool portable) const;
};
}
