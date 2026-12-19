#include <ktmcore/session/world.hpp>
#include "../text.hpp"

namespace ktmcore::session {
using namespace serialization;
void World::profile(const Frame& frame,const Schema& schema,ProfileUpdate& out) {
    auto cmd=frame.command;
    auto& body=frame.body;
    auto decode=[&](std::string_view name,std::vector<std::uint32_t> required={}) {
        return decode_message(schema,name,body,std::move(required));
    };
    switch(cmd) {
    case 151: case 152: case 516: {
        std::string text(body.begin(),body.end());
        auto fields=split_fields(text);
        if (fields.size()!=(cmd==151?3u:2u)) return;
        auto id=parse_integer(fields[0]),value=parse_integer(fields[1]);
        if (!id || !value) return;
        if (cmd==516) {
            // GameServer replies status:roleID. A foreign or malformed
            // receipt must not acknowledge this role's mutation.
            if (*value!=character.role.number(1)||*value<=0||(*id!=1&&*id!=-1)) return;
            out.allocated=*id==1;
            return;
        }
        auto actor=character.actor(*id);
        if (cmd==152) {
            if (actor && !actor->fields.empty()) actor->set(11,*value);
            return;
        }
        auto camp=parse_integer(fields[2]);
        if (!camp) return;
        if (actor && !actor->fields.empty()) {
            actor->set(10,*value);
            actor->set(51,*camp);
        } else if (auto mob=population.monsters.find(*id);mob!=population.monsters.end()) {
            if (mob->second) mob->second->set(12,*camp);
        } else if (auto bot=character.bots.find(*id);bot!=character.bots.end() && bot->second) {
            bot->second->set(51,*camp);
        }
        return;
    }
    case 159: out.row=decode("sprite_chat",{3}); return;
    case 50001: out.row=decode("profile",{1}); return;
    case 50002: out.tip=std::string(body.begin(),body.end()); return;
    case 50010: out.row=decode("g2_c_show_revive_frame"); return;
    case 50060: out.row=decode("g2_c_show_message_box"); return;
    case 50140: out.pin=true; return;
    case 111: out.row=decode("role_data",{1}); break;
    case 50065: out.row=decode("search"); break;
    case 50066: case 50099: out.row=decode("role_data_mini",{2}); break;
    case 50076: out.row=decode("ranking"); break;
    default: return;
    }
    if (out.row && !state::people(cmd,*out.row)) out.row.reset();
    out.unavailable=cmd==111 && !out.row;
}
} // namespace ktmcore::session
