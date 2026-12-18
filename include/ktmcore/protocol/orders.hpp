#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
enum class OrderStage { idle, request, verify };
enum class OrderNotice { none, network, unavailable, error, product, success };
struct Product {
    std::string price;
    bool available;
    std::optional<std::string> transaction;
};
struct OrderContext {
    std::int64_t role, server, zone;
    std::string token, device, platform;
};
struct OrderResult {
    std::int64_t status;
    std::string text, product, order;
};
struct OrderMessage {
    OrderNotice type = OrderNotice::none;
    std::string text{}, product{}, order{};
};

// Formats messages only. The host owns any store interaction and account state.
class StoreOrders {
public:
    [[nodiscard]] std::vector<std::string> initialize(std::vector<std::string> ids, bool disabled);
    void initialized(std::map<std::string,Product> products, bool extensions);
    [[nodiscard]] bool ready() const { return catalog_ && extensions_; }
    [[nodiscard]] OrderStage loading() const { return stage_; }
    [[nodiscard]] std::string price(const std::string& id) const;
    void failed() { stage_ = OrderStage::idle; }
    [[nodiscard]] std::optional<serialization::Object> request(const std::string& id, const OrderContext& context);
    [[nodiscard]] serialization::Object receipt(std::string receipt, const OrderContext& context);
    [[nodiscard]] OrderMessage response(bool verify, bool connected, bool empty, std::optional<OrderResult> result);
private:
    std::vector<std::string> products_;
    std::optional<std::map<std::string,Product>> catalog_;
    bool extensions_ = false;
    std::string order_;
    OrderStage stage_ = OrderStage::idle;
};
} // namespace ktmcore::protocol
