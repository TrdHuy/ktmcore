#include <ktmcore/session/lifecycle.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    for (int flags=0;flags<16;++flags) {
        Lifecycle l;
        auto revision=l.start(false);
        l.directory=flags&1;
        l.waiting=flags&2;
        l.rejected=flags&4;
        l.village_error=flags&8;
        l.authenticated(revision,false,true,false,false);
        if (argc>1) std::cout<<l.phase<<"\n";
    }
    for (auto phase:{"guest","servers","roster","creation","role_error","authenticating","playing","disconnected"})
    for (int flags=0;flags<8;++flags) {
        Lifecycle l;
        l.phase=phase;
        l.directory=flags&1;
        l.list_sent=flags&2;
        l.back(flags&4);
        if (argc>1) std::cout<<l.phase<<" "<<l.revision()<<"\n";
    }
    Lifecycle l;
    auto old=l.start(false);
    l.list_sent=true;
    l.back(false);
    l.authenticated(old,true,false,true,false);
    require(l.phase=="guest","stale completion");
    auto rev=l.start(false);
    l.directory=true;
    l.authenticated(rev,true,false,true,false);
    require(l.phase=="servers","directory");
    rev=l.start(true);
    l.authenticated(rev,true,false,true,false);
    require(l.phase=="roster","server");
    require(l.select(0,Roster::parse("1:1$0$1$a$2$0$"))==1,"select");
    require(!l.entered({{1,{int64_t{1}}}},1,"1"),"invalid packet");
    l.phase="entering";
    Object row{{1,{int64_t{1}}},{2,{std::string("test")}},{12,{int64_t{7}}},{13,{int64_t{3}}},{14,{int64_t{5}}}};
    require(l.entered(row,1,"1:123") && l.pending_map()==7,"region");
    l.finish_region(true,true,false,false);
    require(l.phase=="playing" && l.take_switch(true),"switch");
    require(l.resume(true) && l.phase=="entering","pending route");
    l.resumed(true,false);
    l.finish_region(false,false,true,false);
    require(l.phase=="resource_error","missing assets");
    for (auto [fatal,resumable,expected]:{std::tuple{true,true,"resource_error"},{false,true,"disconnected"},{false,false,"guest"}}) {
        l.phase="reconnecting";
        l.resumed(false,resumable,fatal);
        require(l.phase==std::string(expected),"failed resume");
    }
    auto ready=begin_play("1",1,false,false);
    require(ready.active && ready.announce && ready.accepted,"ready");
    require(begin_play("1",1,true,false).accepted && !begin_play("1",1,true,true).accepted,"transfer");
    require(resume_reply("",false,false)==Resume::retry && resume_reply("1:2",false,false)==Resume::enter,"resume");

    Lifecycle h;
    require(!h.back_login() && !h.load_villages() && !h.create() && h.select(4)==0,"host steps need their phase");
    h.phase="servers";
    h.directory=true;
    require(h.back_login() && h.phase=="guest" && !h.directory,"back to login");
    h.phase="roster";
    require(h.select(0)==0 && h.phase=="roster" && h.select(4)==4 && h.phase=="entering","host select");
    require(!h.entered(true,0,1,1) && h.phase=="guest","entry without region");
    h.phase="roster";
    require(h.load_villages() && h.phase=="loading_villages","villages");
    h.villages_loaded(true);
    require(h.create() && h.phase=="creating" && !h.create(),"create");
    h.village_error=true;
    require(!h.created(false) && h.phase=="creation" && !h.village_error,"creation failure");
    require(h.create() && h.created(true) && h.phase=="entering","created");
    h.waiting=true;
    require(h.entered(true,9,2,3) && h.pending_map()==9 && !h.waiting,"host entry");
    require(!h.interrupted(),"interrupt only while playing");
    h.finish_region(true,true,false,false);
    require(h.interrupted() && h.phase=="disconnected","interrupted");
    require(!h.resources_failed(),"resources only while playing");
    h.phase="playing";
    require(h.resources_failed() && h.phase=="resource_error","resources");
    h.list_sent=true;
    h.leave();
    require(h.phase=="lost" && !h.list_sent,"leave");
}
