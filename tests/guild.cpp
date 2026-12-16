#include <ktmcore/protocol/guild.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::protocol;
using namespace ktmcore::serialization;
namespace {
Value n(std::int64_t i) { return Value{i}; }
Value row(std::int64_t id) { return Value{List{Value{Object{{1,n(id)}}}}}; }
}
int main(int argc, char**) {
    Guild guild;
    GuildRole role{1,2,3,1,1,100};
    using Op = GuildOp;
    require(!guild.request(role,{Op::donate,1,10,true}).body,"no guild info");
    guild.receive(role,Op::open,{{1,n(2)},{10,n(40)}});
    require(guild.snapshot()->kind == GuildView::Kind::info && !guild.snapshot(),"one update");
    guild.receive(role,Op::members,{{1,row(3)},{2,row(4)},{4,n(2)}});
    require(guild.request(role,{Op::members,0,2}).body == "1:2:2" && !guild.request(role,{Op::members,0,3}).body,"paging");
    guild.receive(role,Op::vote,{{4,Value{std::string{}}},{5,row(3)},{6,n(2)},{7,n(1)}});
    require(guild.request(role,{Op::ballot,3}).body == "1:2:3" &&
            guild.reply(role,Op::ballot,"").body == "1:2:1","vote refresh");
    require(guild.request(role,{Op::land}).body == "2", "territory");
    guild.receive(role,Op::land,{{1,n(1)},{2,Value{List{Value{Object{{2,n(3)},{8,n(0)}}}}}}});
    require(guild.request(role,{Op::castle,3,0,true}).body == "2:3" &&
            guild.request(role,{Op::tax,3,5}).body == "2:3:5","territory changes");
    auto invite = guild.invitation(role,Op::apply,"3:owner:5:name");
    require(invite && guild.answer(role,*invite,true).body == "1:3:5:2","application");
    if (argc > 1) {
        for (int rank : {0,1,2,3}) for (int id : {1,3,4}) for (int value : {0,1,2,3,5,50,100,101}) {
            role.rank = rank;
            for (auto op : {Op::donate,Op::withdraw,Op::profit,Op::kick,Op::rank,Op::ask,Op::members,
                            Op::castle,Op::tax,Op::ballot,Op::vote,Op::shares,Op::offices})
                std::cout << guild.request(role,{op,id,value,true}).body.value_or("-") << '\n';
        }
    }
    require(guild.reply(role,Op::kick,"1").body == "1:0:1" && role.guild==0 && role.rank==0,"member refresh");
    guild.clear();
    require(!guild.snapshot() && !guild.request(role,{Op::tax,3,4}).body,"close");
}
