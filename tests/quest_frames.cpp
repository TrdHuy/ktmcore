#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
using namespace ktmcore::protocol;
int main(int argc,char**) {
    auto schema=build_schema({{"task_data","int int int int int long int int",{}},
        {"gift","int int int",{}},{"g2_c_lua_npcdialog","int int text %text *gift bool %text",{}},
        {"g2_c_lua_item_dialog","int int int text %text *gift bool %text",{}},
        {"c2_g_lua_npcdialog","int int int gift %text",{}},{"c2_g_lua_item_dialog","int int int int gift %text",{}}});
    require(bool(schema),"schema");
    World w;
    w.items.insert(7);
    const DialogIdentity npc{5,3,{}},item{5,0,ItemIdentity{7,55}};
    auto check=[&](int cmd,Bytes data) {
        auto e=w.receive({cmd,data},*schema,true);
        require(e.handled,"quest handled");
        auto answer=w.dialog_reply(*schema,npc,1,-1);
        auto reward=w.dialog_reply(*schema,item,{},0);
        auto update=w.dialog.take();
        if (answer) require(answer->body==Bytes{8,5,16,3,24,1},"NPC wire");
        if (reward) require(reward->body==Bytes{8,5,16,7,24,55,42,4,8,1,16,3},"item wire");
        if(argc>1) std::cout<<cmd<<" "<<bool(e.task)<<" "<<int(update)<<" "
            <<(answer?answer->command:0)<<" "<<(reward?reward->command:0)<<" "
            <<(answer?answer->body.size():reward?reward->body.size():0)<<"\n";
        return e;
    };
    for(int cmd:{125,156}) {
        check(cmd,{});
        check(cmd,{8,1});
        require(bool(check(cmd,{16,3}).task),"active task");
    }
    for (std::string_view v:{"1:2:3:4:5"," 1:-2:3:4:5 ","1:2:3:4:2147483648","1:2:3:4","1:2:3:4:x"})
        check(139,Bytes(v.begin(),v.end()));
    check(50005,{8,5,16,3,26,1,65,34,5,8,1,18,1,66});
    require(bool(w.dialog_reply(*schema,npc,1,-1)),"valid NPC reply");
    check(50005,{255});
    check(50030,{8,5,16,8,24,55,34,1,65});
    require(!w.dialog_reply(*schema,item,{},0),"unknown catalog");
    check(50030,{8,5,16,7,24,55,34,1,65,50,4,8,1,16,3,56,1});
    require(!w.dialog_reply(*schema,npc,1,-1) && w.dialog_reply(*schema,item,{},0),"select reward");
    check(50033,{});
    require(!w.dialog_reply(*schema,item,{},0),"server closed");
    w.bind({{1,{int64_t{1}}}});
    w.dialog.open({npc,{1},{},false,{}});
    schema->emplace("scmap_change",Layout{{"int","int","int","int","int","int","int","uint"},{}});
    auto move=encode_message(*schema,"scmap_change",{{1,{int64_t{1}}},{3,{int64_t{3}}},{4,{int64_t{1}}},
                             {5,{int64_t{2}}},{6,{int64_t{3}}},{7,{int64_t{-1}}},{8,{int64_t{9}}}});
    require(move && w.receive({123,*move},*schema,true).map_reply->transfer,"transfer");
    require(!w.dialog_reply(*schema,npc,1,-1) && w.dialog.take()==DialogUpdate::none,"reset on transfer");
}
