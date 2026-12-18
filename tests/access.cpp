#include <ktmcore/session/access.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
static Value bytes(std::string_view s) { return Value{Bytes(s.begin(),s.end())}; }
int main(int argc,char**) {
    auto change=decode_account(AccountKind::change,{{1,Value{INT64_C(4294967295)}}});
    require(change && change->code==-1 && !change->ticket && !change->message,"nullable reply");
    require(!decode_account(AccountKind::registration,{{1,bytes("1")}}),"wrong type");
    require(login({},true).error==AccessError::connection && login({},false).error==AccessError::failed,
            "login missing access");
    require(login({{1,Value{int64_t{-2}}},{2,bytes("reason")}},false).message=="reason" &&
            login({{3,bytes("sample")}},false).error==AccessError::none,"login");
    for (auto uid:{"-1","-2","-10","-4","-3","-3: 7 ","-3: +2　","-3:-1:5","-3:9223372036854775808",
                   "-34:2","-9",":::","1:2","12"})
    for (std::string mode:{"0","1","2",""}) {
        Object fields{{1,bytes(uid)},{2,bytes("t:u")},{3,Value{INT64_C(4294967300)}},{5,bytes("t:k")}};
        if (!mode.empty()) fields.push_back({4,bytes(mode)});
        auto r=verify(fields);
        if (argc>1) std::cout<<int(r.error)<<" "<<r.wait<<" "<<(r.identity?r.identity->uid:"-")<<"\n";
        if (r.identity) require(r.identity->uid=="12" && r.identity->user=="tu" &&
            r.identity->stamp==4294967300 && r.identity->ticket=="tk" && r.identity->mode==mode,"identity");
    }
    // int.TryParse bounds: one past Int32 in either direction shows 0 seconds.
    for (auto [uid,seconds]:{std::pair{"-3:2147483647",INT64_C(2147483647)},{"-3:2147483648",INT64_C(0)},
                              {"-3:-2147483648",INT64_C(-2147483648)},{"-3:-2147483649",INT64_C(0)}})
        require(verify({{1,bytes(uid)}}).wait==seconds,"Int32 wait");
    require(verify({}).error==AccessError::maintenance &&
            verify({{1,Value{int64_t{2}}}}).error==AccessError::maintenance,"invalid fields");
    for (auto id:{"-1","-2","-100","-11005","2","1"}) for(auto adult:{"0","1","2"}) {
        auto r=ticket({id,"u","t",adult},"1");
        if (argc>1) std::cout<<int(r.error)<<"\n";
        if (r.identity) require(game_request("1",*r.identity,5,3,"host","extra")==
            std::string("1:u:t:5:3:")+adult+":host:extra","request");
    }
    require(ticket({},"1").error==AccessError::interrupted && !ticket({"1","","t","1"},"1").identity,
            "truncated");
}
