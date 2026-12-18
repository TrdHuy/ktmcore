#include <ktmcore/session/accounts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    for(auto type:{"Android","iOS","Web"}) for(auto model:{"iPhone10,2","iPhone10,5","other"}) {
        auto value=device_fields(type,model);
        if(argc>1) std::cout<<value.first<<" "<<value.second<<"\n";
    }
    auto payload=visit_packet(5,3,"u","ab");
    require(payload==Bytes{8,5,18,2,65,66,24,3,34,1,117},"uppercase host digest");
    using A=AccountAction;
    AccountRequests service;
    for(auto [action,code]:std::vector<std::pair<A,int>>{{A::email,200},{A::registration,300},{A::recover,200},
                 {A::email,200},{A::replace,200},{A::email,200},{A::recover,200},{A::email,500},
                 {A::replace,200},{A::recover,200},{A::cancel,0},{A::replace,200}}) {
        auto request=service.prepare(action,{"user","example","mail","number","abc"});
        auto result=request.immediate;
        if (request.query) {
            require(request.query->front().first=="UserName","ordered fields");
            result=service.complete(request.revision,{{1,{int64_t(code)}},{3,{Bytes{'x'}}}},false);
        }
        require(!result.account || !result.account->ticket,"ticket not returned");
        if(argc>1) std::cout<<(result.account?result.account->code:0)<<" "<<bool(request.query)<<" "<<service.pending_ticket()<<"\n";
    }
    auto old=service.prepare(A::recover,{});
    (void)service.prepare(A::cancel,{});
    auto stale=service.complete(old.revision,{{1,{int64_t{200}}},{3,{Bytes{'x'}}}},false);
    require(!stale.account && !service.pending_ticket(),"late completion");
    auto signup=service.prepare(A::registration,{});
    auto failed=service.complete(signup.revision,{},true);
    require(failed.network && failed.account && failed.account->code==-1,"registration network error");
}
