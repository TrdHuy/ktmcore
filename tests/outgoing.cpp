#include <ktmcore/session/outgoing.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"c2_g_sprite_change_action","int int int int long",{}},
        {"sprite_move_data","int int int int int text",{{6,{std::string{}}}}},
        {"sprite_stop_move","int int int long int int",{}},{"c2_g_use_skill","int int int int int",{}},
        {"cs_spr_use_goods","int *int",{}},{"c2_g_client_revive","int",{}},{"sprite_chat","text text text int",{}},
        {"goods_data","int",{}},{"c2_g_input_equip_and_materials","goods_data *goods_data text",{}},
        {"c2_g_input_items","*goods_data text",{}},{"equip_enhance","int *int int",{}},
        {"crystal_stone_compose","*int int",{}},{"crystal_stone_split","int int",{}},
        {"signet_enhance","int *int int",{}},{"g2_c_equip_refine","int int *int int",{}}});
    require(bool(schema),"schema");
    auto show=[&](std::optional<Frame> packet){
        if(argc<=1) return;
        std::cout<<(packet?packet->command:0);
        if(packet) for(auto byte:packet->body) std::cout<<" "<<int(byte);
        std::cout<<"\n";
    };
    for(bool active:{false,true}) {
        Outgoing o{*schema,17,active};
        require(bool(o.move(1,2,3,4,"a"))==active && !o.use({}),"inactive actions and empty items");
        require(!o.revive(4) && o.revive(2)==Frame{50011,{8,2}},"revive method");
        require(o.profile(" 4 |1|1|1|1|1|1|1|1|1")==Frame{50001,{49,55,58,52}},"profile key");
        if(active) {
            require(o.allocate({0,2,3})==Frame{516,{8,17,24,2,32,3}},"sparse allocation");
            require(o.use({1,3,0})==Frame{160,{8,17,16,1,16,3,16,0}},"repeated zero");
            require(o.forge(50137,{5,1,2,9,10,{4,7}})==Frame{50137,{8,5,16,9,24,4,24,7,32,10}},"refine fields");
        }
        show(o.sit(4,5,6,200));
        show(o.move(1,2,3,4,"a"));
        show(o.stop(3,4,2,200));
        show(o.cast(5,2,-1,7,8));
        show(o.use({1,3,0}));
        show(o.use({}));
        show(o.allocate({0,2,3,-1}));
        for(int method:{0,1,2,3,4}) show(o.revive(method));
        show(o.chat("one","two","hello",2));
        show(o.answer(1,3,false,U"aé𐐀"));
        show(o.gift("abc"));
        for(auto key:{"1"," 4 |1|1|1|1|1|1|1|1|1","2147483648|1|1|1|1|1|1|1|1|1"}) show(o.profile(key));
        for(int cmd:{50047,50048,50049,50075,50137,50138,3})
            show(o.forge(cmd,{5,1,2,9,10,{4,7}}));
        for(bool gear:{false,true})
            show(o.submission(gear,{{1,{int64_t{2}}}},{Value{Object{{1,{int64_t{3}}}}}},"test"));
    }
}
