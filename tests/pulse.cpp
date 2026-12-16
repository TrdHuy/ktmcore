#include <ktmcore/session/pulse.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    Pulse p;
    p.timing.enter(0);
    require(p.heart.sign_in("9")==9,"token");
    std::string line;
    auto send=[&](int cmd,std::span<const std::uint8_t> bytes) {
        line+=std::to_string(cmd)+"-";
        for (auto b:bytes) {
            line+="0123456789abcdef"[b>>4];
            line+="0123456789abcdef"[b&15];
        }
        line+=" ";
        return true;
    };
    for (int step=0;step<=350;++step) {
        int t=step*400;
        line.clear();
        Report r{1,2,3,-4,{7,8},true,step==25};
        PulseTime time{t,100000+t,200000+t};
        if (step%6==0) p.timing.received(613,t);
        require(p.heartbeat(r,time,send) && p.position(r,time,false,send)==ReportResult::ok,"periodic");
        if (argc>1) std::cout<<line<<p.timing.waiting()<<"\n";
    }
    auto fail=[](int,std::span<const std::uint8_t>){return false;};
    require(p.position({1,2,3,4,{},true,false},{150000,0,0},false,fail)==ReportResult::send_failed,"send failure");
    Pulse timeout;
    timeout.timing.enter(0);
    ReportResult result{};
    for (int i=1;i<=11;++i)
        result=timeout.position({1,2,3,4,{},true,false},{2000*i,0,0},false,send);
    require(result==ReportResult::expired,"unanswered ping");
}
