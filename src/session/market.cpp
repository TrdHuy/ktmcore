#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"

namespace ktmcore::session {
using namespace serialization;
using std::int64_t;
namespace {
template<class T>
const T* get(const Object& row,int tag) {
    auto value=protocol::detail::field(row,tag);
    return value?std::get_if<T>(&value->data):nullptr;
}
protocol::Offer offer(const Object& sheet,int64_t role) {
    protocol::Offer result;
    if (role<INT32_MIN || role>INT32_MAX) return result;
    auto id=int(role);
    if (auto rows=get<Object>(sheet,4))
        if (auto items=get<List>(*rows,id)) result.items=*items;
    if (auto rows=get<Object>(sheet,5))
        if (auto amount=get<int64_t>(*rows,id)) result.silver=*amount;
    if (auto rows=get<Object>(sheet,6))
        if (auto lock=get<int64_t>(*rows,id)) result.lock=int(*lock);
    return result;
}
} // namespace
void World::market(const Frame& f,const Schema& schema,WorldEvent& out) {
    auto& role=character.role;
    auto me=role.number(1);
    auto text=[&] { return std::string(f.body.begin(),f.body.end()); };
    switch (f.command) {
    case 128: {
        // GameServer ProcessSpriteNPCBuyCmd: status:CountLess:shopOfferId.
        // A normal purchase (0) differs from a buyback (1). Preserve the
        // correlated terminal receipt without mutating the wallet from it.
        const auto raw=text();auto parts=split_fields(raw);
        if(parts.size()==3){
            auto status=parse_integer(parts[0]),remaining=parse_integer(parts[1]),id=parse_integer(parts[2]);
            if(status&&remaining&&id&&(*status==-1||*status==0||*status==1)&&*remaining>=0&&*id>0)
                out.shop_purchase=WorldEvent::ShopPurchase{*status,*remaining,*id};
        }
        shop.recovered(raw);
        break;
    }
    case 129:
        if (auto row=decode_message(schema,"g2_c_player_sell_item_to_npcshop",f.body)) {
            if (auto silver=get<int64_t>(*row,3)) role.set(41,*silver);
            if (auto item=get<Object>(*row,2)) shop.sold(*item);
        }
        break;
    case 172: {
        std::set<int64_t> peers;
        for (auto& [id,actor]:character.peers) peers.insert(id);
        out.trade=trade.receive(text(),me,peers);
        break;
    }
    case 173:
        if (auto row=decode_message(schema,"exchange_data",f.body,{2,3})) {
            state::Entity data(std::move(*row));
            auto a=data.number(2),b=data.number(3);
            (void)trade.update(me,{data.number(1),a,b,offer(data.fields,a),offer(data.fields,b)});
        }
        break;
    case 175: {
        auto ride=get<bool>(role.fields,54);
        out.stall=stalls.response(text(),me,ride && *ride);
        break;
    }
    case 176:
        if (auto row=decode_message(schema,"stall_data",f.body,{2})) stalls.inventory(me,std::move(*row));
        break;
    case 177:
        if (auto notice=stalls.announce(text(),me,true);notice && character.peers.contains(notice->first))
            protocol::detail::write(character.peers.at(notice->first)->fields,33,{std::move(notice->second)});
        break;
    case 50032:
        if (auto row=decode_message(schema,"shop_tab",f.body,{2})) shop.open(std::move(*row));
        break;
    case 50043:
        if (auto row=decode_message(schema,"token_shop",f.body)) shop.catalog(std::move(*row));
        break;
    case 50200: out.top_up=protocol::Shop::top_up(text()); break;
    }
}
} // namespace ktmcore::session
