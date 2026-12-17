#pragma once
#include <ktmcore/gameplay/feedback.hpp>
#include <ktmcore/gameplay/spells.hpp>
#include <unordered_set>

namespace ktmcore::gameplay {
struct CombatSkills {
    const Spells& book;
    School school{};
    std::span<const Learned> learned{};
    bool learned_loaded = true;
    std::array<std::int64_t,3> bars{};
    std::int64_t now{};
};
struct PartyMember {
    ActorId id{};
    std::int64_t hp{}, maximum{};
    std::string name;
};
struct PatientState {
    Position point{};
    std::int64_t hp{};
    std::optional<bool> dead;
};
struct Healing {
    ActorId role{};
    bool grouped{}, heal{}, revive{};
    int threshold{};
    std::int64_t maximum{};
    Position hero{};
    std::vector<PartyMember> members;
    std::unordered_map<ActorId,PatientState> players;
    std::unordered_set<int> effects;
    std::optional<std::unordered_set<int>> server_effects;
};
struct Patient { ActorId target; std::string notice; };
struct SupportCast { int id; ActorId target; };

class Aid {
public:
    static constexpr int heal = 98, revive = 110;
    std::vector<std::string> drain();
    static bool low(std::int64_t hp, std::int64_t limit, int threshold);
    static std::vector<Patient> patients(int id, const Healing& party, std::int64_t hp);
    static ActorId recipient(int id, const Healing& party, std::int64_t hp);
    static bool has_buff(int id, const Healing& party);
    static const Skill* available(const Learned& row, const CombatSkills& data);
    std::optional<SupportCast> select(std::int64_t now, const CombatSkills& data,
                                      const Healing* party, bool ready = true, bool pk_enemy = false);
    // When the next heal or revive check and the next self buff check run.
    [[nodiscard]] std::int64_t healer_at() const { return healer_at_; }
    [[nodiscard]] std::int64_t positive_at() const { return positive_at_; }
private:
    std::int64_t healer_at_{}, positive_at_{};
    std::vector<std::string> notices_;
};

struct BeforeAttack {
    bool wait{}, dismount{};
    std::optional<Point> centre{};
    std::string notice{};
};

class CombatRun {
public:
    static constexpr int pk = 8;
    int mode{}, region = -1, fallback = -1, chosen = -1;
    bool training{};
    Position origin{};
    std::int64_t radius_check{}, return_at{}, pause_until{};
    void reset();
    void start(int fight, int map, Position point, std::int64_t now);
    void configure(std::span<const int> train, std::span<const int> duel, const CombatSkills& data);
    int select(bool versus_player, int main, const CombatSkills& data, bool combo);
    void used();
    BeforeAttack before_attack(std::int64_t now, bool horse, bool has_target,
                               Position position, std::optional<double> radius);
    BeforeAttack resume(std::int64_t now, int fight, int map, bool idle);
    // For hosts that keep the run between calls: skill use counts and the
    // configured training (0) and duel (1) skills.
    void restore(std::unordered_map<int,std::uint64_t> priority, std::array<std::vector<int>,2> slots);
    [[nodiscard]] const std::unordered_map<int,std::uint64_t>& priority() const { return priority_; }
    [[nodiscard]] const std::array<std::vector<int>,2>& slots() const { return slots_; }

private:
    std::unordered_map<int,std::uint64_t> priority_;
    std::array<std::vector<int>,2> slots_;
};
} // namespace ktmcore::gameplay
