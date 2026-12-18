#pragma once
#include <ktmcore/state/updates.hpp>
namespace ktmcore::state {
struct Posture {
    int64_t id,x,y,direction,action;
    bool flight,blink,monster;
    double duration;
};
[[nodiscard]] serialization::Object sit(int64_t x,int64_t y,int64_t direction,int64_t now);
[[nodiscard]] std::optional<Posture> posture(int command,const serialization::Object&,Character&,const Population&);
struct Mark { int64_t x,y,size; double seconds; };
[[nodiscard]] std::vector<Mark> marks(const serialization::Object&);
[[nodiscard]] std::vector<std::pair<int64_t,int64_t>> positions(std::string_view,const serialization::Object&);
[[nodiscard]] std::pair<int,int> reputation(int64_t value);
[[nodiscard]] std::optional<std::size_t> members(const serialization::Object&);
[[nodiscard]] std::string creator(const serialization::Object&);
using Query=std::pair<int,std::string>;
[[nodiscard]] std::optional<Query> lookup(std::string_view action,int64_t role,std::u32string_view name={},
                                          int64_t type=0,int64_t page=0);
[[nodiscard]] bool people(int command,const serialization::Object& decoded);
} // namespace ktmcore::state
