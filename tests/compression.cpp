#include <ktmcore/session/batch.hpp>
#include "test_support.hpp"
#include <algorithm>
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    const Bytes faction{120,156,227,96,20,96,2,0,0,73,0,28},empty{120,156,3,0,0,0,0,1};
    Schema schema{{"role_faction_changed",{{"int","int","int"},{}}}};
    for (int cmd:{50003,50002,50069,237,50044,50078,50079,50153,14000}) {
        Receiver r;
        r.context.active=true;
        r.world.bind({{1,{int64_t{1}}},{4,{int64_t{8}}}});
        r.resumable=true;
        r.routes.home=1000;
        r.routes.forwards["127.0.0.1:5"]=2000;
        require(r.route.receive({16,1,24,2,56,3,66,9,49,50,55,46,48,46,48,46,49,72,5},1,r.routes),"cross-server");
        r.route.pending=false;
        int calls=0;
        r.inflate=[&](std::span<const uint8_t> bytes,size_t cap)->std::optional<Bytes>{
            require(cap==4194304,"host inflation limit");
            ++calls;
            if (std::ranges::equal(bytes,faction)) return Bytes{8,1,16,2};
            if (std::ranges::equal(bytes,empty)) return Bytes{};
            return {};
        };
        Frame frame{cmd,cmd==14000?empty:faction};
        if (cmd==50002) frame.body=Bytes{120,94,65}; // valid text with a zlib-like prefix
        if (cmd==50003) {
            auto reply=r.batch({&frame,1},cmd,1,{},{},{});
            require(reply.reply==faction && !calls,"expected replies stay raw");
        }
        auto out=r.batch({&frame,1},-1,1,{},{schema},{});
        require(calls==int(cmd==50003 || cmd==50153 || cmd==14000),"command opt in");
        require(!r.route.pending && out.blocked_switch==(cmd==14000),"compressed empty is not home");
        if(argc>1) std::cout<<cmd<<" "<<r.world.character.role.number(4)<<" "<<r.route.pending<<"\n";
    }
    {
        Receiver r;
        r.context.active=true;
        r.inflate=[](auto,size_t cap)->std::optional<Bytes>{return Bytes(cap+1);};
        Frame frame{50003,faction};
        auto out=r.batch({&frame,1},-1,1,{},schema,{});
        require(out.inflate_errors==1,"reject oversized adapter result");
    }
    for(Bytes input:std::vector<Bytes>{{120,156},{120,11,0},{121,156,0},{120,156,0}}) {
        Receiver r;
        r.context.active=true;
        r.resumable=true;
        r.routes.home=1000;
        r.routes.forwards["127.0.0.1:5"]=2000;
        require(r.route.receive({16,1,24,2,56,3,66,9,49,50,55,46,48,46,48,46,49,72,5},1,r.routes),"cross-server");
        r.route.pending=false;
        r.inflate=[](auto,auto)->std::optional<Bytes>{return {};};
        Frame f{14000,input};
        auto out=r.batch({&f,1},-1,1,{},{},{});
        require(!r.route.pending && out.blocked_switch,"failed redirect stays local");
        require(out.inflate_errors==size_t(input==Bytes{120,156,0}),"zlib signature");
    }
}
