#include <ktmcore/gameplay/buffs.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
void Buffs::reset() {
    active_.clear();
    visuals.clear();
    initial_.clear();
    refresh_frames_ = 0;
}

void Buffs::receive(const BuffCatalog& catalog, BuffEvent event, std::int64_t now) {
    if (event.op != 0 && event.op != 1) return;
    auto erase = [&] {
        std::erase_if(active_,[&](const auto& slot){ return slot.id == event.id; });
    };
    if (initial_.erase(event.id)) erase();
    if (!event.op) {
        erase();
        visuals.erase(event.visual);
        return;
    }
    auto remaining = event.duration == -1 ? -1 : event.duration-now+event.start;
    if (event.visual > 0) visuals[event.visual] = remaining == -1 ? -1 : now+remaining;
    auto found = catalog.find(event.id);
    if (found == catalog.end()) return;
    auto duration = event.duration == -1 ? -1 : remaining/1000;
    if (duration <= 0 && duration != -1) {
        erase();
        return;
    }
    auto& skill = found->second;
    auto it = std::find_if(active_.begin(),active_.end(),[&](const auto& slot){ return slot.id == event.id; });
    if (it == active_.end()) {
        auto& slot = active_.emplace_back();
        slot.id = event.id;
        slot.level = event.level;
        slot.description = skill.description;
        slot.icon = skill.icon;
        slot.timed = !skill.aura;
        if (slot.timed) slot.timer = "15:20";
        it = std::prev(active_.end());
    }
    it->name = skill.name;
    it->attributes = describe ? describe(event.attributes,skill.summary) : event.attributes;
    it->end = duration == -1 ? -1 : now+duration*1000;
    it->source = std::move(event);
}

void Buffs::start(const BuffCatalog& catalog, std::optional<std::span<const BuffEvent>> entries,
                  std::int64_t now) {
    reset();
    if (!entries) return;
    for (auto event : *entries) {
        event.visual = 0;
        event.op = 1;
        receive(catalog,std::move(event),now);
    }
    for (auto& slot : active_) initial_.insert(slot.id);
    refresh_frames_ = 5;
}

std::string Buffs::clock(std::int64_t seconds) {
    if (seconds >= 86400) return std::to_string(seconds/86400)+" ngày";
    if (seconds >= 3600) return std::to_string(seconds/3600)+" giờ";
    return std::to_string(seconds/60)+(seconds%60 < 10 ? ":0" : ":")+std::to_string(seconds%60);
}

std::vector<BuffSlot> Buffs::visible(std::int64_t now) {
    if (refresh_frames_ > 0) --refresh_frames_;
    else if (!initial_.empty()) {
        for (auto& slot : active_) {
            if (initial_.contains(slot.id) && slot.end != -1) {
                auto remaining = slot.source.start+slot.source.duration-now;
                slot.end = now+(remaining/1000)*1000;
            }
        }
        initial_.clear();
    }
    std::erase_if(visuals,[&](auto& entry){ return entry.second != -1 && now >= entry.second; });
    std::erase_if(active_,[&](auto& slot){ return slot.end != -1 && now >= slot.end; });
    std::vector<BuffSlot> result;
    for (auto& slot : active_) {
        if (initial_.contains(slot.id)) continue;
        if (slot.timed && slot.end != -1) slot.timer = clock((slot.end-now-1)/1000);
        result.push_back(slot);
    }
    return result;
}

void Leader::reset() {
    grid = {-1,-1};
    sample = {};
}

bool Leader::observe(Position point) {
    auto location = point.truncate();
    if (!location) return false;
    sample = Position::from(*location);
    Point current{int(sample.x/20),int(sample.y/20)};
    if (current == grid) return false;
    grid = current;
    return true;
}

void Leader::restore_buffs(ActorId owner, const BuffCatalog& catalog,
                           std::optional<std::span<const BuffEvent>> entries, std::int64_t now,
                           double rate, Buffs& buffs, Effects& magic) {
    magic.clear_owner(owner);
    buffs.start(catalog,entries,now);
    if (!entries) return;
    std::vector<VisualBuff> snapshot;
    std::unordered_map<int,int> effects;
    for (const auto& row : *entries) {
        if (!catalog.contains(row.id)) continue;
        effects[row.id] = catalog.at(row.id).visual;
        snapshot.push_back({row.id,row.start,row.duration});
    }
    magic.recover_buffs(owner,snapshot,effects,now,rate);
}
} // namespace ktmcore::gameplay
