#pragma once
#include <ktmcore/state/storage.hpp>
namespace ktmcore::state {
struct GoodsEvent {
    std::optional<StorageEvent> event={};
    bool reload=false,bag=false,hint=false;
    protocol::StorageRefusal refusal=protocol::StorageRefusal::none;
};
struct WarehouseFlags { bool opening=false,changed=false; };
class Goods {
    std::optional<std::int64_t> actor;
    Storage::Rows early;
    WarehouseFlags flags;
public:
    Storage storage;
    std::int64_t silver=0;
    void entering();
    void bind(std::int64_t id,Storage::Rows bag);
    GoodsEvent add(serialization::Object entry,bool active);
    GoodsEvent delta(std::span<const std::uint8_t>,bool active);
    // Command 174, sent before the same item is added at its new site.
    GoodsEvent moved(std::string_view text,bool active);
    GoodsEvent reload(int command,std::span<const std::uint8_t>,const serialization::Schema&,bool active);
    std::optional<std::int64_t> balance(int command,std::string_view text);
    WarehouseFlags snapshot();
};
} // namespace ktmcore::state
