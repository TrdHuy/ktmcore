#pragma once
#include <ktmcore/gameplay/combat_state.hpp>

namespace ktmcore::gameplay {

using ActorId = std::int64_t;
using ActorPoints = std::unordered_map<ActorId,Position>;
struct HitEvent {
    ActorId target{};
    int kind{};
    std::int64_t amount{};
    bool show{}, taken{}, leader{}, monster{};
};

struct Label {
    enum Style { status, taken, critical, damage };
    Style style = status;
    Position point{}, screen{};
    bool leader{}, monster{}, number{};
    int lift{}, size = 30;
    std::string text;
    Color color{};
    std::int64_t start{};
};

class Hits {
public:
    void clear();
    void queue(HitEvent event, Position point);
    // Drop an actor's queued labels and its display interval.
    void forget(ActorId id);
    // Let every target show its next label on the following turn.
    void reset_intervals() { last_.clear(); }
    // Targets with queued labels, in the order they were first queued.
    [[nodiscard]] const std::vector<ActorId>& waiting() const { return order_; }
    // Targets still inside their display interval, ascending.
    [[nodiscard]] std::vector<ActorId> recent() const;
    const std::vector<Label>& advance(std::int64_t now, Position origin,
                                     std::optional<Position> hero = {},
                                     const ActorPoints& players = {}, const ActorPoints& monsters = {},
                                     const ActorPoints& fallen = {},
                                     std::optional<std::span<const ActorId>> turns = {});
private:
    std::array<int,4> active_{};
    std::unordered_map<ActorId,std::deque<Label>> pending_;
    std::vector<ActorId> order_;
    std::unordered_map<ActorId,std::int64_t> last_;
    std::vector<Label> flying_;
};

// A clip handle and frame index identify the texture and rectangle in the host.
struct EffectFrame {
    Position point{};
    std::int64_t clip{};
    int index{};
    bool ground{};
    Color tint{};
    Position sort_point(Position origin) const;
};

struct EffectState {
    double age{}, next_frame{}, sample_age{};
    float alpha = 1;
    int slot = -1;
    std::optional<bool> hidden;
    bool due(double dt);
    void terrain(Position point, double dt, std::span<const std::uint8_t> zones, int side);
    bool attached(double dt, bool hide, float owner_alpha);
    int sample(int count, bool looping, double dt, double duration = 1);
    EffectFrame frame(Position point, std::int64_t clip, int index, bool ground = false) const;
};
} // namespace ktmcore::gameplay
