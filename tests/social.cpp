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
}
