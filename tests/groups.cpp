#include <ktmcore/session/world.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::serialization;
using namespace ktmcore::session;
int main(int argc,char**) {
    Schema schema{{"family",{{"int","text","int","int","text","text","*family_member","-","*request_join"},{}}},
        {"guild_infomation",{{"int","text"},{}}},{"guild_member_data",{{"*family_obj","*guild_member","int"},{}}},
        {"change_slogen_family",{{"int","text"},{}}},{"guild_change_slogan",{{"int","text"},{}}}};
    install_world_layouts(schema);
    World w;
    w.bind({{1,{int64_t{1}}},{6,{int64_t{0}}},{8,{int64_t{2}}},{38,{int64_t{0}}},{39,{int64_t{1}}}});
    auto t=[](int cmd,std::string text){return Frame{cmd,Bytes(text.begin(),text.end())};};
    for (auto& packet:std::vector<Frame>{t(50118,"1:a:3:b"),t(50116,"1:a:3:b"),t(50100,"0:3:x"),
        t(50116,"1:a:3:b"),{50101,{8,3}},{50102,{24,1}},t(50103,"2:1"),t(50108,"30"),t(50113,"50"),
        {50114,{18,1,65}},t(50120,"30"),t(50104,"1:1"),{50085,{}},{50085,{}},{50092,{8,2}},
        {50092,{8,3}},{50087,{18,1,65}},t(50089,"1:2"),t(50084,"1:2"),t(50090,"1:2"),t(50082,"")}) {
        auto event=w.receive(packet,schema,true);
        require(event.handled,"group packets");
        auto view=w.guild.snapshot();
        auto family=w.family.snapshot();
        if (argc>1) std::cout<<w.character.role.number(6)<<" "<<w.character.role.number(38)<<" "
            <<bool(view)<<" "<<bool(family)<<" "<<bool(event.invitation)<<" "<<bool(event.query.body)<<"\n";
    }
    require(!w.receive({50092,{0xff}},schema,true).unavailable &&
            !w.receive({50085,{0xff}},schema,true).unavailable &&
            !w.receive({50109,{0xff}},schema,true).unavailable,"ignore duplicate or closed page");
    require(w.character.role.number(6)==0,"removed guild");
}
