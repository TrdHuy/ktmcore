#pragma once
#include <ktmcore/gameplay/motion.hpp>

namespace ktmcore::gameplay {

struct Flight {
    Position point;
    double duration{};
    bool blink{}, dragged{};
};
struct Posture { int posture{}; Position point; int direction{}; };

class CharacterTravel {
public:
    static constexpr int walk = 2, run = 3, sit = 8;
    enum class TrailEvent { start, advance, clear };
    // Render resources stay with the scene. Forward only trail lifecycle events.
    std::function<void(TrailEvent,double)> on_trail;
    bool trail{}, waiting{}, finished{}, seated{}, flying{}, blink{}, dragged{};
    std::string sampled_pose, sampled_layer;
    int sampled_slot = -1;
    std::uint64_t playback{}, frames{};
    double next_frame{}, lift{}, duration = 1, elapsed{}, age{};
    Position start{}, destination{};

    void stop_trail();
    void reset_view();
    void cancel();
    bool receive(Flight event, Position point, Motion& motion, bool show_trail = false);
    bool receive(Posture event, Motion& motion);
    Position advance(Position point, Motion& motion, double dt, bool paused);
    std::string_view action() const;
    std::optional<int> sample(int pose_count, std::string_view key);

private:
    struct Pending { double time; Position point; int direction; };
    std::deque<Pending> pending_;
};
} // namespace ktmcore::gameplay
