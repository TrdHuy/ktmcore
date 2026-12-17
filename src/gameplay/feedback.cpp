#include <ktmcore/gameplay/feedback.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
void Hits::clear() {
    active_.fill(0);
    pending_.clear();
    order_.clear();
    last_.clear();
    flying_.clear();
}

void Hits::queue(HitEvent event, Position point) {
    if (!event.show || event.kind < 1 || event.kind > 5) return;
    Label row;
    row.point = point;
    row.leader = event.leader;
    row.monster = event.monster;
    row.number = event.kind >= 4;
    row.lift = event.monster ? 120 : 160;
    if (row.number) {
        row.text = std::to_string(event.amount);
        if (event.taken) {
            row.style = Label::taken;
            row.color = {1,0,.08880377f};
        } else if (event.kind == 5) {
            row.style = Label::critical;
            row.color = {.92993367f,1,0};
            row.size = 46;
        } else {
            row.style = Label::damage;
            row.color = {1,.7330102f,0};
            row.size = 36;
        }
    } else {
        constexpr const char* statuses[] = {"","Né","Hóa giải","Miễn dịch"};
        row.text = statuses[event.kind];
    }
    auto [it, inserted] = pending_.try_emplace(event.target);
    if (inserted) order_.push_back(event.target);
    it->second.push_back(std::move(row));
}

std::vector<ActorId> Hits::recent() const {
    std::vector<ActorId> ids;
    for (auto& entry : last_) ids.push_back(entry.first);
    std::ranges::sort(ids);
    return ids;
}

void Hits::forget(ActorId id) {
    pending_.erase(id);
    last_.erase(id);
    std::erase(order_,id);
}

const std::vector<Label>& Hits::advance(std::int64_t now, Position origin, std::optional<Position> hero,
                                        const ActorPoints& players, const ActorPoints& monsters,
                                        const ActorPoints& fallen, std::optional<std::span<const ActorId>> turns) {
    std::erase_if(last_,[now](const auto& entry){ return now-entry.second >= 100; });
    auto display = [&](ActorId id) {
        if (last_.contains(id) || !pending_.contains(id)) return;
        auto& queue = pending_.at(id);
        auto row = std::move(queue.front());
        queue.pop_front();
        last_[id] = now;
        if (queue.empty()) pending_.erase(id);
        // Even a dropped attempt consumes the target's 100 ms slot.
        if (active_[row.style] >= 500) return;
        ++active_[row.style];
        if (row.leader && hero) row.point = *hero;
        else if (row.monster) {
            if (monsters.contains(id)) row.point = monsters.at(id);
            else if (fallen.contains(id)) row.point = fallen.at(id);
        } else if (players.contains(id)) row.point = players.at(id);
        row.start = now;
        flying_.push_back(std::move(row));
    };
    if (turns) {
        // Missing targets may be created later in the same population snapshot.
        // Only discard their queues once the host has applied the snapshot.
        for (auto id : order_) {
            if (pending_.at(id).front().monster && !monsters.contains(id) && !fallen.contains(id))
                pending_.erase(id);
        }
        for (auto id : *turns) display(id);
    } else {
        for (auto id : order_) display(id);
    }
    std::erase_if(order_,[&](ActorId id){ return !pending_.contains(id); });
    std::erase_if(flying_,[&](const Label& row) {
        if (now-row.start < 1500) return false;
        --active_[row.style];
        return true;
    });
    for (auto& row : flying_) {
        row.screen = origin + Position{row.point.x,-row.point.y};
        row.screen.y -= float(row.lift + double(now-row.start)/15);
    }
    return flying_;
}

bool EffectState::due(double dt) {
    sample_age += dt;
    if (sample_age < .2 && std::abs(sample_age-.2) >= 1e-5) return false;
    sample_age = 0;
    return true;
}

void EffectState::terrain(Position point, double dt, std::span<const std::uint8_t> zones, int side) {
    if (!due(dt) || side <= 0 || zones.size() != std::uint64_t(side)*std::uint64_t(side)) return;
    auto cell = Position{point.x/20,point.y/20}.truncate();
    if (cell && cell->x >= 0 && cell->y >= 0 && cell->x < side && cell->y < side)
        alpha = (zones[std::size_t(cell->x)*side+cell->y]&1) ? .5f : 1.f;
}

bool EffectState::attached(double dt, bool hide, float owner_alpha) {
    if (!hidden) hidden = hide;
    if (due(dt)) {
        alpha = owner_alpha;
        if (*hidden && !hide) {
            age = 0;
            slot = -1;
        }
        hidden = hide;
    }
    return !*hidden;
}

int EffectState::sample(int count, bool looping, double dt, double duration) {
    if (count <= 0) return -1;
    if (slot < 0 || age+1e-6 >= next_frame) {
        if (slot+1 >= count && !looping) return -1;
        slot = slot+1 >= count ? -1 : slot+1;
        next_frame = age + duration/count;
    }
    age += dt;
    return slot < 0 ? count-1 : slot;
}

EffectFrame EffectState::frame(Position point, std::int64_t clip, int index, bool ground) const {
    return {point,clip,index,ground,{1,1,1,alpha}};
}

Position EffectFrame::sort_point(Position origin) const {
    auto result = origin + Position{point.x,-point.y};
    result.y = float(result.y + (ground ? -.09 : .09));
    return result;
}
} // namespace ktmcore::gameplay
