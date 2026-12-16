#include <ktmcore/session/outgoing.hpp>
#include <ktmcore/protocol/inventory.hpp>
#include <ktmcore/state/scene.hpp>
#include "../text.hpp"
namespace ktmcore::session {
using namespace serialization;
using std::to_string;
namespace {
Frame text(int cmd,const std::string& body){return {cmd,Bytes(body.begin(),body.end())};}
} // namespace
Outgoing::Packet Outgoing::encode(int cmd,std::string_view layout,const Object& row) const {
    auto body=encode_message(schema,layout,row);
    if (!body) return {};
    return Frame{cmd,std::move(*body)};
}
Outgoing::Packet Outgoing::sit(Number x,Number y,Number direction,Number now) const {
    if (!active) return {};
    return encode(50008,"c2_g_sprite_change_action",state::sit(x,y,direction,now));
}
Outgoing::Packet Outgoing::move(Number x,Number y,Number a,Number b,std::string path) const {
    if (!active) return {};
    return encode(107,"sprite_move_data",{{1,{role}},{2,{x}},{3,{y}},{4,{a}},{5,{b}},{6,{std::move(path)}}});
}
Outgoing::Packet Outgoing::stop(Number x,Number y,Number direction,Number now) const {
    if (!active) return {};
    return encode(413,"sprite_stop_move",{{1,{role}},{2,{x}},{3,{y}},{4,{now}},{6,{direction}}});
}
Outgoing::Packet Outgoing::cast(Number skill,Number direction,Number target,Number x,Number y) const {
    if (!active) return {};
    return encode(45009,"c2_g_use_skill",{{1,{skill}},{2,{direction}},{3,{target}},{4,{x}},{5,{y}}});
}
Outgoing::Packet Outgoing::use(const std::vector<Number>& ids) const {
    if (!active || ids.empty()) return {};
    List list;
    for(auto id:ids) list.push_back({id});
    return encode(160,"cs_spr_use_goods",{{1,{role}},{2,{std::move(list)}}});
}
Outgoing::Packet Outgoing::allocate(const std::vector<Number>& points) const {
    if (!active) return {};
    Bytes data;
    auto add=[&](std::uint32_t tag,Number value){return !value || append_field(data,{tag,std::uint64_t(value)});};
    if (!add(1,role)) return {};
    for (std::size_t i=0;i<points.size();++i) if (!add(i+2,points[i])) return {};
    return Frame{516,std::move(data)};
}
Outgoing::Packet Outgoing::revive(Number method) const {
    if (method<1 || method>3) return {};
    return encode(50011,"c2_g_client_revive",{{1,{method}}});
}
Outgoing::Packet Outgoing::chat(std::string name,std::string to,std::string body,Number channel) const {
    return encode(159,"sprite_chat",{{1,{std::move(name)}},{2,{std::move(to)}},{3,{std::move(body)}},{4,{channel}}});
}
Outgoing::Packet Outgoing::answer(Number id,Number kind,bool ok,std::u32string_view value) const {
    auto result=to_string(id)+":"+to_string(kind)+(ok?":OK:":":Cancel:");
    for (auto code:value) {
        if(code<128) result+=static_cast<char>(code);
        else result+=code>65535?"??":"?";
    }
    return text(50060,result);
}
Outgoing::Packet Outgoing::profile(std::string_view keys) const {
    auto fields=split_fields(keys,'|');
    Number skill=-1;
    if(fields.size()==10) {
        auto key=fields.front();
        while (!key.empty() && static_cast<unsigned char>(key.front())<=32) key.remove_prefix(1);
        while (!key.empty() && static_cast<unsigned char>(key.back())<=32) key.remove_suffix(1);
        auto n=parse_integer(key);
        if(n && *n>=INT32_MIN && *n<=INT32_MAX) skill=*n;
    }
    return text(50001,to_string(role)+":"+to_string(skill));
}
Outgoing::Packet Outgoing::gift(std::string code) const {return text(252,to_string(role)+":"+code);}
Outgoing::Packet Outgoing::forge(int cmd,const protocol::ForgeOrder& order) const {
    if(!active) return {};
    using Op=protocol::ForgeOp;
    if(cmd==50138) return text(cmd,to_string(order.item));
    struct Rule {int command; Op op; std::string_view layout;};
    constexpr Rule rules[]={{50047,Op::enhance,"equip_enhance"},{50048,Op::compose,"crystal_stone_compose"},
        {50049,Op::split,"crystal_stone_split"},{50075,Op::signet,"signet_enhance"},{50137,Op::refine,"g2_c_equip_refine"}};
    for (const auto& rule:rules) if(rule.command==cmd) {
        auto packet=encode(cmd,rule.layout,protocol::forge_fields(rule.op,order));
        if (packet && !packet->body.empty()) return packet;
    }
    return {};
}
Outgoing::Packet Outgoing::submission(bool gear,Object item,List rows,std::string tag) const {
    return encode(gear?50079:50078,gear?"c2_g_input_equip_and_materials":"c2_g_input_items",
        protocol::submission(gear,{std::move(item)},{std::move(rows)},{std::move(tag)}));
}
} // namespace ktmcore::session
