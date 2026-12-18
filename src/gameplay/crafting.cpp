#include <ktmcore/gameplay/crafting.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
namespace {
void label(CraftChoices::Labels& labels, int key, const std::string& value) {
    for (auto& [id,text] : labels) {
        if (key != id) continue;
        text = value;
        return;
    }
    labels.emplace_back(key,value);
}
}
int recommended_element(int detail, int series) {
    constexpr std::array table{"","12345","12345","34251","25413","34251","53124",
                               "53124","25413","12345","41532","41532"};
    if (detail < 1 || detail > 11 || series < 1 || series > 5) return 0;
    return table[std::size_t(detail)][series-1]-'0';
}
std::string element_name(int element) {
    constexpr std::array names{"Vô","Kim","Mộc","Thủy","Hỏa","Thổ"};
    return names[element >= 1 && element <= 5 ? std::size_t(element) : 0];
}
std::string element_hue(int element) {
    constexpr std::array hues{"ffffff","ffff1a","00ff00","8abdff","ffac47","c8bcbc"};
    return hues[element >= 1 && element <= 5 ? std::size_t(element) : 0];
}
void Crafting::reset(int tab) {
    gene = tab;
    choose(-1);
}
void Crafting::choose(int group, int type, int rank) {
    category = group;
    kind = type;
    level = rank;
    selected = ready = false;
    if (category >= 0) displayed_skill = category;
}
int Crafting::rank() const {
    return skills.contains(category) ? skills.at(category).level : -1;
}
std::optional<CraftCard> Crafting::preview(ItemId id, int count) const {
    if (!items.contains(id)) return {};
    auto& part = items.at(id);
    CraftCard card;
    card.source.item = {-1,id,-1,0,0,count,0,-1};
    card.source.strong = 100;
    card.source.series = part.series;
    card.name = part.item.name;
    card.unbound = !part.item.equipment;
    if (part.series >= 1 && part.series <= 5) {
        int element = recommended_element(part.detail,part.series);
        card.element = "Hệ "+element_name(element);
        card.hue = element_hue(element);
    }
    return card;
}
Crafting::Components Crafting::components() const {
    Components result;
    if (!selected || !recipe) return result;
    for (auto& row : recipe->products)
        if (auto card = preview(row.item)) result.products.emplace_back(*card).rate = row.rate;
    for (auto& row : recipe->materials)
        if (auto card = preview(row.item,row.count)) result.materials.push_back(*card);
    return result;
}
CraftChoices Crafting::choices() const {
    CraftChoices result;
    result.gene = gene;
    for (auto& row : categories)
        if (row.gene == gene) label(result.categories,row.category,row.name);
    std::unordered_set<int> found;
    for (auto& row : recipes) {
        if (row.category != category) continue;
        found.insert(row.kind);
        if (row.kind != kind || row.level > rank()) continue;
        label(result.levels,row.level,"Cấp độ "+std::to_string(row.level));
        if (row.level != level || row.products.empty()) continue;
        if (auto card = preview(row.products[0].item)) {
            result.cards.emplace_back(*card).recipe = row.id;
            label(result.recipes,row.id,card->name);
        }
    }
    for (auto& [id,name] : descriptions)
        if (found.contains(id)) label(result.kinds,id,name);
    result.can_choose_kind = !found.empty();
    result.can_choose_level = kind >= 0 && !result.kinds.empty();
    return result;
}
void Crafting::select(int id) {
    ready = false;
    auto row = std::find_if(recipes.begin(),recipes.end(),[&](auto& r){return r.id == id;});
    if (row == recipes.end() || row->category != category || row->kind != kind || row->level != level ||
        row->level > rank() || row->products.empty() || !items.contains(row->products[0].item)) return;
    recipe = *row;
    selected = true;
    sufficient = energy[gene == 1 ? 1 : 0] >= recipe->cost;
    ready = sufficient && !pending;
}
std::int64_t Crafting::quantity(ItemId id) const {
    std::int64_t count = 0;
    for (auto& row : goods) if (row.item.id == id) count += row.item.count;
    return count;
}
Crafting::Request Crafting::request() {
    if (pending) return {};
    if (!recipe) {
        automatic = false;
        return {{},"Hãy chọn một sản phẩm chế!"};
    }
    if (!ready) return {};
    for (auto& material : recipe->materials) {
        if (items.contains(material.item) && quantity(material.item) < material.count) {
            automatic = false;
            return {{},"Số lượng "+items.at(material.item).item.name+" không đủ!"};
        }
    }
    pending = true;
    ready = false;
    return {recipe->id};
}
void Crafting::begin() {
    if (!recipe) return;
    percent = 0;
    elapsed = 0;
    duration = recipe->frames/18.;
}
void Crafting::advance(double delta) {
    if (duration < 0) return;
    elapsed += delta;
    percent = duration > 0 ? int(std::min(100.,100*elapsed/duration)) : 100;
    if (percent == 100) duration = -1;
}
void Crafting::finish() {
    pending = false;
    ready = true;
}
std::string Crafting::details() const {
    if (!selected || !recipe) return {};
    auto out = "Tiêu hao "+std::to_string(recipe->cost)+" · Kinh nghiệm +"+std::to_string(recipe->gain);
    for (auto row : recipe->products)
        if (items.contains(row.item))
            out += "\n"+items.at(row.item).item.name+" · "+std::to_string(row.rate)+"%";
    for (auto row : recipe->materials)
        if (items.contains(row.item))
            out += "\n"+items.at(row.item).item.name+" · "+std::to_string(quantity(row.item))+"/"+std::to_string(row.count);
    return out;
}
void Crafting::observe(Energy points, Stock inventory, Trades learned, std::span<const int> events) {
    energy = points;
    goods = std::move(inventory);
    skills = std::move(learned);
    for (int event : events) {
        if (event == 50058) begin();
        else if (event == 50059) finish();
    }
}
CraftStatus Crafting::status() const {
    auto points = gene == 1 ? "Tinh lực "+std::to_string(energy[1]) : "Hoạt lực "+std::to_string(energy[0]);
    auto skill = skills.contains(displayed_skill) ? skills.at(displayed_skill) : Trade{};
    int threshold = skill.level >= 0 && thresholds.contains(skill.level+1) ? thresholds.at(skill.level+1) : 0;
    points += " · Cấp "+(skill.level >= 0 ? std::to_string(skill.level) : "N/A");
    auto label = threshold > 0 ? std::to_string(skill.experience)+"/"+std::to_string(threshold) : "Cấp tối đa";
    if (skill.experience == -1) label = "N/A";
    return {points,points+" · Kinh nghiệm "+label,percent,skill.experience,threshold,
            selected && recipe ? recipe->cost : 0,selected && recipe ? recipe->gain : 0,
            selected,sufficient,pending,ready,automatic};
}
} // namespace ktmcore::gameplay
