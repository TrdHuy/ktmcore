#include <ktmcore/serialization/layouts.hpp>
#include "../text.hpp"
#include <set>

namespace ktmcore::serialization {
namespace {
bool scalar(std::string_view name) {
    constexpr std::string_view types[] = {
        "int","short","long","uint","float","double","date","bytes","text","bool"
    };
    for (auto type : types) if (name == type) return true;
    return false;
}
} // namespace

std::optional<Schema> build_schema(std::vector<Descriptor> descriptors) {
    Schema schema;
    for (auto& descriptor : descriptors) {
        auto& name = descriptor.name;
        if (name.empty() || name == "-" || scalar(name) || name.find_first_of("%* ") != std::string::npos)
            return {};
        auto [entry,unique] = schema.try_emplace(name);
        if (!unique) return {};
        auto& layout = entry->second;
        for (auto type : split_fields(descriptor.fields,' ')) layout.types.emplace_back(type);
        std::set<std::int32_t> seen;
        for (auto& [tag,value] : descriptor.defaults) {
            if (tag < 1 || static_cast<std::size_t>(tag) > layout.types.size() ||
                layout.types[tag-1] == "-" || !seen.insert(tag).second) return {};
        }
        layout.defaults = std::move(descriptor.defaults);
    }
    for (const auto& [name,layout] : schema) {
        for (std::string_view type : layout.types) {
            if (type == "-") continue;
            if (type.starts_with('%')) type.remove_prefix(1);
            if (type.starts_with('*')) type.remove_prefix(1);
            if (!scalar(type) && !schema.contains(type)) return {};
        }
    }
    return schema;
}
} // namespace ktmcore::serialization
