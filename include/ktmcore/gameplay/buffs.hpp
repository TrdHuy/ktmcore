#pragma once
#include <ktmcore/gameplay/effects.hpp>
#include <unordered_set>

namespace ktmcore::gameplay {
struct BuffDefinition {
    std::string name, description, summary, icon;
    bool aura{};
    int visual{};
};
using BuffCatalog = std::unordered_map<int,BuffDefinition>;
struct BuffEvent {
    int id{}, visual{};
    std::int64_t start{}, duration{};
    int level{}, op{};
    std::string attributes{};
};
struct BuffSlot {
    int id{}, level{};
    std::string name, description, icon, timer, attributes;
    bool timed{};
    std::int64_t end{};
    BuffEvent source;
};

class Buffs {
public:
    static constexpr int level_up = 100000, rank_up = 100001, target = 100002;
    std::unordered_map<int,std::int64_t> visuals;
    // Text templates reside in the host's symbol catalog.
    std::function<std::string(std::string_view,std::string_view)> describe;
    void reset();
    void receive(const BuffCatalog& catalog, BuffEvent event, std::int64_t now);
    void start(const BuffCatalog& catalog, std::optional<std::span<const BuffEvent>> entries,
               std::int64_t now);
    static std::string clock(std::int64_t seconds);
    std::vector<BuffSlot> visible(std::int64_t now);
    // Every live slot in display order, including those still waiting for
    // the initial refresh.
    [[nodiscard]] const std::vector<BuffSlot>& slots() const { return active_; }

private:
    std::vector<BuffSlot> active_;
    std::unordered_set<int> initial_;
    int refresh_frames_{};
};

struct Leader {
    Point grid{-1,-1};
    Position sample{};
    void reset();
    bool observe(Position point);
    static void restore_buffs(ActorId owner, const BuffCatalog& catalog,
                              std::optional<std::span<const BuffEvent>> entries,
                              std::int64_t now, double rate, Buffs& buffs, Effects& magic);
};
} // namespace ktmcore::gameplay
