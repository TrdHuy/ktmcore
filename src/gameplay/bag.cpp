#include <ktmcore/gameplay/bag.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
Stock BagGrid::rows(BagRows goods, const BagCatalog& items) {
    std::map<std::int64_t,const BagItem*> indexed;
    std::vector<const BagItem*> unindexed;
    for (auto& row : goods) {
        const auto& item = row.item;
        if (item.slot >= 0 || item.site != 0 || item.count <= 0) continue;
        if (!row.indexed) unindexed.push_back(&row);
        else if (item.index >= 0) indexed[item.index] = &row;
    }
    Stock ordered;
    auto append = [&](const BagItem* row) {
        if (items.contains(row->item.id)) ordered.push_back(*row);
    };
    for (auto& [index,row] : indexed) append(row);
    for (auto row : unindexed) append(row);
    return ordered;
}

Stock BagGrid::stock(BagRows goods, const BagCatalog& items) {
    Stock result;
    std::unordered_map<ItemId,std::size_t> index;
    for (auto& row : rows(goods,items)) {
        auto [it, inserted] = index.try_emplace(row.item.db,result.size());
        if (inserted) result.push_back(std::move(row));
        else result[it->second] = std::move(row);
    }
    return result;
}

const BagItem* BagGrid::find(BagRows stock, ItemId db) {
    for (auto& row : stock) if (row.item.db == db) return &row;
    return nullptr;
}

ForgeKey ForgeSelection::key(const BagItem& row) {
    auto& i = row.item;
    return {i.db,i.id,i.index,i.count,i.binding,i.forge,row.params};
}

std::optional<ForgeSelection> ForgeSelection::snapshot(ItemId target, const Slots& slots,
                                                        BagRows stock, int kind) {
    ForgeSelection selection{kind,{}};
    if (auto row = BagGrid::find(stock,target)) selection.keys[-1] = key(*row);
    else if (target != -1) return {};
    for (auto [index,db] : slots) {
        auto row = BagGrid::find(stock,db);
        if (!row) return {};
        selection.keys[index] = key(*row);
    }
    return selection;
}

bool ForgeEvent::check(std::int64_t role, BagRows goods, const BagCatalog& items, ItemId target,
                       const ForgeSelection::Slots& slots, int kind) const {
    if (action == close) return true;
    if (owner != role) return false;
    auto live = BagGrid::stock(goods,items);
    if (action == add || action == remove) {
        auto db = action == add ? id : (index == -1 ? target : slots.contains(index) ? slots.at(index) : -1);
        auto row = BagGrid::find(live,db);
        return row && ForgeSelection::key(*row) == key;
    }
    if (action == submit) return selection && selection == ForgeSelection::snapshot(target,slots,live,kind);
    return true;
}

void Submission::open(SubmissionForm form, BagRows goods, const BagCatalog& records) {
    form_ = std::move(form);
    items_ = records;
    gear_ = form_.command == 50079;
    slots_.clear();
    equipment_.reset();
    sync(goods);
}

bool Submission::retain(BagItem& previous) {
    auto it = std::find_if(stock_.begin(),stock_.end(),[&](auto& row) {
        return row.item.db == previous.item.db && row.item.id == previous.item.id;
    });
    if (it == stock_.end()) return false;
    previous = std::move(*it);
    stock_.erase(it);
    return true;
}

void Submission::sync(BagRows goods) {
    stock_ = BagGrid::stock(goods,items_);
    if (equipment_ && !retain(*equipment_)) equipment_.reset();
    for (auto it = slots_.begin(); it != slots_.end();) {
        if (retain(it->second)) ++it;
        else it = slots_.erase(it);
    }
}

std::string Submission::put(ItemId db) {
    auto it = std::find_if(stock_.begin(),stock_.end(),[&](auto& row){ return row.item.db == db; });
    if (it == stock_.end()) return {};
    if (gear_ && items_.at(it->item.id).equipment) {
        if (equipment_) return "Hãy gỡ trang bị hiện tại xuống trước!";
        equipment_ = std::move(*it);
    } else {
        // The equipment form replaces slot zero, even if occupied.
        int slot = 0;
        if (!gear_) while (slot < 15 && slots_.contains(slot)) ++slot;
        if (slot == 15) return "Số lượng vật phẩm đặt vào đã tối đa, không thể đặt thêm!";
        slots_[slot] = std::move(*it);
    }
    stock_.erase(it);
    return {};
}

void Submission::remove(int key) {
    if (key == -1 && equipment_) {
        stock_.push_back(std::move(*equipment_));
        equipment_.reset();
    } else if (auto it = slots_.find(key); it != slots_.end()) {
        stock_.push_back(std::move(it->second));
        slots_.erase(it);
    }
}

SubmissionResult Submission::submit() const {
    if (gear_ && !equipment_) return {.warning="Hãy đặt vào trang bị!"};
    if ((!gear_ || form_.required) && slots_.empty()) return {.warning="Chưa đặt vào vật phẩm!"};
    SubmissionResult result{.command=form_.command,.tag=form_.tag,.gear=equipment_};
    for (auto& [slot,row] : slots_) result.rows.push_back(row);
    return result;
}

SubmissionCell Submission::cell(const BagItem& row, const std::unordered_set<std::string>& icons) const {
    auto& item = items_.at(row.item.id);
    std::string icon = item.icon;
    if (!icons.contains(icon)) icon = "Icon/EquipIcon1.unity3d/hoicham";
    if (!icons.contains(icon)) icon.clear();
    return {row,item.name,icon,item.equipment,!item.equipment && row.item.binding == 0,
            item.equipment ? row.strong : -1};
}

SubmissionView Submission::view(const std::unordered_set<std::string>& icons, int capacity) const {
    SubmissionView result{{},{},std::max(capacity,0),gear_,form_};
    for (auto& row : stock_) {
        auto index = row.indexed ? row.item.index : std::int64_t(result.bag.size());
        if (capacity >= 0 && index >= capacity) continue;
        result.bag[index] = cell(row,icons);
        result.capacity = std::max(result.capacity,index+1);
    }
    if (equipment_) result.placed[-1] = cell(*equipment_,icons);
    for (auto& [index,row] : slots_) result.placed[index] = cell(row,icons);
    return result;
}
} // namespace ktmcore::gameplay
