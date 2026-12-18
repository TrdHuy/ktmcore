#include <ktmcore/protocol/team.hpp>
#include <ktmcore/protocol/social.hpp>
#include "test_support.hpp"

using namespace ktmcore::protocol;
using namespace ktmcore::serialization;

int main() {
    require(!contact_request(ContactAction::add,1,2,0,"a:b",0) &&
            contact_request(ContactAction::add,1,2,0,"a",2) == "-1:2:a:2", "validate contact");
    Contacts contacts;
    const Object first{{1,Value{std::int64_t{2}}},{2,Value{std::int64_t{5}}}};
    contacts.load({first,first});
    require(contacts.snapshot()->contacts.size() == 1 && !contacts.snapshot(), "one list");
    contacts.invite(first);
    require(contacts.snapshot()->requests.size() == 1, "request");
    contacts.invite(first);
    require(!contacts.snapshot(), "deduplicate");
    require(contacts.add(first).type == ContactNotice::added && contacts.snapshot()->requests.empty(), "accept");
    require(contacts.remove("2:name:1").type == ContactNotice::removed && contacts.snapshot()->contacts.empty(), "remove");
    contacts.invite(first);
    contacts.decline("1:5",1);
    require(contacts.snapshot()->requests.empty() &&
            contacts.decline("4:name",1).type == ContactNotice::declined, "decline");
    require(team_request(TeamOp::approve,5,4) == "5|4" && team_request(TeamOp::decline,5,4) == "5|-1|0","team");
    Team team;
    team.text(TeamText::invite,"5:2:a",1);
    team.text(TeamText::invite,"6:3:b",1);
    require(team.snapshot()->invitation->sender == 3 &&
            !team.take_invite(3,1) && team.take_invite(2,1)->team == 5, "invitation token");
    team.text(TeamText::create,"5",1);
    require(!team.take_invite(3,2) && team.snapshot()->leader == 1, "new group");
    const std::vector<Person> members{{.id=1,.name="a"},{.id=2,.name="b"}};
    team.load(5,2,members,false,1);
    team.load(5,2,{members[0]},true,1);
    auto snap_team = team.snapshot();
    require(snap_team->listing->size() == 1 && snap_team->members.size() == 2 && snap_team->show,
            "one-off panel separate from live members");
    team.attributes({{1,2,3,4,5,6,7,8}});
    snap_team = team.snapshot();
    require(snap_team->members[1].hp == 5 && snap_team->listing->operator[](1).hp == 5,"both updated");
    team.apply(members[1],1,false,1);
    require(team.snapshot()->listing->contains(2), "new member");
    team.apply(members[0],0,true,1);
    require(team.snapshot()->id == -1,"kicked");
}
