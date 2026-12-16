#include <ktmcore/protocol/dialog.hpp>
#include "test_support.hpp"

using namespace ktmcore::protocol;
using ktmcore::serialization::Value;
using ktmcore::serialization::Object;

int main() {
    Dialog dialog;
    const DialogIdentity npc{5,3,{}}, item{5,0,ItemIdentity{7,55}};
    require(dialog.take() == DialogUpdate::none && !dialog.reply(npc,1,-1), "empty");
    dialog.open({npc,{1},{},true,{}});
    require(dialog.take() == DialogUpdate::open && dialog.take() == DialogUpdate::none, "once");
    require(dialog.reply(npc,1,-1)->size() == 5 && !dialog.reply(npc,2,-1), "known choice");
    const Value reward{Object{{1,Value{std::int64_t{2}}}}};
    const Value extra{Object{{2,Value{std::string{"a"}}}}};
    dialog.open({item,{1},{reward},true,extra});
    require(!dialog.reply(npc,1,0) && !dialog.reply(item,1,1), "stale user input");
    auto reply = dialog.reply(item,{},0);
    require(reply && reply->size() == 6 && reply->at(4).second == reward &&
            reply->at(5).second == extra, "full reward with parameters");
    auto stale = item;
    stale.item->db++;
    require(!dialog.reply(stale,{},0), "changed item");
    dialog.close();
    require(!dialog.reply(item,{},0) && dialog.take() == DialogUpdate::close, "server close");
    dialog.open({npc,{1},{},false,{}});
    dialog.reset();
    require(dialog.take() == DialogUpdate::none, "silent reset");
}
