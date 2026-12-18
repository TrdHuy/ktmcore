#include <ktmcore/protocol/family.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::protocol;
using namespace ktmcore::serialization;

namespace {
Value n(std::int64_t i) { return Value{i}; }
Object data() {
    List members{Value{Object{{1,n(1)},{4,n(1)}}},Value{Object{{1,n(2)},{4,n(0)}}}};
    List requests{Value{Object{{2,n(3)}}}};
    return {{1,n(8)},{7,Value{members}},{9,Value{requests}}};
}
}
int main(int argc, char**) {
    Family family;
    family.list({{{1,n(8)},{7,n(29)}},{{1,n(9)},{7,n(30)}}});
    require(family.snapshot()->mode == FamilyView::Mode::list && !family.snapshot(),"list once");
    require(family.join(1,0,8).body == "1:8" && !family.join(1,0,9).body &&
            !family.join(1,8,8).body && !family.join(1,0,7).body,"join constraints");
    family.load(data());
    require(family.snapshot()->mode == FamilyView::Mode::roster,"roster");
    family.load(data());
    require(!family.snapshot(),"duplicate");
    require(!family.update(FamilyUpdate::application,"200:3:n:4:x:2:1:3"),"bad applicant");
    require(family.update(FamilyUpdate::application,"200:3:n:4:0:2:1:3"),"accept");
    auto state = family.snapshot();
    require(state && state->members.size()==3 && state->applicants.empty(),"accepted");
    require(family.update(FamilyUpdate::rank,"3:2") && family.update(FamilyUpdate::kick,"1:3") &&
            family.snapshot()->members.size()==2,"rank and kick");
    require(!family.manage({1,8,1},FamilyOp::kick,2,0,false),"confirm");
    require(family.edit({1,8,1},"title",true).has_value(),"edit");
    if (argc == 1) return 0;
    family.clear();
    family.load(data());
    for (int rank : {0,1,2,3}) for (int target : {1,2,3,4}) for (int desired : {0,1,2,3}) {
        for (auto op : {FamilyOp::quit,FamilyOp::kick,FamilyOp::appoint,FamilyOp::admit,FamilyOp::deny})
            std::cout << family.manage({1,8,rank},op,target,desired,true).value_or("-") << '\n';
    }
}
