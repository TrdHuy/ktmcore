#include <ktmcore/serialization/layouts.hpp>
#include <ktmcore/protocol/boards.hpp>
#include "test_support.hpp"

using namespace ktmcore::serialization;
using namespace ktmcore::protocol;

int main() {
    auto schema = build_schema({
        {"batch","*entry",{{1,Value{List{}}}}},
        {"entry","int text %text -",{{1,Value{std::int64_t{-1}}}}},
        {"other","int",{}}
    });
    require(schema && !build_schema({{"entry","missing",{}}}) &&
            !build_schema({{"x","int",{}},{"x","text",{}}}) &&
            !build_schema({{"x","int",{{2,Value{}}}}}),"schema consistency");
    require(!build_schema({{"x","int  text",{}}}) && !build_schema({{"x","**text",{}}}), "bad token");
    require(build_schema({{"row","%*int *row -",{}}}).has_value(),"recursive layout");
    auto nested = build_schema({{"child","int text",{{2,Value{std::string{}}}}},
                                {"parent","child",{{1,Value{Object{}}}}}});
    require(nested.has_value(),"forward defaults");
    auto parent = decode_message(*nested,"parent",{});
    require(parent && std::get<Object>(parent->at(0).second.data).size()==2,"expand nested default");
    auto cyclic = build_schema({{"recursive","recursive",{{1,Value{Object{}}}}}});
    require(cyclic && !decode_message(*cyclic,"recursive",{}),"reject unbounded default");
    Boards boards({{2,20}},{{1,"batch"},{20,"other"}},1);
    require(boards.request(2) == 20 && !boards.request(3), "lookup");
    require(!boards.decode(*schema,1,{}) && !boards.decode(*schema,9,{}) &&
            !boards.decode(*schema,20,Bytes{0xff}), "invalid boards");
    require(boards.decode(*schema,20,{}).has_value(), "non-team defaults");
    auto result = boards.decode(*schema,1,Bytes{10,2,8,3});
    require(result.has_value(),"batch row");
    TeamStanding initial{3,{},std::make_shared<Object>()};
    auto copy = initial;
    copy.id++;
    copy.members->emplace_back(1,Value{std::string{"name"}});
    require(initial.id == 3 && initial.members->size() == 1, "shallow member reference");
}
