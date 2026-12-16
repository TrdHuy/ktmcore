#include <ktmcore/state/inventory.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::state {
using serialization::Object;
namespace {
int64_t read(const Object& row,int tag) {
    auto n=protocol::detail::number(row,tag);
    return n?*n:0;
}
} // namespace
bool same(const Attr& a,const Attr& b) {
    if (!a || !b) return !a && !b;
    return a->id==b->id && a->values==b->values;
}
bool different(const Attr& a,const Attr& b) {
    if (!a || !b) return bool(a)!=bool(b);
    return a->id==b->id && a->values!=b->values;
}
Attr combine(const Attr& a,char op,const Attr& b) {
    if (!a || !b || a->id!=b->id) return {};
    Attribute result{a->id,{}};
    for (int i=0;i<3;++i) {
        int64_t x=a->values[i],y=b->values[i];
        switch(op) {
            case '+': result.values[i]=std::int32_t(x+y); break;
            case '-': result.values[i]=std::int32_t(x-y); break;
            case '*': result.values[i]=std::int32_t(x*y); break;
            case '/':
                if (!y || (x==INT32_MIN && y==-1)) return {};
                result.values[i]=std::int32_t(x/y);
                break;
            default: return {};
        }
    }
    return result;
}
Attr combine(const Attr& a,char op,std::int32_t b) {
    if (!a) return {};
    return combine(a,op,Attribute{a->id,{b,b,b}});
}
void Inventory::load(std::vector<Object> rows) {
    entries=std::move(rows);
    worn.clear();
    slots.clear();
    for (std::size_t i=0;i<entries.size();++i) {
        auto& row=entries[i];
        auto pos=read(row,3);
        if (pos>=0 && pos<=16) worn[pos]=i;
        else if (pos<0 && read(row,7)==0 && read(row,9)>0) slots[read(row,11)]=i;
    }
}
std::optional<std::size_t> Inventory::first(int64_t position) const {
    for (std::size_t i=0;i<entries.size();++i) if (read(entries[i],3)==position) return i;
    return {};
}
bool Inventory::has(int64_t item) const {
    for (auto& row:entries) if (read(row,2)==item && read(row,9)>0) return true;
    return false;
}
int64_t Inventory::count(int64_t item) const {
    std::uint64_t total=0;
    for (auto& row:entries) if (read(row,2)==item) total+=read(row,9);
    return int64_t(total);
}
int Inventory::limit(const ItemInfo& item) const {
    if (item.level<=3) return 4;
    if (item.level<=6) return 8;
    if (item.level<=8) return 12;
    if (item.level<=9) return 14;
    return item.artifact || refined.contains(item.id) ? 16 : 14;
}
bool can_sell(const ItemInfo& item,int64_t forge) {
    return item.binding<3 && !(item.equipment && forge>0);
}
bool eligible(const ItemInfo& item,const ItemContext& ctx) {
    if (!item.equipment) return false;
    for (auto [type,value]:item.requirements) {
        if ((type==1 && ctx.route!=value) || (type==5 && ctx.level<value) ||
            (type==6 && ctx.faction!=value) || (type==7 && ctx.element!=value) ||
            (type==8 && ctx.sex!=value)) return false;
    }
    return true;
}
Cell decorate(const Object& row,const ItemInfo& item,const ItemContext& ctx,int64_t units) {
    protocol::ItemCheck snapshot{read(row,1),read(row,2),read(row,9),read(row,10),read(row,11),{},{}};
    static constexpr int positions[]={3,3,3,1,7,8,6,4,2,0,5,9,10,11,12,13,14,15,16};
    if (item.equipment && item.detail>0 && item.detail<int64_t(std::size(positions)))
        snapshot.position=positions[item.detail]+(ctx.reserve?100:0);
    bool gear=item.equipment;
    auto tier=units<=11 ? 0 : std::min<int64_t>((units-11)/2,4);
    Cell cell{snapshot,gear,item.usable(),gear && !eligible(item,ctx),!gear && snapshot.binding!=1,
              gear?read(row,12):-1,gear?tier:0,{}};
    if (gear) cell.actions.push_back(BagAction::equip);
    else if (item.usable()) cell.actions.push_back(BagAction::use);
    if (snapshot.binding==0) cell.actions.push_back(BagAction::discard);
    if (snapshot.count>1) cell.actions.push_back(BagAction::split);
    cell.actions.push_back(BagAction::share);
    return cell;
}
std::string duration(int64_t seconds) {
    if (seconds<0) return {};
    if (seconds<=3600) return "< 1h";
    return seconds<86400 ? std::to_string(seconds/3600)+"h" : std::to_string(seconds/86400)+"d";
}
Object weapon(const Object& record,const std::set<int64_t>& catalog) {
    if (record.empty() || !catalog.contains(read(record,16))) return {};
    return {{2,{read(record,16)}},{4,{read(record,17)}},{13,{read(record,26)}},{9,{int64_t{1}}}};
}
} // namespace ktmcore::state
