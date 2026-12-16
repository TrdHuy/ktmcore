#include <ktmcore/protocol/forge.hpp>
#include <ktmcore/protocol/inventory.hpp>
#include "test_support.hpp"

using namespace ktmcore::protocol;

int main() {
    Item item{5,10,-1,0,0,7,0,9};
    ItemCheck expected{5,10,7,0,9,{},3};
    require(sale(2,2,2,5,item,true) == "2:5", "confirmed snapshot");
    require(sale(2,2,1,5,item,true).empty() && sale(2,2,2,5,item,false).empty(), "changed snapshot");
    require(modify(2,2,item,expected,Action::split,false,3) == "2:6:5:10:-1:0:4:9:3", "split");
    require(modify(2,2,item,expected,Action::split,false,7).empty(), "invalid split");
    require(modify(2,2,item,expected,Action::equip,false).empty(), "confirm binding");
    require(modify(2,2,item,expected,Action::equip,true) == "2:1:5:10:3:0:1:9:", "equip");
    require(modify(2,2,item,expected,Action::discard,true) == "2:0:5:10:-1:0:7:9:", "discard");
    item.index++;
    require(!current(2,item,expected), "moved");
    item.index--;
    item.slot = 116;
    expected.worn = Worn{2,116,0};
    require(modify(2,2,item,expected,Action::unequip,false) == "2:2:5:10:1116:0:1:-1:", "secondary");
    item.slot = 117;
    expected.worn->slot++;
    require(!current(2,item,expected), "bad slot");
    require(!appearance(1,1,-1,{}) && !appearance(1,2,6,{}), "invalid gear");
    require(appearance(1,1,6,{})->local, "local appearance");
    auto gear = appearance(1,2,-1,Art{3,7,2,1});
    require(gear && gear->index == 1 && gear->art->item == 7 && gear->weapon, "weapon");
    const ForgeOrder order{2,3,4,5,6,{7,8}};
    require(forge_fields(ForgeOp::compose,order).size() == 2 &&
            forge_fields(ForgeOp::refine,order).size() == 4, "field shape");
    require(!forge_result(ForgeOp::compose,"0") && forge_result(ForgeOp::enhance,"0")->clear, "failure");
    require(forge_result(ForgeOp::refine,"")->close && forge_result(ForgeOp::split,"+1:")->remove_source, "success");
    require(!forge_notice("1:1:2:3:4",2) && !forge_notice("1:2:3:4",2), "invalid notice");
    auto change = forge_notice("0:1:2:3:4",1);
    require(change && !change->positive && change->binding == 4, "failure still updates");
    CraftFeedback job;
    job.sent(7,4);
    require(!job.finish("7:x:2").accepted && job.finish("7:1:2").progress->id == 4, "retained selection");
    require(job.finish("7:1:2").progress->id == 7, "unsolicited result");
    job.sent(7,4);
    require(job.finish("-1").accepted && job.finish("7:1:2").progress->id == 7, "cancel");
    using namespace ktmcore::serialization;
    const Value sample{std::int64_t{5}};
    auto patch = property_delta({{2,sample},{9,sample},{10,sample},{11,sample}});
    require(patch.size() == 2 && patch[1].first == 10, "quantity and index stay");
    const Value tag{std::string("sample")};
    require(submission(true,sample,Value{List{}},tag).at(2).second == tag &&
            submission(false,sample,Value{List{}},tag).at(1).second == tag, "different field positions");
    const std::vector<WindowRule> windows{{"a",true,2},{"b",false,0}};
    require(!accepts_window(windows,"a",1) && accepts_window(windows,"a",2) &&
            !accepts_window(windows,"b",0,true) && accepts_window(windows,"b",0) &&
            !accepts_window(windows,"c",10), "open and close policies");
}
