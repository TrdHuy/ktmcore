#include <ktmcore/protocol/orders.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::protocol;
using namespace ktmcore::serialization;

int main(int argc, char**) {
    StoreOrders store;
    require(store.initialize({"a"},true).empty() && store.initialize({"a"},false).size() == 1
            && store.initialize({"b"},false).size() == 2, "inactive platform");
    auto catalog = std::map<std::string,Product>{{"a",{"1",true,"sample"}},{"b",{"2",false,{}}}};
    store.initialized(catalog,true);
    require(store.initialize({"b"},false).empty() && store.price("a") == "1" && store.price("x").empty(),
            "catalog retained");
    const OrderContext ctx{4,5,6,"example","local","TEST"};
    require(!store.request("b",ctx) && store.request("a",ctx)->size() == 7,"available");
    require(store.loading() == OrderStage::request, "pending request");
    require(store.response(false,true,false,OrderResult{0,"","a","abc"}).type == OrderNotice::product &&
            store.loading() == OrderStage::idle, "validated response");
    require(store.receipt("sample",ctx).at(2).second == Value{std::string{"abc"}} &&
            store.loading() == OrderStage::verify,"order identity");
    require(store.response(true,true,false,OrderResult{0,"ok","",""}).type == OrderNotice::success,
            "verify success");
    if (argc == 1) return 0;
    for (bool verify : {false,true}) for (bool connected : {false,true})
        for (bool empty : {false,true}) for (int status : {-1,0,1}) {
            auto msg = store.response(verify,connected,empty,OrderResult{status,"x","a","abc"});
            std::cout << (msg.type != OrderNotice::none) << ' ' << (msg.type == OrderNotice::product) << '\n';
        }
}
