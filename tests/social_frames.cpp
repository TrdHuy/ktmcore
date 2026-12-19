#include <ktmcore/session/world.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Schema schema{{"friend_data",{{"int","int","text","int","int","int","int","int","int","int"},{}}},
                  {"role_data_mini",{{"int","int","text"},{}}},
                  {"mail_data",{{"int","int","text","text","int","text","text","int","int","int","text","text","int","int","*goods_data"},{}}},
                  {"team_info",{{"int","int","*role_data_mini"},{}}},
                  {"team_member_changed",{{"int","int","int","int","int","int","int","text"},{}}}};
    install_world_layouts(schema);
    World world;
    world.bind({{1,{int64_t{1}}},{2,{std::string("q")}}});
    auto me=world.character.role.number(1);
    auto text=[](int cmd,std::string body){return Frame{cmd,Bytes(body.begin(),body.end())};};
    (void)world.team.snapshot();
    for (auto& frame:std::vector<Frame>{{142,{}},{146,{16,2,26,1,65}},{146,{16,2,26,1,65}},
        {143,{8,3,16,2,26,1,65}},text(144,"3:X:1"),text(145,"2:A"),
        {365,{10,4,8,1,80,1}},{366,{8,1}},text(367,"1:0:1"),text(368,"1:1:-101"),text(368,"1:1:0"),
        text(50034,"2:A"),text(50036,"2:A"),text(50037,"1:2:A"),text(50053,"2:A"),text(50054,"2:A"),
        text(50139,"1:2"),text(50016,"3:2:A"),text(50017,"3"),{50027,{16,2,26,1,65}},
        {50024,{8,2,56,1,66,1,65}},text(50022,"2:A"),{50021,{8,2,56,0,66,1,65}},text(50025,""),
        {50018,{8,4,16,1,26,5,16,2,26,1,65}},{50020,{8,4,16,2}},{50020,{8,4,16,2}}}) {
        auto e=world.receive(frame,schema,true);
        require(e.handled,"social frame");
        auto friends=world.contacts.snapshot();
        auto mail=world.mail.snapshot();
        auto team=world.team.snapshot();
        if (argc>1) std::cout<<bool(friends)<<" "<<(friends?friends->contacts.size():0)<<" "
          <<(friends?friends->requests.size():0)<<" "<<bool(mail)<<" "<<(mail?mail->selected:0)<<" "
          <<(mail?mail->letters.size():0)<<" "<<world.duel.opponent()<<" "<<world.duel.hostile().size()<<" "
          <<world.team.id()<<" "<<world.team.leader()<<" "<<world.team.members().size()<<" "<<bool(team)<<" "
          <<(team?(team->listing?team->listing->size():team->members.size()):0)<<"\n";
    }
    require(me==1 && world.duel.take_attackers()==std::vector<int64_t>{2},"attack events");
    require(world.team.id()==4 && world.team.leader()==1,"listing independent");
    // Server starts AutoID at -1, so the first created party is ID 0.
    auto zero=world.receive(text(50017,"0"),schema,true);
    require(zero.handled && world.team.id()==0 && world.team.leader()==me &&
            world.team.members().contains(me),"zero is a real party and retains leader roster");
    (void)world.receive(text(50017,"-1"),schema,true);
    require(world.team.id()==0,"negative creation response must not erase party");
    (void)world.receive(text(50025,""),schema,true);
    require(world.team.id()==-1 && !world.team.members().contains(me),"-1 is no party");
}
