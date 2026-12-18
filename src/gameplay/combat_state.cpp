#include <ktmcore/gameplay/combat_state.hpp>

#include <algorithm>
#include <limits>

namespace ktmcore::gameplay {
int SkillTiming::window(int rate) {
    static const auto windows = [] {
        std::array<int,101> result{};
        for (int i = 0; i <= 100; ++i) {
            // Preserve each Single rounding before the whole-ms comparison.
            volatile float scaled = (1.f - float(i)/100.f) * (0.8f-0.2f);
            result[i] = int(std::ceil((scaled + 0.2f)*1000.f));
        }
        return result;
    }();
    return windows[std::clamp(rate,0,100)];
}

void SkillTiming::update(int attack, int cast, bool physical_route) {
    attack_speed = attack;
    cast_speed = cast;
    speed = physical_route ? attack : cast;
}

void SkillTiming::confirm(CastTiming skill, std::int64_t now) {
    if (skill.action == 9 || skill.action == 11) {
        int rate = skill.physical ? attack_speed : cast_speed;
        int duration = 700 - 6*std::clamp(rate,0,100);
        if (skill.action == 9 && skill.fixed_count != -1) duration = 700;
        else if (skill.independent) duration = 200;
        action_end = std::min(now, std::numeric_limits<std::int64_t>::max()-duration) + duration;
    }
    (skill.independent ? independent : regular) = now;
}

bool SkillTiming::ready(std::int64_t now) const {
    if (independent >= 0 && (now < independent || now-independent < 100)) return false;
    return regular < 0 || (now >= regular && now-regular >= window(speed));
}

void Conditions::remove(int key) {
    if (!active(key)) return;
    durations_[key] = 0;
    auto it = std::find(slots_.begin(),slots_.end(),key);
    free_.push_back(std::size_t(it-slots_.begin()));
    *it = -1;
}

bool Conditions::active(int key) const { return duration(key) > 0; }

float Conditions::duration(int key) const {
    return key >= 0 && std::size_t(key) < durations_.size() ? durations_[key] : 0;
}

bool Conditions::disabled() const {
    return active(hurt) || active(stun) || active(10) || active(12) ||
           active(shove) || active(pull) || active(18);
}

bool Conditions::move_allowed() const { return !active(root) && !disabled(); }
bool Conditions::action_allowed() const { return !active(confusion) && !disabled(); }
bool Conditions::steer_allowed() const { return move_allowed() && !active(confusion); }

Color Conditions::tint(float owner_alpha) const {
    if (held_) return {shown_color_.r,shown_color_.g,shown_color_.b,owner_alpha};
    for (auto it = slots_.rbegin(); it != slots_.rend(); ++it) {
        switch (*it) {
            case 4:
            case 11: return {82/255.f,191/255.f,1,owner_alpha};
            case 5: return {1,162/255.f,41/255.f,owner_alpha};
            case 21: return {20/255.f,153/255.f,0,owner_alpha};
        }
    }
    return {1,1,1,owner_alpha};
}

std::optional<Flight> Conditions::change(int key, int op, double lifetime, Position target,
                                         Position point, Motion& motion) {
    if (key < 0 || std::size_t(key) >= durations_.size()) return {};
    if (op == 0) remove(key);
    if (op != 1 || !std::isfinite(lifetime)) return {};
    if (float(lifetime) <= 0) {
        remove(key);
        return {};
    }
    if (!active(key)) {
        if (free_.empty()) slots_.push_back(key);
        else {
            slots_[free_.back()] = key;
            free_.pop_back();
        }
    }
    durations_[key] = float(lifetime);
    elapsed_[key] = 0;
    if (!move_allowed()) motion.cancel();
    if ((key == pull || key == shove) && target != point)
        return Flight{target,lifetime,true,true};
    return {};
}

void Conditions::refresh(double dt, bool due) {
    held_ = !due;
    if (!due) return;
    advance(dt);
    shown_color_ = tint();
    shown_stun_ = active(stun);
}

void Conditions::advance(double dt) {
    for (int key : slots_) {
        if (key < 0) continue;
        elapsed_[key] += float(dt);
        if (elapsed_[key] >= durations_[key]) remove(key);
    }
}
} // namespace ktmcore::gameplay
