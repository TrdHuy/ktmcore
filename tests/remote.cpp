#include <ktmcore/session/world.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Schema schema{{"role_data_mini",{{"int","int","text","int","int","int","int","int","int","int","int","int",
            "-","int","int","int","int","int","int","int","bool"},{}}},
        {"role_data",{{"int","text"},{}}},
        {"load_already_data",{{"int","int","int","int","int","text","int","int","int"},{}}},
        {"g2_c_move_speed_changed",{{"int","int"},{}}},
        {"sprite_stop_move",{{"int","int","int","long","int","int"},{}}},
        {"sprite_notify_other_move_data",{{"int","int","int","int","int","text","int"},{}}}};
    World world;
    world.bind({{1,{int64_t{1}}},{12,{int64_t{3}}}});
    for (int cmd:{110,50073}) {
        bool bot=cmd==50073;
        auto& actors=bot?world.character.bots:world.character.peers;
        auto& queue=bot?world.bot_stage:world.player_stage;
        auto send=[&](int command,Bytes payload) {
            auto result=world.receive({command,payload},schema,true,200);
            require(result.handled,"handled");
            auto it=actors.find(2);
            bool found=it!=actors.end();
            if (argc>1) std::cout<<found<<" "<<queue.pending.size()<<" "<<queue.live.size()<<" "
                 <<(found?it->second->number(50):0)<<" "<<bool(result.arrival)<<" "
                 <<bool(result.motion)<<" "<<bool(result.left)<<"\n";
        };
        Bytes mini{16,2,26,1,65,88,7,112,9};
        int remove=bot?50074:127;
        send(cmd,mini);
        send(remove,{'2',':','3'});
        send(cmd,mini);
        send(45019,{8,2,16,4});
        require(!queue.advance(5,100).spawn && queue.advance(10,100).spawn->number(50)==4,"reuse");
        send(211,{8,2,40,2,56,5,64,6,72,7});
        send(107,{8,2,16,1,24,2,32,3,40,4});
        send(413,{8,2,16,2,24,3,40,5,48,4});
        send(50046,{'2',':','1'});
        send(remove,{'2',':','4'});
        send(remove,{'2',':','3'});
        require(actors.empty(),"depart");
    }
}
