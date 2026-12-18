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
    // Storing an item: 174 clears the bag row, then 130 adds it at site 1.
    for (int from:{0,1}) {
        Goods store;
        require(!store.moved("1:2",true).event,"no role yet");
        store.bind(1,{});
        store.add(entry(from),true);
        store.snapshot();
        for (auto bad:{"","1","1:3","1:x","1:2:3"}) require(!store.moved(bad,true).event,"unknown row");
        auto gone=store.moved("1:2",true);
        require(gone.event && gone.event->amount==0 && gone.bag==(from==0) && !gone.hint,"moved event");
        require(store.storage.rows(from).empty() && store.snapshot().changed==(from==1),"moved row");
        require(store.add(entry(1-from),true).event && store.storage.rows(1-from).size()==1,"added at the new site");
    }
    using ktmcore::protocol::StorageRefusal;
    for (auto [state,expected]:{std::pair{-1000,StorageRefusal::unequip_full},{-3,StorageRefusal::bag_full},
                                {-4,StorageRefusal::none},{-1,StorageRefusal::none}}) {
        // The refusal does not depend on a known item (db 99 is unknown).
        auto refused=g.delta(encode_direct(std::array<std::int32_t,8>{state,2,99,-1,0,0,0,0}),false);
        require(refused.refusal==expected && !refused.event,"refused change");
    }
    require(g.balance(764,"1:20") && g.silver==20 && !g.balance(764,"1:bad"),"silver");
    require(g.balance(762,"1:-1")==-1 && g.silver==20,"notice");
    Schema schema{{"items",{{"*row"},{{1,Value{List{}}}}}},{"row",{{"int"},{}}}};
    require(g.reload(206,{},schema,true).reload && g.snapshot().opening && !g.snapshot().opening,"opening");
    require(g.reload(237,{},schema,true).bag && !g.reload(237,Bytes{10,2,8},schema,true).bag,"atomic bag");
}
