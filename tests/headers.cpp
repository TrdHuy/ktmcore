#include <ktmcore/state/headers.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
int main(int argc,char**) {
    for (int64_t value:{-15000,-1,0,1,20,100,9999,10000,10001,100000000,100020003}) {
        auto cash=money(value);
        if (argc>1) std::cout<<percent(value,50)<<" "<<percent(value,0)<<" "<<cash<<'\n';
    }
    auto line=wallet(Gain::coins,10001);
    require(line.text=="Bạc +1 Vạn 1" && line.chat=="Nhận được 1 Vạn 1 Bạc","money message");
    require(wallet_label(Gain::gems,2)=="Đồng  2","label");
    const std::vector<double> levels{10,3,5,5,1};
    require(mantle(50000,levels)==2 && !mantle(9999,levels),"tiers");
    Entity role;
    role.set(16,50); role.set(17,100);
    role.set(18,70); role.set(19,0);
    role.fields.emplace_back(2,ktmcore::serialization::Value{std::string("name")});
    auto hp=header(role,{10,20},{0,0},2,{true,false,false,true});
    require(hp.name=="name" && hp.hp==50 && hp.mp==0 && hp.mp_sample==-1 && hp.point.y==-100,"leader");
    auto hidden=header(role,{10,20},{0,0},2,{false,false,false,false});
    require(hidden.name.empty() && hidden.hp==-1 && hidden.hp_sample==50 && hidden.mp==-1,"hidden");
}
