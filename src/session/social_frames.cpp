#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"

namespace ktmcore::session {
using namespace serialization;
using state::Entity;
using protocol::Person;
namespace {
std::vector<Object> rows(const Object& row,int index) {
    std::vector<Object> result;
    auto field=protocol::detail::field(row,index);
    auto list=field?std::get_if<List>(&field->data):nullptr;
    if (list) for (auto& item:*list)
        if (auto data=std::get_if<Object>(&item.data)) result.push_back(*data);
    return result;
}
Person person(const Entity& row) {
    return {row.number(2),row.text(3),row.number(7),row.number(24),row.number(8),row.number(9),
            row.number(11),row.number(12),row.number(25),row.number(5),row.number(4),row.number(17),
            row.number(26),{row.number(15),row.number(16),row.number(18),row.number(19)}};
}
Person member(const Entity& row) {
    return {row.number(1),row.text(8),row.number(10),row.number(2),row.number(3),row.number(4),
            row.number(5),row.number(6),row.number(17),row.number(9),0,row.number(14),0,
            {row.number(12),row.number(13),row.number(15),row.number(16)}};
}
} // namespace
void World::social(const Frame& frame,const Schema& schema,bool active,WorldEvent& out) {
    using protocol::DuelOp;
    using protocol::TeamText;
    auto cmd=frame.command;
    auto& role=character.role;
    auto me=role.number(1);
    auto text=[&]{return std::string(frame.body.begin(),frame.body.end());};
    auto decode=[&](std::string_view name,std::vector<std::uint32_t> required={}) {
        return decode_message(schema,name,frame.body,std::move(required));
    };
    switch(cmd) {
    case 142:
        if (auto list=decode("friends")) contacts.load(rows(*list,1));
        return;
    case 143:
        if (auto row=decode("friend_data",{1})) out.contact=contacts.add(std::move(*row));
        return;
    case 144: out.contact=contacts.remove(text()); return;
    case 145: out.contact=contacts.decline(text(),me); return;
    case 146:
        if (auto row=decode("role_data_mini",{2,3})) out.contact=contacts.invite(std::move(*row));
        return;
    case 365:
        if (auto list=decode("mail")) mail.load(rows(*list,1));
        return;
    case 366:
        if (auto row=decode("mail_data",{1});!row || !mail.read(*row)) out.mail_error=-100;
        return;
    case 367: case 368:
        out.mail_error=mail.acknowledge(cmd==367?protocol::MailAction::claim:protocol::MailAction::erase,text());
        return;
    }
    static const std::map<int,DuelOp> duels{{50034,DuelOp::invite},{50036,DuelOp::start},
        {50037,DuelOp::finish},{50053,DuelOp::mark},{50054,DuelOp::unmark},{50139,DuelOp::attack}};
    if (auto it=duels.find(cmd);it!=duels.end()) {
        out.duel=duel.receive(it->second,text(),me,active);
        return;
    }
    static const std::map<int,TeamText> operations{{50016,TeamText::invite},{50017,TeamText::create},
        {50019,TeamText::decline},{50022,TeamText::promote},{50025,TeamText::leave},{50026,TeamText::peer}};
    if (auto it=operations.find(cmd);it!=operations.end()) {
        auto before=team.serial();
        auto payload=text();
        auto change=team.text(it->second,payload,me);
        out.invited=team.serial()!=before;
        if (cmd==50026) {
            if (change && character.peers.contains(change->id)) {
                auto& peer=*character.peers.at(change->id);
                peer.set(34,change->team);
                peer.set(35,change->leader);
            }
            return;
        }
        if (cmd==50022 && payload.find(':')!=std::string::npos && parse_integer(payload.substr(0,payload.find(':')))) {
            for (auto& row:team.members().rows) if (character.peers.contains(row.id))
                character.peers.at(row.id)->set(35,team.leader());
        }
        if (cmd==50017 && team.id()>=0 && team.leader()==me && !role.fields.empty())
            team.local({me,role.text(2),role.number(5),role.number(12),role.number(13),role.number(14),
                        role.number(16),role.number(17),role.number(24),role.number(4)});
    } else if (cmd==50023) {
        if (auto list=decode("team_change")) {
            std::vector<std::array<std::int64_t,8>> attributes;
            for (auto& row:rows(*list,1)) {
                auto& data=attributes.emplace_back();
                for (int key=1;key<=8;++key)
                    if (auto n=protocol::detail::number(row,key)) data[key-1]=*n;
            }
            team.attributes(attributes);
        }
    } else if (cmd==50018 || cmd==50020) {
        if (auto list=decode("team_info")) {
            std::vector<Person> members;
            for (auto& row:rows(*list,3)) members.push_back(person(Entity(std::move(row))));
            Entity info(std::move(*list));
            team.load(info.number(1),info.number(2),members,cmd==50020,me);
        }
    } else if (cmd==50027) {
        if (auto row=decode("role_data_mini")) team.applicant(person(Entity(std::move(*row))));
    } else if (auto row=decode("team_member_changed")) {
        Entity data(std::move(*row));
        team.apply(member(data),int(data.number(7)),cmd==50021,me);
    }
    if (!role.fields.empty()) {
        role.set(34,team.id());
        role.set(35,team.leader());
    }
}
} // namespace ktmcore::session
