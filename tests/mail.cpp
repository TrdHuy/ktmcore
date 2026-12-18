#include <ktmcore/protocol/mail.hpp>
#include "test_support.hpp"

using namespace ktmcore::protocol;
using namespace ktmcore::serialization;

int main() {
    Mailbox box;
    require(box.request(MailAction::list,7) == "7", "open");
    const Object first{{1,Value{std::int64_t{4}}},{10,Value{std::int64_t{1}}}};
    const Object second{{1,Value{std::int64_t{3}}}};
    box.load({first,second,first});
    auto snap = box.snapshot();
    require(snap && snap->open && snap->letters.size() == 2 && !box.snapshot(), "ordered unique");
    require(box.request(MailAction::claim,7,4) == "7:4" && !box.request(MailAction::claim,7,3), "attachments");
    require(box.read(second) && box.snapshot()->selected == 3 && !box.read({}), "detail");
    require(box.acknowledge(MailAction::claim,"-125:7:4") == -125 && !box.snapshot(), "failure");
    require(!box.acknowledge(MailAction::claim,"1:7:4") && box.snapshot()->selected == 4, "success");
    require(!box.request(MailAction::claim,7,4), "no repeat");
    require(box.request(MailAction::list,7,0,true).has_value(), "refresh");
    box.load({first});
    require(box.snapshot()->selected == 4, "retain selected");
    require(box.acknowledge(MailAction::erase,"7:4:-101") == -101 && !box.snapshot(), "protected");
    require(!box.acknowledge(MailAction::erase,"7:4:1") && box.snapshot()->selected == 0, "deleted");
}
