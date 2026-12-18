#include <ktmcore/session/world.hpp>
#include <ktmcore/network/channel.hpp>
#include <ktmcore/session/ingest.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
using namespace ktmcore::network;
int main(int argc,char**) {
    Schema schema{{"sprite_life_change_data",{{"int","int","int","int","int","int","int"},{}}},
                  {"g2_c_attack_speed_changed",{{"int","int","int"},{}}},
                  {"scmap_change",{{"int","int","int","int","int","int","int","uint"},{}}}};
    World w;
    w.bind({{1,{int64_t{1}}},{5,{int64_t{1}}},{12,{int64_t{1}}}});
    w.character.peers[2]=std::make_shared<ktmcore::state::Entity>();
    w.character.peers[2]->set(1,2);
    Channel channel;
    require(channel.table().configure({1,60000},{},{}),"commands");
    Connection link;
    require(link.open(123,0) && link.poll(1,Peer::connected,false),"link");
    auto text=[](std::string s){return Bytes(s.begin(),s.end());};
    std::vector<Frame> frames={{138,text("1:20:30")},{141,text("1:2:100:0")},{50055,text("1:8")},
        {50122,text("1:5:6:7:8:9")},{166,{8,1,16,5,40,10}},{166,{8,2,16,8,40,10}},
        {45025,{8,1,16,2,24,4}},{161,text("1:2:3:4")},{764,text("1:81")},{50070,text("1:-1")},
        {138,text("2:99:99")},{141,text("1:2:101:0")},{166,{8,1,16,0}},{50056,text("2:4")},
        {161,text("1:-1:4:5")},{123,{8,1,24,3,32,2,40,5,56,5,64,9}}};
    auto& role=w.character.role;
    for (auto& f:frames) {
        Bytes bytes{std::uint8_t(f.body.size()+2),0,0,0,std::uint8_t(f.command),std::uint8_t(f.command>>8)};
        bytes.insert(bytes.end(),f.body.begin(),f.body.end());
        Ingest ingest({104,105,106,130,14000,23,112,613,688},-1,1);
        require(channel.receive(link,std::span(bytes).first(4)).empty(),"incomplete");
        auto parsed=channel.receive(link,std::span(bytes).subspan(4));
        require(parsed.size()==1 && ingest.route(parsed.front(),{true}).target==Target::gameplay,"accepted");
        auto result=w.receive(parsed.front(),schema,true);
        require(result.handled,"routed");
        if (argc>1) {
            for (int tag:{5,6,7,8,9,12,13,14,15,16,17,22,23,24,41,42,48,55,60,62})
                std::cout<<role.number(tag)<<" ";
            std::cout<<w.character.peers.at(2)->number(16)<<" "<<result.changes.gains.size()<<"\n";
        }
    }
    install_world_layouts(schema);
    schema["skill_data"]={{"int","int"},{}};
    schema["goods_data"]={{"int","int"},{}};
    schema["g2_c_show_debug_object"]={{"int","int","int","float"},{}};
    require(w.receive({45000,{8,9,18,2,16,4}},schema,true).handled && role.number(49)==9,"skills list");
    require(w.receive({50009,{10,2,24,5}},schema,true).marks.size()==1,"mark list");
    require(w.receive({237,{10,2,8,9}},schema,true).goods.reload && w.goods.storage.rows(0).size()==1,"bag list");
    auto fell=w.receive({183,text("2")},schema,true);
    require(fell.handled && fell.peer_health && fell.peer_health->second==0 && !fell.close_revival,"peer death");
    auto moved=w.receive({174,text("1:9")},schema,true);
    require(moved.handled && moved.goods.bag && w.goods.storage.rows(0).empty(),"item moved away");
    require(!w.receive({999,{}},schema,true).handled,"unknown");
    require(w.receive({166,{8}},schema,true).handled && role.number(16)==0,"malformed");
}
