#include <ktmcore/protocol/dispatch.hpp>
#include "test_support.hpp"

int main() {
    using namespace ktmcore::protocol;
    const ktmcore::serialization::Bytes text{'a', ':', 'b'};
    DispatchTable table;
    require(table.configure({2,4,9,11,65535,65536}, {{3,':'}}, {7}), "valid rules");
    require(table.accepts(2,{}) && table.accepts(10,{}) && table.accepts(65535,{}), "inside ranges");
    require(!table.accepts(4,text) && !table.accepts(8,text) && !table.accepts(-1,text), "outside ranges");
    require(table.accepts(3,text) && !table.accepts(3,{}), "text delimiter");
    require(table.accepts(7,{}), "binary extension");
    for (const auto& ranges : std::vector<std::vector<std::uint32_t>>{
            {1}, {3,2}, {2,2}, {2,5,4,6}, {2,65537}}) {
        require(!table.configure(ranges, {}, {}), "invalid boundaries");
        require(table.accepts(7,{}), "failed configuration changed the rules");
    }
}
