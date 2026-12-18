#pragma once
#include <ktmcore/protocol/inventory.hpp>
#include <array>
#include <set>
namespace ktmcore::state {
using std::int64_t;
struct Attribute {
    int64_t id;
    std::array<std::int32_t,3> values,types{};
};
using Attr=std::optional<Attribute>;
[[nodiscard]] bool same(const Attr&,const Attr&);
[[nodiscard]] bool different(const Attr&,const Attr&);
[[nodiscard]] Attr combine(const Attr&,char op,const Attr&);
[[nodiscard]] Attr combine(const Attr&,char op,std::int32_t);
struct ItemInfo {
    int64_t id=0,binding=0,level=0,detail=0,kind=-1;
    bool equipment=false,medicine=false,script=false,artifact=false;
    std::vector<std::pair<int,int64_t>> requirements;
    [[nodiscard]] bool usable() const { return medicine || script; }
    [[nodiscard]] bool coupon() const { return kind>=1550 && kind<=1554; }
    [[nodiscard]] bool enhanceable() const { return detail>=1 && detail<=11; }
};
struct ItemContext {
    int64_t route=-1,level=0,faction=-1;
    std::optional<int64_t> element={};
    int64_t sex=-1;
    bool reserve=false;
};
struct Inventory {
    std::vector<serialization::Object> entries;
    std::map<int64_t,std::size_t> worn,slots;
    std::set<int64_t> refined;
    void load(std::vector<serialization::Object>);
    [[nodiscard]] std::optional<std::size_t> first(int64_t position) const;
    [[nodiscard]] bool has(int64_t item) const;
    [[nodiscard]] int64_t count(int64_t item) const;
    [[nodiscard]] int limit(const ItemInfo&) const;
};
enum class BagAction { equip,use,discard,split,share };
struct Cell {
    protocol::ItemCheck snapshot;
    bool equip,usable,blocked,unbound;
    int64_t strong,tier;
    std::vector<BagAction> actions;
};
[[nodiscard]] bool can_sell(const ItemInfo&,int64_t forge);
[[nodiscard]] bool eligible(const ItemInfo&,const ItemContext&);
[[nodiscard]] Cell decorate(const serialization::Object&,const ItemInfo&,const ItemContext&,int64_t units);
[[nodiscard]] std::string duration(int64_t seconds);
[[nodiscard]] serialization::Object weapon(const serialization::Object&,const std::set<int64_t>& catalog);
} // namespace ktmcore::state
