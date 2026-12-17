#include <ktmcore/session/flow.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
int main(int argc,char**) {
    require(standardize(U" \u3000a   b\t",true)==U"a  b" &&
        standardize(U"  a   b  ",true,false)==U"ab","spacing");
    require(accepts(U"áĐ",false,false,false,false) && accepts(U"",true),"options");
    for (auto text : {U"",U"aa@aa",U"+2147483647",U"-2147483648",U"-2147483649",U"00000000000000000001",U" 1 ",
                      U"\u30001",U"x.y@aa ",U"abc@a.",U"  .x@z.x ",U"a@b.cc",U"ứồÁỄĐã",U"Đỗname",U"😀",U"abcde",
                      U"abcdefghijklm",U"test12",U"abc 123",U"test12."}) {
        if (argc>1) std::cout<<accepts(text)<<" "<<number(text)<<" "<<email(text)<<" "<<int(name_issue(text))<<"\n";
    }
    for (auto phase:{"guest","lost","disconnected","resource_error","authenticating","roster","servers",
                     "creation","role_error","playing","entering","unknown"})
    for (auto op:{"login","access","server","new_role","select","create","role_back","role_exit","back_login",
                  "guild","submit_editor","exit_game","reconnect","outfit","retry","unknown","answer",
                  "retry_scene_pack","answer_update","answer_app_update","open_bag","leave"}) {
        Flow f;
        f.observe(phase,3);
        f.waiting_roles=true;
        auto action=f.decide({op,U"Player",1,3,4,true});
        if (argc>1) std::cout<<action<<" "<<f.phase<<'\n';
    }
    Flow flow;
    flow.observe("creation",1);
    require(flow.decide({"create",U"ab"})=="invalid" && flow.issue==InputIssue::short_name,"short");
    require(flow.decide({"create",U"Player"})=="invalid" && flow.issue==InputIssue::village,"village");
    flow.observe("playing",3);
    require(flow.decide({"submit_editor"}).empty() && flow.decide({"retry_scene_pack"}).empty() &&
            flow.decide({"answer_update"}).empty(),"stale");
    // The startup network dialog answers before any session phase.
    flow.observe("guest",0);
    require(flow.decide({"answer_network",U"",0,0,0,true})=="answer_network" &&
            flow.decide({"answer_network"}).empty(),"network answer");
}
