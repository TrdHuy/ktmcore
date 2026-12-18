#include <ktmcore/session/batch.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto text=[](int cmd,std::string body){return Frame{cmd,Bytes(body.begin(),body.end())};};
    for (int expected:{104,105,106,-1}) for (bool active:{false,true}) for (bool valid:{false,true}) {
        Receiver r;
        r.world.bind({{1,{int64_t{1}}},{12,{int64_t{1}}}});
        r.context.active=active;
        r.pulse.timing.enter(0);
        (void)r.pulse.timing.sample(1,2000,2000);
        int sent=0, fallback=0;
        std::vector<Frame> frames{text(138,"1:7:0"),text(675,"1:1:2"),text(expected<0?104:expected,valid?"1":"3"),
                                  text(141,"1:3:9:5"),text(50002,"hello"),text(65534,""),text(613,"1")};
        auto result=r.batch(frames,expected,1,{2200,2400,2600},{},[&](const auto& frame,const auto* event){
            if (frame.command==50002 && event && event->profile.tip=="hello") ++sent;
            if (!event && frame.command!=104) {
                require(frame.command==65534,"only unknown packets need fallback");
                ++fallback;
            }
        });
        require(sent==fallback && sent==int(active || (expected==106 && valid)),"one host fallback");
        if (argc>1) std::cout<<r.world.character.role.number(7)<<" "<<r.world.character.role.number(5)
            <<" "<<r.release.take_warning()<<" "<<r.pulse.timing.samples()<<" "
            <<bool(result.reply)<<" "<<bool(sent)<<"\n";
    }
    Receiver r;
    r.context.active=true;
    r.world.bind({{1,{int64_t{1}}},{12,{int64_t{1}}}});
    r.routes.home=1000;
    r.routes.forwards["127.0.0.1:5"]=2000;
    r.resumable=true;
    std::vector<Frame> transfer{{14000,{16,1,24,2,56,3,66,9,'1','2','7','.','0','.','0','.','1',72,5}},
                                text(138,"1:4:2")};
    auto result=r.batch(transfer,-1,1,{0,0,0},{},{});
    require(result.stopped && r.route.pending && !r.world.character.role.number(7),"stop on redirect");
}
