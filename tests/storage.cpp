#include <ktmcore/state/storage.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::serialization;
using namespace ktmcore::state;

namespace {
Object event(int site, int id) {
    Object row;
    for (int i = 1; i <= 15; ++i) row.emplace_back(i,Value{std::int64_t{i}});
    row[1].second = Value{std::int64_t{id}};
    row[6].second = Value{std::int64_t{site}};
    row[8].second = Value{std::string{"14$20"}};
    return row;
}
Bytes packet(int action, int to, int quantity) {
    return encode_direct(std::array<std::int32_t,8>{0,action,2,-1,to,quantity,6,1});
}
} // namespace

int main(int argc, char**) {
    Storage storage;
    require(!storage.add(event(1,2),3,1), "wrong actor");
    auto added = storage.add(event(1,2),1,1);
    require(added && added->amount == 5 && storage.rows(1).size() == 1, "warehouse addition");
    require(!storage.add(event(1,2),1,1) && !storage.add(event(0,3),1,1), "wrong site or duplicate");
    require(!storage.change(1,Bytes{0xff}), "truncated delta ignored");
    auto moved = storage.change(1,packet(3,0,8));
    require(moved && moved->amount == 0 && storage.rows(0).size() == 1 && storage.rows(1).empty(), "move to bag");
    auto delta = storage.change(0,packet(3,0,12));
    require(delta && delta->amount == 4, "bag quantity increase");
    require(storage.change(0,packet(3,0,0)).has_value() && storage.rows(0).empty(), "delete");
    require(!storage.load(1,Bytes{0xff},{}), "invalid list");
    const Schema schema{{"items",{{"*row"},{{1,Value{List{}}}}}},{"row",{{"int"},{}}}};
    require(storage.load(1,Bytes{10,2,8,9},schema) && storage.rows(1).size() == 1, "load list");
    require(!storage.load(1,Bytes{10,2,8},schema) && storage.rows(1).size() == 1, "atomic decode");
    require(storage.load(1,{},schema) && storage.rows(1).empty(), "empty list");
    require(!storage.replace(-1,{}) && !storage.change(2,{}) && storage.rows(2).empty(), "bounded site");
    if (argc == 1) return 0;
    for (int site : {0,1}) {
        for (int action = 0; action <= 6; ++action) {
            for (int quantity : {0,3,8}) {
                Storage sample;
                auto entry = sample.add(event(site,2),1,site);
                auto result = sample.change(site,packet(action,0,quantity));
                require(entry && result, "fixture");
                std::cout << site << ' ' << action << ' ' << quantity << ' ' << entry->amount << ' '
                          << result->amount << ' ' << sample.rows(0).size() << ' ' << sample.rows(1).size() << '\n';
            }
        }
    }
}
