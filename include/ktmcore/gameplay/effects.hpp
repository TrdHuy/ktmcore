#pragma once
#include <ktmcore/gameplay/feedback.hpp>
#include <map>

namespace ktmcore::gameplay {

struct ClipRequest {
    std::string key, phase, name;
    std::uint64_t epoch{};
    int id{}, direction{};
    bool busy{};
};
struct Clip {
    std::int64_t handle{};
    int count{};
    bool loop{}, ground{};
    int height = 10, lifetime{};
    std::string name, sound;
};
struct Projectile {
    std::int64_t uid{};
    int effect{};
    Position start{}, end{};
    ActorId target = -1;
    double speed{}, duration{};
    bool loop{};
    double delay{};
    bool ground{};
};
struct VisualBuff {
    int skill{};
    std::int64_t start{}, duration{};
};
struct Overlay { ActorId owner; EffectFrame frame; };

class Effects {
public:
    void clear();
    std::string request(int id, std::string_view phase, int direction);
    std::optional<ClipRequest> take();
    void complete(const ClipRequest& job, Clip clip,
                  std::optional<std::pair<std::string,Clip>> companion = {});
    void burst(int id, Position point, double delay, ActorId target, const ActorPoints& points,
               double rate, bool hidden);
    void remove(std::int64_t uid);
    void spawn(Projectile row, const ActorPoints& points, double rate, bool hidden);
    std::vector<EffectFrame> advance(double dt, const ActorPoints& points,
                                     std::span<const std::uint8_t> zones = {}, int side = 0);
    void monster_rank(ActorId owner, int kind, double rate);
    void aura(ActorId owner, int effect, std::int64_t start, std::int64_t duration,
              bool add, std::int64_t now, double rate);
    void duel(ActorId winner, ActorId opponent, ActorId local, const ActorPoints& players, double rate);
    // Advance wall time even when the owner has no display slot. Return
    // true only when this turn can remove the expired attachment.
    [[nodiscard]] static bool advance_aura_timer(double& remaining, double dt, bool dead, bool due);
    std::vector<Overlay> overlays(const ActorPoints& points, bool hidden, double dt,
                                  bool hide_cast = false,
                                  const std::unordered_map<ActorId,float>& owners = {},
                                  const ActorPoints& dead = {},
                                  std::optional<std::span<const ActorId>> turns = {});
    void cast(ActorId owner, int effect, std::string_view male, std::string_view female,
              int sex, double rate, bool hidden);
    void decorate(ActorId owner, int effect, double rate, bool monster = false);
    void clear_owner(ActorId owner);
    void recover_buffs(ActorId owner, std::span<const VisualBuff> buffs,
                       const std::unordered_map<int,int>& effects, std::int64_t now, double rate);
    const auto& sounds() const { return sounds_; }
    std::size_t flights() const { return motion_.size(); }
    std::size_t explosions() const { return bursts_.size(); }
    std::size_t attached() const { return auras_.size(); }

private:
    struct Animation : EffectState {
        bool first{};
        std::string key;
    };
    struct Explosion : Animation {
        int id{};
        double lived{}, delay{};
        std::optional<double> retire;
        ActorId target{};
        Position point{};
    };
    struct Moving : Animation {
        Projectile row;
        Position point{};
        int direction{};
        double lived{}, elapsed{};
        bool still{}, fading{};
        std::optional<std::int64_t> visible;
        int index{};
    };
    struct Aura : EffectState {
        ActorId owner{};
        int effect{};
        std::string key;
        double time = -1;
        bool restart{}, cast{}, monster{}, queued_monster{};
        std::optional<bool> queued;
        std::optional<double> duel_age;
    };
    std::unordered_map<std::string,Clip> clips_;
    std::map<std::string,std::string> sounds_;
    std::vector<std::string> voices_;
    std::vector<ClipRequest> pending_;
    std::vector<Explosion> bursts_;
    std::vector<Moving> motion_;
    std::vector<Aura> auras_;
    std::uint64_t epoch_{};
    double cleanup_{};

    bool pending(const std::string& key) const;
    void change(Moving& job, bool fading, int heading);
    bool move(Moving& job, double dt, const ActorPoints& points);
    bool play(Moving& job, double dt, std::vector<EffectFrame>& output);
    void cue(Animation& job, const Clip& clip, int slot);
    std::vector<Aura>::iterator find_aura(ActorId owner, int effect);
};
} // namespace ktmcore::gameplay
