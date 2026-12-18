#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
namespace ktmcore::session {
using namespace serialization;
using namespace protocol;
void World::windows(const Frame& frame,const Schema& schema,WorldEvent& out) {
    auto cmd=frame.command;
    auto& body=frame.body;
    auto leader=character.role.number(1);
    if (cmd==137) {
        auto packet=decode_message(schema,"change_equip_data",body,{1});
        if (!packet) return;
        state::Entity row(std::move(*packet));
        std::optional<Art> art;
        if (auto value=detail::field(row.fields,2))
            if (auto record=std::get_if<Object>(&value->data)) {
                state::Entity item(*record);
                art=Art{item.number(3),item.number(2),item.number(4),item.number(13)};
            }
        auto id=row.number(1);
        auto delta=appearance(leader,id,row.number(3),art);
        if (!delta) return;
        if (delta->local) {
            out.equip=delta;
            return;
        }
        auto actor=character.actor(id);
        if (!actor || !actor->appearance) return;
        auto& snapshot=*actor->appearance;
        snapshot.gear[delta->index]=delta->art?delta->art->item:-1;
        if (delta->weapon) {
            snapshot.forge=delta->art?delta->art->forge:0;
            snapshot.series=delta->art?delta->art->series:0;
        }
        if (player_stage.live.contains(id)) {
            out.gear=id;
            out.appearance=snapshot;
        }
        return;
    }
    using Action=WindowEvent::Action;
    WindowEvent event;
    static const WindowRule rules[]={{"UIEnhance",true,0},{"UICrystalStoneSynthesis",true,0},
        {"UISplitEquipCrystalStones",true,2},{"UISplitCrystalStone",true,2},{"UISignetEnhance",false,0},
        {"UICreateGuild",false,0},{"UICreateFamily",false,0},{"UIFamilyList",false,0},{"UIGiftCode",false,0},
        {"UIEquipLevelUp",false,0},{"UIEquipRefineToFS",false,0}};
    if (cmd==50045) {
        event.name.assign(body.begin(),body.end());
        if (!accepts_window(rules,event.name,0,true)) return;
        event.action=Action::close;
    } else if (cmd==50044) {
        auto data=decode_message(schema,"g2_c_open_ui",body,{1});
        if (!data) return;
        auto first=detail::field(*data,1),second=detail::field(*data,2);
        auto name=first?std::get_if<std::string>(&first->data):nullptr;
        auto args=second?std::get_if<List>(&second->data):nullptr;
        if (!name || !accepts_window(rules,*name,args?args->size():0)) return;
        if (*name=="UIFamilyList") {
            event.action=Action::list_family;
            auto text=Family::list_packet(leader);
            event.request=Frame{50085,Bytes(text.begin(),text.end())};
        } else if (*name=="UICreateGuild") event.action=Action::create_guild;
        else if (*name=="UICreateFamily") event.action=Action::create_family;
        event.name=*name;
        event.data=std::move(*data);
    } else {
        auto data=decode_message(schema,cmd==50079?"g2_c_input_equip_and_materials":"g2_c_input_items",body);
        if (!data) return;
        event.action=Action::submit;
        event.data=std::move(*data);
    }
    out.window=std::move(event);
}
} // namespace ktmcore::session
