#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
struct Hit {
    std::int64_t source, target, kind, amount, hp;
};

struct Presence {
    bool monster = false;
    bool peer = false;
    bool bot = false;
    bool resident = false;
};

enum class Target { none, local, monster, peer };

struct HitUpdate {
    bool show;
    bool taken;
    bool local;
    Target write;
};

[[nodiscard]] std::optional<HitUpdate> resolve_hit(Hit hit, std::int64_t local, Presence presence);

struct Buff {
    std::int64_t id, start, duration, level;
    std::optional<std::string> text;
};

struct Cooldown {
    std::int64_t id, start, duration;
};

[[nodiscard]] std::optional<Target> buff_target(std::int64_t id, std::int64_t local, Presence presence);
void apply_buff(std::vector<Buff>& buffs, Buff change, bool active, bool local);
[[nodiscard]] bool update_cooldown(std::span<Cooldown> skills, Cooldown change);
void reset_cooldowns(std::span<Cooldown> skills, std::string_view excluded);
} // namespace ktmcore::protocol
