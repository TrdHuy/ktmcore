#include <ktmcore/session/entry.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"role_data","int text int int int int int int long int int int int int",{}}});
    require(bool(schema),"schema");
    {
        Receiver r;
        Entry entry;
        auto rejected=encode_message(*schema,"role_data",{{1,{int64_t{-40}}}});
        require(rejected && entry.start(r,1,"account","test","client"),"entry");
        require(!entry.role_reply(r,*rejected,*schema,0) && entry.error().error==GateError::wait,"wait gate");
        require(!entry.play() && !entry.synchronized(r,"1",10),"no late sync");
        require(bool(entry.start(r,1,"account","test","client")),"retry");
        r.inflate=[](auto,size_t limit)->std::optional<Bytes>{
            require(limit==4194304,"bounded handoff");
            return Bytes{8,1,18,1,65,96,3,104,4,112,5};
        };
        require(bool(entry.role_reply(r,{120,156,0},*schema,1)),"adapter role");
        require(entry.synchronized(r,"1",2) && !entry.synchronized(r,"1",3),"bind at most once");
        require(entry.play() && !entry.play(),"one play request");
        int sent=0;
        auto emit=[&](int,auto){++sent;return true;};
        require(entry.play_reply(r,"1","test",0,{},emit) && sent==2,"device then region");
        require(!entry.play_reply(r,"1","test",0,{},emit) && sent==2,"ignore duplicate");
    }
    for (int mode=0;mode<6;++mode) for (int scenario=0;scenario<7;++scenario) {
        Receiver r;
        Entry flow;
        require(!flow.start(r,0,"account","test","client"),"invalid role");
        auto request=flow.start(r,1,"account","test","client");
        require(request && request->command==104 && std::string(request->body.begin(),request->body.end())=="account:1:client:test","role request");
        Bytes data{8,uint8_t(mode==1?2:1),18,1,65,96,uint8_t(mode==2?0:3),104,4,112,5};
        if (mode==3) data.clear();
        if (mode==4) data={8,1};
        auto sync=flow.role_reply(r,data,*schema,100);
        if (sync) require(sync->command==105 && std::string(sync->body.begin(),sync->body.end())=="1:1000000","sync");
        bool entered=sync && flow.synchronized(r,mode==5?"2:3:4":"1:3:4",110);
        require(entered==(mode==0),"only correct id, role and map");
        std::string sent;
        bool played=false;
        if (entered) {
            auto begin=flow.play();
            require(begin && begin->command==106 && begin->body==Bytes{'1'},"play request");
            r.context.transfer=scenario==1;
            r.route.pending=scenario==2;
            played=flow.play_reply(r,scenario==3?"2":"1","test",120,std::string("prepared"),
                [&](int cmd,auto){sent+=std::to_string(cmd)+",";return cmd!=(scenario==4?688:scenario==5?124:scenario==6?50015:0);});
            require((r.world.character.role.text(52)=="prepared")==(scenario==0),"commit after send");
        }
        if(argc>1) std::cout<<mode<<" "<<scenario<<" "<<bool(sync)<<" "<<entered<<" "<<played<<" "
            <<r.context.active<<" "<<r.world.character.role.number(1)<<" "<<sent<<"-\n";
    }
}
