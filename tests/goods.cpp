#include <ktmcore/state/goods.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
using namespace ktmcore::serialization;
static Object entry(int site) {
    Object e;
    for (int i=1;i<=15;i++) e.push_back({i,{int64_t(i)}});
    e[6].second.data=int64_t(site);
    e[8].second.data=std::string("14$20");
    return e;
}
int main(int argc,char**) {
    for (int from:{0,1}) for (int to:{0,1}) for (int action:{0,1,2,3,4,5,6}) for (int count:{0,3,8}) {
        Goods g;
        auto early=g.add(entry(from),false);
        require(!early.event && g.storage.rows(from).empty(),"defer before role");
        g.bind(1,{});
        require(g.storage.rows(from).size()==1,"replay on bind");
        g.snapshot();
        auto packet=encode_direct(std::array<std::int32_t,8>{0,action,2,-1,to,count,6,1});
        auto outcome=g.delta(packet,true);
        if (argc>1) std::cout<<g.storage.rows(0).size()<<" "<<g.storage.rows(1).size()<<" "
            <<g.snapshot().changed<<" "<<outcome.bag<<" "<<outcome.hint<<"\n";
    }
    Goods g;
    g.bind(1,{});
    auto add=g.add(entry(1),true);
    require(add.hint && !add.bag && g.snapshot().changed && !g.snapshot().changed,"hint only");
    require(!g.add(entry(1),true).event && !g.delta(Bytes{1,2},true).event,"duplicate and truncated");
    require(g.balance(764,"1:20") && g.silver==20 && !g.balance(764,"1:bad"),"silver");
    require(g.balance(762,"1:-1")==-1 && g.silver==20,"notice");
    Schema schema{{"items",{{"*row"},{{1,Value{List{}}}}}},{"row",{{"int"},{}}}};
    require(g.reload(206,{},schema,true).reload && g.snapshot().opening && !g.snapshot().opening,"opening");
    require(g.reload(237,{},schema,true).bag && !g.reload(237,Bytes{10,2,8},schema,true).bag,"atomic bag");
}
