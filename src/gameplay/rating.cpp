#include <ktmcore/gameplay/rating.hpp>
#include <charconv>
#include <cmath>
#include <limits>

namespace ktmcore::gameplay {
namespace {
// int.Parse with NumberStyles.Integer: white space U+0009..U+000D and U+0020
// may surround the number.
std::optional<int> parse(std::string_view field) {
    constexpr std::string_view white = "\t\n\v\f\r ";
    auto first = field.find_first_not_of(white);
    if (first == field.npos) return {};
    field = field.substr(first,field.find_last_not_of(white)-first+1);
    if (field.starts_with('+')) {
        field.remove_prefix(1);
        if (field.starts_with('-')) return {};
    }
    if (field.empty()) return {};
    int value{};
    auto end = field.data()+field.size();
    auto parsed = std::from_chars(field.data(),end,value);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return {};
    return value;
}
}
const GearRule* Rating::modifier(const MagicProperty& prop) const {
    auto it = modifiers.find({prop.name,prop.level});
    return it == modifiers.end() ? nullptr : &it->second;
}
std::string Rating::suffix(std::span<const MagicProperty> rows) const {
    int order = -1;
    std::string result;
    for (auto& prop : rows) {
        if (prop.name.empty() || prop.index <= order) continue;
        if (auto rule = modifier(prop)) {
            order = prop.index;
            result = rule->suffix;
        }
    }
    return result;
}
std::string Rating::label(const ItemSpec& item, std::int64_t forge, bool enhance) const {
    auto result = item.record.name;
    auto last = suffix(item.hidden);
    if (last.empty()) last = suffix(item.green);
    if (!last.empty()) result += " - "+last;
    if (item.record.equipment && enhance && item.detail <= 11)
        result += forge > 0 ? " +"+std::to_string(forge) : " - Chưa cường hóa";
    return result;
}
double Rating::adjusted(const ItemSpec& item, std::int64_t forge) const {
    double total = item.value;
    std::vector<std::pair<const MagicProperty*,double>> amounts;
    int position = 0;
    for (auto list : {&item.green,&item.hidden}) {
        for (auto& prop : *list) {
            ++position;
            auto rule = modifier(prop);
            if (!rule) continue;
            double rate = positions.contains(position) ? positions.at(position) : 10000;
            double value = std::floor(rate/100*rule->value);
            amounts.emplace_back(&prop,value);
            total += value;
        }
    }
    for (auto [source,first] : amounts) {
        auto index = sources.find(source->name);
        if (index == sources.end() || index->second < 0) continue;
        auto key = std::size_t(index->second);
        for (auto [target,second] : amounts) {
            auto table = destinations.find(target->name);
            if (table == destinations.end() || key >= table->second.size()) continue;
            double rate = (std::sqrt(table->second[key])/10-1)*source->level*target->level/400;
            total += std::floor((first+second)*rate);
        }
    }
    double type = types.contains(item.detail) ? types.at(item.detail) : 0;
    double level = levels.contains(item.level) ? levels.at(item.level) : 0;
    double addition = 0;
    for (auto [times,value] : enhancements)
        if (times >= 0 && times <= forge) addition += value;
    total = std::floor(total/100*level);
    return std::floor(total/100*type)+std::floor(addition/100*type);
}
std::optional<StarScore> Rating::calculate(const ItemSpec& item, std::int64_t forge, const ItemParams& params) const {
    double total = item.value;
    if (item.detail <= 11) total = adjusted(item,forge);
    else if (item.detail == 16) {
        for (int key : {0,1}) {
            if (!params.contains(key)) break;
            std::string_view pair = params.at(key);
            auto split = pair.find('|');
            if (split == pair.npos) break;
            auto level = parse(pair.substr(0,split));
            pair.remove_prefix(split+1);
            if (!level || !parse(pair.substr(0,pair.find('|'))) || *level == std::numeric_limits<int>::min()) break;
            auto row = signet_levels.find(*level-1);
            if (row == signet_levels.end()) break;
            total += row->second;
        }
    }
    int units = 0;
    for (auto& row : thresholds)
        if (row.detail == item.detail && row.minimum.contains(item.level) && total >= row.minimum.at(item.level))
            units = row.units;
    if (!stars.contains(units)) return {};
    auto score = stars.at(units);
    score.value = total;
    return score;
}
std::string Rating::wealth_text(std::int64_t points) {
    double single = float(double(float(points))/10000);
    double render = single;
    for (double place : {1.,10.,100.,1000.}) {
        double exact = single*place;
        double nearest = std::round(exact);
        if (std::abs(exact-nearest) == .5 && std::fmod(nearest,2) != 0) nearest = 2*exact-nearest;
        double candidate = nearest/place;
        if (float(candidate) == single) {
            render = candidate;
            break;
        }
    }
    char buffer[40];
    return {buffer,std::to_chars(buffer,buffer+sizeof(buffer),render,std::chars_format::fixed,4).ptr};
}
std::string Rating::score_color(const std::optional<StarScore>& score) {
    static const std::map<std::string,std::string> colors{
        {"green","78ff1f"},{"blue","14a9ff"},{"purple","d82efa"},{"orange","ff8e3d"},{"yellow","fffb29"}};
    if (!score) return "78ff1f";
    return colors.contains(score->name_color) ? colors.at(score->name_color) : "ffffff";
}
std::string Rating::color(const ItemSpec& item, std::int64_t forge, const ItemParams& params) const {
    return item.record.equipment ? score_color(calculate(item,forge,params)) : "ffffff";
}
StallEntries StallItems::listings(std::span<StallEntry> rows, const std::map<ItemId,std::int64_t>& prices) {
    StallEntries result;
    std::map<ItemId,std::size_t> offsets;
    for (auto& row : rows) {
        if (!prices.contains(row.id)) continue;
        row.price = prices.at(row.id);
        auto [it,inserted] = offsets.emplace(row.id,result.size());
        if (inserted) result.push_back(row);
        else result[it->second] = row;
    }
    return result;
}
StallEntries StallItems::decorate(std::span<const StallEntry> rows, const ItemSpecs& items, const Rating& rating) {
    StallEntries result;
    for (auto& row : rows) {
        auto& source = row.source;
        if (!items.contains(source.item.id)) continue;
        auto& item = items.at(source.item.id);
        auto& entry = result.emplace_back(row);
        entry.icon = item.record.icon;
        entry.name = rating.label(item,source.item.forge);
        if (item.record.equipment) {
            auto score = rating.calculate(item,source.item.forge,source.params);
            entry.color = Rating::score_color(score);
            entry.tier = equipment::tier(score ? score->units : 0);
        }
    }
    return result;
}
} // namespace ktmcore::gameplay
