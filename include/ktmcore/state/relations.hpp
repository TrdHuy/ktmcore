#pragma once
#include <ktmcore/serialization/message.hpp>
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace ktmcore::state {
using std::int64_t;
enum class Mode { peace, team, guild, all, moral, custom, server };
enum class Kind { neutral, enemy, danger };
struct Allegiance {
    Mode mode=Mode::peace;
    int64_t penalty=0, guild=0, family=0, server=0, camp=-1;
};
[[nodiscard]] Allegiance allegiance(const serialization::Object&);
struct Relation {
    Kind kind=Kind::neutral;
    bool enemy=false, attackable=false;
};
[[nodiscard]] bool camp_enemy(int64_t own,int64_t other,int64_t monster_type=-1);
[[nodiscard]] Relation relation(Allegiance me,Allegiance peer,bool allowed,bool challenged,bool teammate);
[[nodiscard]] bool alive(bool dead,int64_t hp,std::optional<int64_t> roster_hp);
struct Position { float x=0,y=0; };
struct Description {
    int64_t id=0,hp=0,maximum=0,picture=0,element=0,level=0;
    std::string name,school;
};
struct Peer : Description {
    Position record;
    std::optional<Position> actor;
    bool same_record=true;
    Relation relation;
};
[[nodiscard]] Description describe(const serialization::Object&,std::string school={},int64_t element=0);
struct Player {
    int64_t id;
    Position point;
    bool nearby,alive,attackable;
};
[[nodiscard]] std::optional<Player> nearest_enemy(Position,std::span<const Player>,bool allowed);
[[nodiscard]] std::optional<Player> candidate(Position,std::span<const Player>,int64_t target,
                                              bool allowed,bool training,bool revive);
struct Label : Description {
    Kind kind;
    std::size_t slot;
};
struct Rival : Description { float distance; };
class Nearby {
    std::array<std::optional<Label>,10> slots{};
public:
    [[nodiscard]] std::vector<Label> refresh(Position hero,std::span<const Peer> peers);
};
[[nodiscard]] std::vector<Rival> closest(Position hero,std::span<const Peer> peers);
} // namespace ktmcore::state
