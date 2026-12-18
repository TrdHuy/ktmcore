#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::session {
using namespace serialization;
void World::groups(const Frame& frame,const Schema& schema,WorldEvent& out) {
    using Op=protocol::GuildOp;
    using Update=protocol::FamilyUpdate;
    auto text=[&]{return std::string(frame.body.begin(),frame.body.end());};
    auto decode=[&](std::string_view layout,std::vector<std::uint32_t> required={}) {
        return decode_message(schema,layout,frame.body,std::move(required));
    };
    auto cmd=frame.command;
    if (cmd==50109 && !guild.land_open()) return;
    switch (cmd) {
    case 50082: family.created(); return;
    case 50084: case 50089: case 50090:
        (void)family.update(cmd==50084?Update::kick:cmd==50089?Update::rank:Update::application,text());
        return;
    case 50085:
        if (family.listing()) return;
        if (auto data=decode("families")) {
            auto f=protocol::detail::field(*data,1);
            auto list=f?std::get_if<List>(&f->data):nullptr;
            std::vector<Object> rows;
            if (list) for (auto& item:*list)
                if (auto row=std::get_if<Object>(&item.data)) rows.push_back(*row);
            family.list(std::move(rows));
        } else out.unavailable=true;
        return;
    case 50087:
        if (auto data=decode("change_slogen_family"))
            if (auto notice=protocol::detail::field(*data,2)) family.notice(*notice);
        return;
    case 50092:
        if (family.opened()) return;
        if (auto data=decode("family",{1})) family.load(std::move(*data));
        else out.unavailable=true;
        return;
    }
    auto& actor=character.role;
    protocol::GuildRole role{actor.number(1),actor.number(6),actor.number(8),
                             actor.number(38),actor.number(39),actor.number(7)};
    if (cmd==50116 || cmd==50118) {
        out.invitation=protocol::Guild::invitation(role,cmd==50116?Op::apply:Op::recruit,text());
        return;
    }
    struct Form { Op op; std::string_view layout; };
    static const std::map<int,Form> forms{
        {50101,{Op::open,"guild_infomation"}},{50102,{Op::members,"guild_member_data"}},
        {50105,{Op::vote,"guild_vote_info"}},{50106,{Op::offices,"office_rank_info"}},
        {50109,{Op::land,"territory_info"}},{50114,{Op::slogan,"guild_change_slogan"}},
        {50115,{Op::shares,"guild_share_info"}}};
    if (auto it=forms.find(cmd);it!=forms.end()) {
        auto [op,name]=it->second;
        auto fields=cmd==50101?decode(name,{1}):decode(name);
        if (fields) guild.receive(role,op,std::move(*fields));
        else out.unavailable=cmd!=50114;
        return;
    }
    static const std::map<int,Op> replies{
        {50100,Op::create},{50103,Op::rank},{50104,Op::kick},{50107,Op::ballot},
        {50108,Op::donate},{50110,Op::castle},{50111,Op::tax},{50113,Op::profit},{50120,Op::withdraw}};
    auto it=replies.find(cmd);
    if (it==replies.end()) { out.handled=false; return; }
    out.query=guild.reply(role,it->second,text());
    if (actor.number(6)!=role.guild) actor.set(6,role.guild);
    if (actor.number(38)!=role.rank) actor.set(38,role.rank);
}
} // namespace ktmcore::session
