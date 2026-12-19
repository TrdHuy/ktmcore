#include <ktmcore/session/world.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::serialization;
using namespace ktmcore::session;
int main(int argc,char**) {
    Schema schema{{"exchange_data",{{"int","int","int","%*goods_data","%int","%int"},{}}},
                  {"goods_data",{{"int"},{}}},
                  {"shop_tab",{{"text","int","-","-","-","-","-","*goods_data"},{}}},
                  {"g2_c_player_sell_item_to_npcshop",{{"int","goods_data","int"},{}}},
                  {"stall_data",{{"int","int","text"},{}}}};
    World w;
    w.bind({{1,{int64_t{1}}}});
    w.character.peers[2]=std::make_shared<ktmcore::state::Entity>();
    auto text=[](int cmd,std::string body){return Frame{cmd,Bytes(body.begin(),body.end())};};
    for (auto& packet:std::vector<Frame>{text(172,"7:1:2:1"),text(172,"7:2:1:3"),
         {173,{8,7,16,1,24,2,50,4,8,1,16,1,50,4,8,2,16,1}},{173,{8,8,16,1,24,2}},
         text(172,"7:1:2:4"),text(177,"2:stall"),text(177,"1:me"),{176,{16,1}},
         {50032,{16,4}},{129,{18,2,8,7,24,4}},{129,{18,2,8,7,24,6}},
         text(128,"1:2:7"),text(50200,"-1:test")}) {
        auto e=w.receive(packet,schema,true);
        require(e.handled,"market command");
        auto trade=w.trade.snapshot(1);
        auto shop=w.shop.snapshot();
        if (argc>1) std::cout<<w.trade.partner()<<" "<<bool(trade)<<" "<<(trade && trade->ready)<<" "
            <<w.character.peers[2]->text(33)<<" "<<w.stalls.title()<<" "<<w.character.role.number(41)<<" "
            <<bool(shop)<<" "<<e.top_up<<"\n";
    }
    auto purchase=w.receive(text(128,"0:99:821"),schema,true);
    require(purchase.shop_purchase&&purchase.shop_purchase->status==0&&purchase.shop_purchase->offer==821&&
            purchase.shop_purchase->remaining==99,"normal shop purchase receipt");
    require(w.character.role.number(41)==6,"receipt is not wallet mutation");
    for(auto invalid:{"2:1:821","0:-1:821","0:1:0","0:1:821:x","0:bad:821"})
        require(!w.receive(text(128,invalid),schema,true).shop_purchase,"malformed purchase receipt");
    require(w.character.role.number(41)==6 && w.character.peers.at(2)->text(33)=="stall","sale and title");
}
