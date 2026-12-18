#include <ktmcore/state/inventory.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Attribute a{7,{INT32_MIN,0,INT32_MAX}},b{9,{0,0,0}};
    require(!different(a,b) && !same(a,b) && same({},{}),"distinct ids");
    require(!combine(a,'/',-1) && !combine(a,'/',0) && !combine(a,'+',b),"invalid operations");
    for (char op:{'+','-','*','/'}) for (int scalar:{-7,-1,0,1,7,INT32_MAX}) {
        auto r=combine(a,op,scalar);
        if (argc>1) {
            if (!r) std::cout<<"none\n";
            else std::cout<<r->values[0]<<" "<<r->values[1]<<" "<<r->values[2]<<"\n";
        }
    }
    Inventory inv;
    inv.load({{{1,{int64_t{1}}},{2,{int64_t{4}}},{3,{int64_t{0}}},{9,{int64_t{1}}}},
              {{1,{int64_t{2}}},{2,{int64_t{4}}},{3,{int64_t{0}}},{9,{int64_t{3}}}},
              {{1,{int64_t{3}}},{2,{int64_t{4}}},{3,{int64_t{-1}}},{9,{int64_t{2}}},{11,{int64_t{5}}}}});
    require(inv.worn.at(0)==1 && inv.first(0)==0 && inv.slots.at(5)==2 && inv.has(4) && inv.count(4)==6,"indexes");
    ItemInfo info;
    info.equipment=true;
    info.detail=4;
    info.requirements={{1,1},{5,30},{6,2},{7,4},{8,1}};
    ItemContext context{1,30,2,4,1,true};
    require(eligible(info,context) && !eligible(info,{}),"requirements");
    auto cell=decorate(inv.entries.back(),info,context,19);
    require(!cell.blocked && cell.snapshot.position==107 && cell.actions.size()==4 && cell.tier==4,"choices");
    for (int level=1;level<=12;level++) for (int flags=0;flags<8;++flags) {
        info.level=level;
        info.artifact=flags&1;
        info.id=(flags&2)?1:2;
        info.binding=(flags&4)?3:0;
        inv.refined={1};
        if (argc>1) std::cout<<inv.limit(info)<<" "<<can_sell(info,0)<<" "<<can_sell(info,1)<<"\n";
    }
    require(duration(3600)=="< 1h" && duration(3601)=="1h" && duration(86400)=="1d","duration");
}
