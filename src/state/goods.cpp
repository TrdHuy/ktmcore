#include <ktmcore/state/goods.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::state {
using protocol::detail::number;
void Goods::entering() {
    actor.reset();
    early.clear();
    (void)storage.replace(0,{});
}
void Goods::bind(std::int64_t id,Storage::Rows bag) {
    actor=id;
    (void)storage.replace(0,std::move(bag));
    for (auto& row:early) add(std::move(row),false);
    early.clear();
}
GoodsEvent Goods::add(serialization::Object entry,bool active) {
    if (!actor) {
        early.push_back(std::move(entry));
        return {};
    }
    auto site=number(entry,7);
    if (!site || (*site!=0 && *site!=1)) return {};
    auto event=storage.add(entry,*actor,int(*site));
    if (!event) return {};
    if (*site) flags.changed=true;
    bool hint=active && event->amount>0;
    return {std::move(event),false,active && !*site,hint};
}
GoodsEvent Goods::delta(std::span<const std::uint8_t> packet,bool active) {
    if (auto parsed=serialization::decode_direct(packet,8)) {
        if (auto refusal=protocol::storage_refusal(std::int32_t((*parsed)[0]));refusal!=protocol::StorageRefusal::none)
            return {.refusal=refusal};
    }
    auto event=storage.change(0,packet);
    bool bag=true;
    if (event) {
        if (storage.move_to_warehouse(*number(event->row,1))) {
            event->amount=0;
            flags.changed=true;
        }
    } else {
        event=storage.change(1,packet);
        if (!event) return {};
        flags.changed=true;
        bag=*number(event->row,7)!=1;
    }
    bool hint=active && event->amount>0;
    return {std::move(event),false,active && bag,hint};
}
GoodsEvent Goods::moved(std::string_view text,bool active) {
    auto db=protocol::storage_value(text);
    auto gone=db && actor ? storage.remove(*db) : std::nullopt;
    if (!gone) return {};
    auto& [site,row]=*gone;
    if (site) flags.changed=true;
    return {StorageEvent{std::move(row),0,{},0},false,active && !site,false};
}
GoodsEvent Goods::reload(int command,std::span<const std::uint8_t> data,const serialization::Schema& schema,bool active) {
    bool bag=command==237;
    if (bag ? !actor : command!=206 && command!=244) return {};
    if (!storage.load(bag?0:1,data,schema)) return {};
    if (!bag) {
        flags.changed=true;
        flags.opening|=command==206;
    }
    return {{},true,bag && active,false};
}
std::optional<std::int64_t> Goods::balance(int command,std::string_view text) {
    if (command!=762 && command!=764) return {};
    auto amount=protocol::storage_value(text);
    if (amount && command==764) silver=*amount;
    return amount;
}
WarehouseFlags Goods::snapshot() {
    auto result=flags;
    flags={};
    return result;
}
} // namespace ktmcore::state
