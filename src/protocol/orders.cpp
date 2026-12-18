#include <ktmcore/protocol/orders.hpp>

namespace ktmcore::protocol {
using serialization::Object;
using serialization::Value;

std::vector<std::string> StoreOrders::initialize(std::vector<std::string> ids, bool disabled) {
    if (disabled || ids.empty() || catalog_) return {};
    products_.insert(products_.end(),ids.begin(),ids.end());
    return products_;
}

void StoreOrders::initialized(std::map<std::string,Product> products, bool extensions) {
    catalog_ = std::move(products);
    extensions_ = extensions;
}

std::string StoreOrders::price(const std::string& id) const {
    if (!catalog_ || !catalog_->contains(id)) return {};
    return catalog_->at(id).price;
}

std::optional<Object> StoreOrders::request(const std::string& id, const OrderContext& context) {
    if (!ready() || !catalog_->contains(id) || !catalog_->at(id).available || context.platform == "IOS") {
        failed();
        return {};
    }
    stage_ = OrderStage::request;
    const auto& transaction = catalog_->at(id).transaction;
    return Object{{1,Value{context.role}},{2,Value{context.token}},{3,transaction ? Value{*transaction} : Value{}},
                  {4,Value{id}},{5,Value{context.server}},{6,Value{context.device}},{7,Value{context.platform}}};
}

Object StoreOrders::receipt(std::string receipt, const OrderContext& context) {
    stage_ = OrderStage::verify;
    return {{1,Value{context.role}},{2,Value{context.token}},{3,Value{order_}},
            {4,Value{std::move(receipt)}},{5,Value{context.zone}}};
}

OrderMessage StoreOrders::response(bool verify, bool connected, bool empty, std::optional<OrderResult> result) {
    stage_ = OrderStage::idle;
    if (!connected) return {verify ? OrderNotice::none : OrderNotice::network};
    if (empty) return {OrderNotice::unavailable};
    if (!result || result->status > 0) return {};
    if (result->status < 0) return {OrderNotice::error,result->text};
    if (verify) return {OrderNotice::success,result->text};
    if (result->product.empty() || result->order.empty()) return {};
    order_ = result->order;
    return {OrderNotice::product,{},result->product,order_};
}
} // namespace ktmcore::protocol
