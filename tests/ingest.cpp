#include <ktmcore/session/ingest.hpp>
#include "test_support.hpp"
#include <iostream>

using namespace ktmcore::serialization;
using namespace ktmcore::session;
namespace {
const Commands codes{104,105,106,130,14000,23,112,613,675};
void routing() {
    Ingest batch(codes,106,7);
    require(batch.route({23,{}},{}).acknowledge, "gate before active");
    require(batch.route({112,{}},{}).timing == Timing::received, "time while inactive");
    require(batch.route({675,{}},{}).target == Target::release, "version");
    require(batch.route({106,{'7'}},{}).target == Target::reply, "role acknowledgement");
    require(batch.route({14000,{}},{}).target == Target::switch_server, "switch after role");
    require(batch.route({14000,{}},{.failed=true}).target == Target::ignore, "failure prevents switch");
    require(batch.route({106,{'8'}},{}).target == Target::gameplay, "first reply wins");
    require(batch.route({613,{}},{.active=true}).timing == Timing::received, "ping");
    require(batch.route({613,{':'}},{.active=true}).timing == Timing::clear, "other response");
    require(batch.route({23,{}},{.pending=true}).target == Target::stop, "transfer stops dispatch");
    ReplyWatch watch(123,true);
    require(!watch.expired(20000),"transport deadline independent");
    watch.received(15000);
    watch.received(20000);
    require(!watch.expired(26999) && watch.expired(27000),"first byte starts independent watchdog");
    require(ReplyWatch(50,false).expired(12050), "connected timeout");
}
} // namespace

int main(int argc, char**) {
    routing();
    for (const int cmd : {104,105,106,112}) {
        for (const bool active : {false,true}) {
            for (const auto& reply : {Bytes{},Bytes{'7'},Bytes{'8'}}) {
                Ingest batch(codes,cmd,7);
                int inventory=0, tips=0;
                for (const auto& frame : std::vector<Frame>{{130,{'a'}},{50002,{'m'}},{cmd,reply},
                                                              {130,{'b'}},{50002,{'m'}},{cmd,{'8'}}}) {
                    auto event = batch.route(frame,{.active=active});
                    if (event.target == Target::inventory) ++inventory;
                    if (event.target == Target::gameplay && frame.command == 50002) ++tips;
                }
                require(batch.reply() && *batch.reply() == reply,"including empty reply");
                require(inventory == (active || cmd == 105 || cmd == 106 ? 2 : int(cmd == 104)), "inventory ordering");
                require(tips == (active ? 2 : int(cmd == 106 && reply == Bytes{'7'})), "role gate");
                if (argc > 1) std::cout << cmd << ' ' << active << ' ' << std::string(reply.begin(),reply.end())
                    << ' ' << std::string(batch.reply()->begin(),batch.reply()->end()) << ' ' << inventory << ' ' << tips << '\n';
            }
        }
    }
}
