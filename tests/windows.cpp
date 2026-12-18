#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"goods_data","int int int int text text int text int int int int int %text",{}},
        {"change_equip_data","int goods_data int",{}},{"g2_c_open_ui","text *int",{}},
        {"g2_c_input_items","text text text text",{}},{"g2_c_input_equip_and_materials","text text text bool text",{}}});
    require(bool(schema),"schema");
    World w;
    w.bind({{1,{int64_t{1}}}});
    auto& peer=w.character.peers[2]=std::make_shared<ktmcore::state::Entity>();
    peer->appearance=ktmcore::state::Appearance{{1,2,3,4,5},3,4};
    w.player_stage.live.insert(2);
    auto check=[&](int cmd,Bytes body) {
        auto e=w.receive({cmd,body},*schema,true);
        require(e.handled,"routed");
        if(argc>1) std::cout<<cmd<<" "<<bool(e.window)<<" "<<bool(e.equip)<<" "<<bool(e.gear)<<" "
            <<peer->appearance->gear[1]<<" "<<peer->appearance->forge<<"\n";
        return e;
    };
    for(auto name:{"UIEnhance","UISplitCrystalStone","UIGiftCode","UICreateFamily","UICreateGuild","UIFamilyList","other"}) {
        for (int count:{0,2}) {
            Bytes b{10,uint8_t(std::string_view(name).size())};
            for(char c:std::string_view(name)) b.push_back(c);
            for(int i=0;i<count;++i)b.insert(b.end(),{16,1});
            auto e=check(50044,b);
            if(std::string_view(name)=="UIFamilyList") require(e.window->request->command==50085,"request family list");
        }
        check(50045,Bytes(name,name+std::string_view(name).size()));
    }
    for (int cmd:{50078,50079}) {
        check(cmd,{10,1,65});
        check(cmd,{255});
    }
    std::optional<ktmcore::state::Appearance> snapshot;
    for(int64_t id:{1,2,3}) for(int64_t slot:{-1,3,5}) {
        Object art{{2,{int64_t{7}}},{3,{int64_t{3}}},{4,{int64_t{8}}}};
        auto packet=encode_message(*schema,"change_equip_data",{{1,{id}},{2,{art}},{3,{slot}}});
        require(bool(packet),"encode");
        auto e=check(137,*packet);
        if (id==2 && slot==-1) snapshot=e.appearance;
    }
    require(snapshot && snapshot->gear[1]==7 && snapshot->forge==8 && peer->appearance->gear[1]==-1,"stable snapshot");
    require(w.goods.storage.rows(0).empty(),"no ownership changes");
}
