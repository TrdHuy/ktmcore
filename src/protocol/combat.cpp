#include <ktmcore/protocol/combat.hpp>
#include "../text.hpp"
#include <set>

namespace ktmcore::protocol {
std::optional<HitUpdate> resolve_hit(Hit hit, std::int64_t local, Presence presence) {
    if (hit.kind == 0) return std::nullopt;
    const bool own_target = hit.target == local;
    const bool outgoing = hit.source == local;
    auto write = Target::none;
    if (own_target) {
        if (!outgoing) write = Target::local;
    } else if (presence.monster) write = Target::monster;
    else if (presence.peer) write = Target::peer;
    else if (!presence.bot) return std::nullopt;
    return HitUpdate{own_target || outgoing, !outgoing, own_target, write};
}

std::optional<Target> buff_target(std::int64_t id, std::int64_t local, Presence presence) {
    if (id == local) return Target::local;
    if (presence.peer) return Target::peer;
    if (presence.monster) return Target::monster;
    if (presence.bot || presence.resident) return Target::none;
    return std::nullopt;
}

void apply_buff(std::vector<Buff>& buffs, Buff change, bool active, bool local) {
    std::erase_if(buffs, [&](const Buff& buff) { return buff.id == change.id; });
    if (active) {
        if (!local) change.text.reset();
        buffs.push_back(std::move(change));
    }
}

bool update_cooldown(std::span<Cooldown> skills, Cooldown change) {
    for (auto& skill : skills) {
        if (skill.id != change.id) continue;
        skill = change;
        return true;
    }
    return false;
}

void reset_cooldowns(std::span<Cooldown> skills, std::string_view excluded) {
    std::set<std::int64_t> keep;
    for (auto token : split_fields(excluded)) {
        while (!token.empty() && static_cast<unsigned char>(token.front()) <= 32) token.remove_prefix(1);
        while (!token.empty() && static_cast<unsigned char>(token.back()) <= 32) token.remove_suffix(1);
        if (auto id = parse_integer(token)) keep.insert(*id);
    }
    for (auto& skill : skills) if (!keep.contains(skill.id)) skill.start = 0;
}
} // namespace ktmcore::protocol
