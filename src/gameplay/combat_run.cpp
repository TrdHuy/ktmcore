#include <ktmcore/gameplay/combat_run.hpp>
#include <algorithm>
#include <utility>

namespace ktmcore::gameplay {
std::vector<std::string> Aid::drain() { return std::exchange(notices_,{}); }

bool Aid::low(std::int64_t hp, std::int64_t limit, int threshold) {
    auto scaled = std::int32_t(std::uint32_t(hp)*100u);
    return limit && scaled/limit < threshold;
}

std::vector<Patient> Aid::patients(int id, const Healing& party, std::int64_t hp) {
    if ((id == heal && !party.heal) || (id == revive && !party.revive)) return {};
    if (!party.grouped) {
        if (id == heal && low(hp,party.maximum,party.threshold))
            return {{party.role,"Tự buff máu cho bản thân"}};
        return {};
    }
    std::vector<Patient> result;
    for (const auto& member : party.members) {
        PatientState actor{party.hero,hp,{}};
        if (member.id != party.role) {
            auto it = party.players.find(member.id);
            if (it == party.players.end()) continue;
            actor = it->second;
        }
        auto distance = (party.hero-actor.point).length();
        bool dead = actor.dead.value_or(actor.hp <= 0);
        // Health comes from the party snapshot, death from the live actor.
        if (id == heal && !dead && low(member.hp,member.maximum,party.threshold)) {
            result.push_back({distance < 600 ? member.id : -1,
                              "Thực hiện buff máu cho đồng đội: " + member.name});
        } else if (id == revive && distance < 500 && (dead || actor.hp == 0)) {
            result.push_back({member.id,"Đã hồi sinh cho đồng đội: " + member.name});
        }
    }
    return result;
}

ActorId Aid::recipient(int id, const Healing& party, std::int64_t hp) {
    for (auto& patient : patients(id,party,hp))
        if (patient.target >= 0) return patient.target;
    return -1;
}

bool Aid::has_buff(int id, const Healing& party) {
    return (party.server_effects ? *party.server_effects : party.effects).contains(id);
}

const Skill* Aid::available(const Learned& row, const CombatSkills& data) {
    auto level = row.effective();
    if (!level || level > 100) return nullptr;
    auto def = data.book.skill(row.id);
    if (!def || !def->validate(data.school).empty()) return nullptr;
    return data.book.resources(*def,level,data.bars).empty() ? def : nullptr;
}

std::optional<SupportCast> Aid::select(std::int64_t now, const CombatSkills& data,
                                        const Healing* party, bool ready, bool pk_enemy) {
    if (!party || !data.learned_loaded) return {};
    std::optional<SupportCast> result;
    if (data.school.faction == 5 && now >= healer_at_) {
        healer_at_ = now + interval_ms::heal;
        for (const auto& row : data.learned) {
            if ((row.id != heal && row.id != revive) || !available(row,data)) continue;
            auto matches = patients(row.id,*party,data.bars[0]);
            for (auto& patient : matches) {
                notices_.push_back(std::move(patient.notice));
                if (!ready || result || patient.target < 0) continue;
                if (cooling(data.learned,row.id,data.now)) {
                    notices_.emplace_back("Kỹ năng đang trong trạng thái phục hồi!");
                    continue;
                }
                if (row.id == revive && pk_enemy) {
                    notices_.emplace_back("Không tìm thấy mục tiêu xung quanh!");
                    continue;
                }
                result = SupportCast{row.id,patient.target};
            }
            if (!matches.empty() && !party->grouped) break;
        }
    }
    if (now >= positive_at_) {
        positive_at_ = now + interval_ms::buff;
        if (ready && !result) {
            for (const auto& row : data.learned) {
                int id = row.id;
                if (id == heal || id == revive || id == 861 || id == 839 || has_buff(id,*party)) continue;
                auto def = data.book.skill(id);
                if (!def || def->type != 2 || (def->target != "self" && def->target != "team")) continue;
                if (!cooling(data.learned,id,data.now) && available(row,data)) return SupportCast{id,-1};
            }
        }
    }
    return result;
}

void CombatRun::reset() {
    mode = 0;
    region = -1;
    return_at = pause_until = 0;
    priority_.clear();
    for (auto& list : slots_) list.clear();
    fallback = chosen = -1;
}

void CombatRun::start(int fight, int map, Position point, std::int64_t now) {
    reset();
    mode = fight;
    training = fight != pk;
    region = map;
    origin = point;
    radius_check = now+10000;
}

void CombatRun::configure(std::span<const int> train, std::span<const int> duel, const CombatSkills& data) {
    for (bool versus_player : {false,true}) {
        auto& list = slots_[versus_player];
        list.clear();
        for (int id : versus_player ? duel : train) {
            auto def = data.book.skill(id);
            if (!def || !def->validate(data.school).empty()) continue;
            if (std::any_of(data.learned.begin(),data.learned.end(),
                            [id](auto& row){ return row.id == id && row.level > 0; })) {
                list.push_back(id);
                priority_[id] = 0;
            }
        }
    }
}

int CombatRun::select(bool versus_player, int main, const CombatSkills& data, bool combo) {
    chosen = -1;
    for (int id : slots_[versus_player]) {
        if (chosen != -1 && priority_.at(id) >= priority_.at(chosen)) continue;
        if (cooling(data.learned,id,data.now)) continue;
        auto row = learned_skill(data.learned,id);
        auto def = data.book.skill(id);
        if (!row || row->level <= 0 || !def || !data.book.resources(*def,row->effective(),data.bars).empty())
            continue;
        chosen = id;
        if (!combo) break;
    }
    // The main skill stays selected for the entire run after the first fallback.
    if (chosen == -1 && data.book.skill(main)) fallback = main;
    return fallback != -1 ? fallback : chosen;
}

void CombatRun::restore(std::unordered_map<int,std::uint64_t> priority,
                        std::array<std::vector<int>,2> slots) {
    priority_ = std::move(priority);
    slots_ = std::move(slots);
}

void CombatRun::used() {
    if (chosen != -1) ++priority_[chosen];
    chosen = -1;
}

BeforeAttack CombatRun::before_attack(std::int64_t now, bool horse, bool has_target,
                                      Position position, std::optional<double> radius) {
    if (now < pause_until) return {.wait=true};
    if (horse) {
        pause_until = now + 500;
        return {.dismount=true};
    }
    if (mode != pk && !has_target && now > radius_check) {
        radius_check = now+10000;
        if (radius && (origin-position).length() >= *radius) {
            return_at = now+interval_ms::loop;
            return {.wait=true};
        }
    }
    return {};
}

BeforeAttack CombatRun::resume(std::int64_t now, int fight, int map, bool idle) {
    if (!return_at) return {};
    if (!idle || mode != fight || map != region) {
        return_at = 0;
        return {};
    }
    if (now < return_at) return {.wait=true};
    return_at = 0;
    pause_until = now+interval_ms::loop;
    return {.centre=origin.truncate(),.notice="Quay về vị trí bãi vì chạy quá xa bán kinh đánh quái"};
}
} // namespace ktmcore::gameplay
