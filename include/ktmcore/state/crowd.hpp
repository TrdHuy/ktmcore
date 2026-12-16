#pragma once
#include <ktmcore/state/population.hpp>
#include <ktmcore/state/relations.hpp>
#include <compare>
namespace ktmcore::state {
struct ActorKey {
    UnitKind kind;
    int64_t id,resource,serial=0;
    auto operator<=>(const ActorKey&) const = default;
};
struct Visible { ActorKey actor; std::string clip; bool hidden=false; };
struct ClipRequest { std::string clip; std::uint64_t generation; };
class Crowd {
    struct Turn { int64_t next,direction; double duration; float elapsed=0; };
    std::map<int64_t,Turn> turns;
    std::map<int64_t,Position> residents;
    std::map<ActorKey,std::string> last;
    std::set<std::string> clips,unavailable;
    std::string pending;
    bool live=false;
    std::uint64_t generation=0;
    void orient_one(int64_t id,Position hero,int64_t now);
public:
    void reset(bool playing);
    void replace(const std::vector<Unit>& units);
    void turn_for(int64_t id,int64_t direction,int64_t now,int64_t delay);
    void watch(int64_t id,Position hero,int64_t now,double duration=10);
    void orient(Position hero,int64_t now);
    int64_t heading(const Unit&) const;
    void retire(ActorKey);
    [[nodiscard]] std::optional<ClipRequest> next(std::span<const Visible> items);
    bool complete(const ClipRequest&,bool loaded);
    [[nodiscard]] bool fallback(const std::string& key) const { return unavailable.contains(key); }
    [[nodiscard]] std::string previous(ActorKey) const;
};
} // namespace ktmcore::state
