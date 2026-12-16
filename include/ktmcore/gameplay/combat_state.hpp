#pragma once
#include <ktmcore/gameplay/character_travel.hpp>

namespace ktmcore::gameplay {

namespace interval_ms {
inline constexpr int loop = 200, miss = 5000, buff = 10000, heal = 1000, medicine = 1000,
                     food = 2000, wine = 2000, missing = 5000, drop = 500, clear_drops = 60000,
                     camp = 2000, invite = 5000;
}

struct CastTiming {
    int action{};
    bool physical = true;
    int fixed_count = -1;
    bool independent{};
};

struct SkillTiming {
    std::int64_t regular = -1, independent = -1, action_end = -1;
    int speed{}, attack_speed{}, cast_speed{};
    static int window(int rate);
    void update(int attack, int cast, bool physical_route = true);
    void confirm(CastTiming skill, std::int64_t now);
    bool ready(std::int64_t now) const;
};

struct Color {
    float r = 1, g = 1, b = 1, a = 1;
    bool operator==(const Color&) const = default;
};

class Conditions {
public:
    enum Key { hurt = 2, stun = 6, root = 9, confusion = 13, shove = 14, pull = 15 };
    void remove(int key);
    bool active(int key) const;
    float duration(int key) const;
    [[nodiscard]] float elapsed(int key) const {
        return key >= 0 && std::size_t(key) < elapsed_.size() ? elapsed_[key] : 0;
    }
    bool move_allowed() const;
    bool action_allowed() const;
    bool steer_allowed() const;
    Color tint(float owner_alpha = 1) const;
    std::optional<Flight> change(int key, int op, double duration, Position target,
                                 Position point, Motion& motion);
    void advance(double dt);
    void refresh(double dt, bool due);
    bool stunned() const { return held_ ? shown_stun_ : active(stun); }

private:
    bool disabled() const;
    bool held_{}, shown_stun_{};
    Color shown_color_;
    std::array<float,26> durations_{}, elapsed_{};
    std::vector<int> slots_;
    std::vector<std::size_t> free_;
};
} // namespace ktmcore::gameplay
