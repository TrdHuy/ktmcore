#pragma once

#include <set>
#include <utility>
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

enum class DuelOp { invite, start, finish, mark, unmark, attack };
struct DuelNotice {
    std::int64_t id;
    std::string name;
};
struct DuelResult {
    std::int64_t winner, opponent;
};

class Duel {
public:
    std::optional<DuelNotice> receive(DuelOp op, std::string_view payload, std::int64_t local, bool playing);
    [[nodiscard]] static std::optional<std::string> request(std::int64_t id, std::optional<bool> accepted, bool nearby);
    [[nodiscard]] auto opponent() const { return opponent_; }
    [[nodiscard]] const auto& hostile() const { return hostile_; }
    [[nodiscard]] auto take_result() { return std::exchange(result_, std::nullopt); }
    [[nodiscard]] auto take_attackers() { return std::exchange(attackers_, {}); }

private:
    std::int64_t opponent_ = -1;
    std::set<std::int64_t> hostile_;
    std::optional<DuelResult> result_;
    std::vector<std::int64_t> attackers_;
};
} // namespace ktmcore::protocol
