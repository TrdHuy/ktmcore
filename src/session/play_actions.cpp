#include <ktmcore/session/play_actions.hpp>
#include "../protocol/fields.hpp"
namespace ktmcore::session {
using namespace serialization;
using std::to_string;
ActionResult perform(Receiver& r,const Schema& schema,const PlayAction& a,const Send& send) {
    using enum ActionResult;
    using enum PlayAction::Kind;
    if (!r.context.active) return ignored;
    auto& actor=r.world.character.role;
    auto role=to_string(actor.number(1));
    auto value=to_string(a.id);
    auto emit=[&](int command,const std::string& data) {
        return send && send(command,{reinterpret_cast<const std::uint8_t*>(data.data()),data.size()})?sent:failed;
    };
    switch(a.kind) {
    case bonus_claim: return emit(50071,role+":2");
    case abandon: return emit(156,role+":"+to_string(a.db)+":"+value);
    case title: return emit(50130,value);
    case swap_set: return emit(50077,"");
    case craft:
        if (emit(50058,value)==failed) return failed;
        if (a.profession) r.world.craft.sent(a.id,*a.profession);
        return sent;
    case portrait: return emit(50055,value);
    case specials: return emit(50150,"");
    case territories: return emit(50123,"");
    case talk: return emit(50004,value);
    case take: return emit(150,role+":"+to_string(a.db)+":"+value);
    case collect: return emit(50041,value);
    case mount: return emit(50046,"");
    case challenge: {
        std::string ascii;
        for (auto c:a.answer) ascii+=c<128?char(c):'?';
        return emit(50153,ascii);
    }
    case second_password: return emit(50140,a.text);
    case save_settings:
        protocol::detail::write(actor.fields,53,{a.text});
        return emit(50014,a.text);
    case travel: {
        auto data=encode_message(schema,"c2_g_auto_path_change_map",{{1,{a.id}},{2,{a.db}},{3,{a.use_npc}}});
        return data && send && send(50038,*data)?sent:failed;
    }
    case distribute: {
        auto data=encode_message(schema,"c2_g_distribute_skill_point",{{1,{a.id}},{2,{a.changes}}});
        return data && !data->empty() && send && send(45001,*data)?sent:failed;
    }
    case pk_mode:
        if (a.id<0 || a.id>6 || a.id==5) return ignored;
        return emit(151,role+":"+value);
    case sort_bag:
        if (!a.automatic && r.world.goods.storage.rows(0).empty()) return ignored;
        return emit(237,role);
    case fight: return a.confirmed?emit(50052,value):ignored;
    case save_auto:
        protocol::detail::write(actor.fields,52,{a.text});
        if (emit(50015,a.text)==failed) return failed;
        return a.from_panel?emit(50015,a.text):sent;
    }
    return ignored;
}
} // namespace ktmcore::session
