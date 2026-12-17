#pragma once

#include <ktmcore/protocol/inventory.hpp>

namespace ktmcore::protocol {
struct StallRequest {
    int action;
    std::int64_t id = -1, price = -1, vendor = -1, kind = -1, amount = -1;
    std::string text{};
};
enum class StallMode { name, sell, buy };
struct StallView { StallMode mode; serialization::Object data; };
enum class StallError { none, riding, missing_inventory, missing_vendor, server };
struct StallReply {
    std::optional<std::string> body;
    StallError error = StallError::none;
    std::int64_t status = 0, action = 0;
};

class Stalls {
public:
    void clear();
    void inventory(std::int64_t role, serialization::Object data);
    [[nodiscard]] std::optional<std::pair<std::int64_t,std::string>> announce(
        std::string_view text, std::int64_t role, bool nearby);
    StallReply request(std::int64_t role, const StallRequest& request, bool riding, bool nearby = false);
    StallReply response(std::string_view text, std::int64_t role, bool riding);
    [[nodiscard]] std::optional<StallView> snapshot();
    [[nodiscard]] const std::string& title() const { return title_; }
private:
    void visit(std::int64_t owner);
    void publish();
    std::string title_;
    serialization::Object mine_, other_;
    std::int64_t vendor_ = 0;
    bool confirmed_ = false, visible_ = false, browsing_ = false;
    std::optional<StallView> pending_;
};

struct SaleKey { std::int64_t owner, kind, index, count, binding, forge; };
struct ShopView { bool open; serialization::Object tab; };
class Shop {
public:
    void open(serialization::Object tab);
    void close();
    void catalog(serialization::Object data);
    void close_catalog();
    void recovered(std::string_view text);
    void sold(serialization::Object row);
    [[nodiscard]] std::optional<ShopView> snapshot();
    [[nodiscard]] std::optional<serialization::Object> take_catalog();
    [[nodiscard]] std::optional<std::string> buy(std::int64_t role, std::int64_t id, std::int64_t count) const;
    [[nodiscard]] std::optional<std::string> recover(std::int64_t role, std::int64_t id) const;
    [[nodiscard]] std::optional<std::string> sell(std::int64_t role, std::int64_t id, Item item, SaleKey key) const;
    [[nodiscard]] std::optional<std::string> purchase(std::int64_t role, std::int64_t id, std::int64_t count,
                                                      int group, std::int64_t store, std::int64_t coupon) const;
    [[nodiscard]] std::optional<std::string> pack(std::string_view id) const;
    [[nodiscard]] static bool top_up(std::string_view response);
    // The open shop tab as last received or changed, without consuming a snapshot.
    [[nodiscard]] const serialization::Object& tab() const { return tab_; }
private:
    serialization::Object tab_, catalog_;
    bool changed_ = false, opening_ = false, fresh_ = false;
};
} // namespace ktmcore::protocol
