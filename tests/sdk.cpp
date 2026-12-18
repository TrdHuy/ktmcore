#include <ktmcore/session/sdk.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"client_verify_siddata","text long text",{{1,{std::string{}}},{3,{std::string{}}}}},
        {"buff_server_info","int int int *int text text int text int text text text text",{}},
        {"buff_server_list_data_ex","*buff_server_info *buff_server_info buff_server_info",{{1,{List{}}},{2,{List{}}},{3,{Object{}}}}}});
    require(bool(schema),"descriptor");
    auto form=SdkLogin::form("a%20b","sample","digest");
    require(std::string(form.begin(),form.end())=="UserName=a%20b&Password=sample&LoginType=digest","preserve host encoding");
    for (int mode=0;mode<10;++mode) {
        Receiver receiver;
        SdkLogin flow;
        auto serial=flow.start(mode!=1);
        auto stamp=[](int64_t n){require(n==3,"stamp");return "x";};
        auto first=flow.authenticate(serial,receiver,mode==2?Bytes{}:Bytes{26,1,65},mode==3,63082281600003LL,*schema,stamp);
        if (first.request) require(*first.request==Bytes{10,1,65,16,3,26,1,120},"verify bytes");
        Bytes data{10,1,49,18,1,65,24,2,34,1,49,42,1,66};
        if (mode==4) data={10,2,45,49};
        if (mode==5) data={10,1,49};
        auto verified=flow.verified(serial,receiver,data,mode==6);
        Bytes servers{10,4,16,1,56,4,18,4,16,1,56,4,26,2,16,1};
        if(mode==7)servers={};
        if(mode==8)servers={10,2,16,1};
        if(mode==9)servers={255};
        auto loaded=flow.servers(serial,receiver,servers,*schema);
        if(argc>1) std::cout<<mode<<" "<<bool(first.request)<<" "<<bool(verified.identity)<<" "
            <<(loaded==AccessError::none)<<" "<<flow.directory.groups.size()<<" "<<flow.directory.last<<"\n";
        require(flow.servers(serial,receiver,{},*schema)==AccessError::interrupted,"one reply");
        auto fresh=flow.start(false);
        require(fresh!=serial && !flow.authenticate(serial,receiver,{26,1,65},false,0,*schema,stamp).request,"stale request");
    }
}
