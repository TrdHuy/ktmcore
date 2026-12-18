#include <ktmcore/session/batch.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    for(bool waiting:{false,true}) for(bool acknowledged:{false,true}) {
        Receiver r;
        r.gate.start(0);
        (void)r.pulse.heart.sign_in("7");
        for(int now:{119999,120000,240000}) {
            Bytes data;
            auto emit=[&](int cmd,auto bytes){
                require(cmd==23,"gate heart");
                data.assign(bytes.begin(),bytes.end());
                return true;
            };
            require(r.maintain(3,waiting,true,{now,11,0},emit) && data.empty(),"skip while draining");
            auto ok=r.maintain(3,waiting,false,{now,11,0},emit);
            if(argc>1) {
                std::cout<<waiting<<" "<<acknowledged<<" "<<now<<" "<<ok;
                for(auto b:data)std::cout<<" "<<int(b);
                std::cout<<"\n";
            }
            if (acknowledged && now==120000) {
                Frame frame{23,{}};
                (void)r.batch({&frame,1},-1,3,{now,11,0},{},{});
            }
        }
    }
    Receiver r;
    r.gate.start(0);
    require(!r.maintain(3,false,false,{120000,11,0},{}),"missing host callback");
    auto test=r.world.receive({32123,{'x'}},{},true);
    require(test.handled && test.server_test && !test.profile.tip,"diagnostic contains no payload");
}
