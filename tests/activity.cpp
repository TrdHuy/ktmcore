#include <ktmcore/protocol/activity.hpp>
#include "test_support.hpp"

namespace {
using namespace ktmcore::protocol;
using ktmcore::serialization::Value;
using ktmcore::serialization::List;
using Number = std::int64_t;

void round_events() {
    const Value row{List{Value{Number{3}}, Value{Number{5}}}};
    require(round_event("0:3_5|3_5") == Event{{"step", Value{Number{0}}}, {"rows", Value{List{row,row}}}},
            "ordered rewards");
    require(round_event("1:3_5:17:1") == Event{{"step", Value{Number{1}}}, {"row",row},
            {"coins",Value{Number{17}}}, {"remove",Value{true}}}, "round update");
    require(round_event("-1") == Event{{"step",Value{Number{-1}}}}, "other steps");
    for (auto bad : {"", "0", "0:1", "0:1_2|", "1:2_3:4", "1:2_3|4_5:2:1", "1:0_1:x:1"})
        require(round_event(bad).empty(), "invalid round");
}

void prayer_events() {
    auto state = prayer_event("1:3:2:example:1:0:123");
    require(state.at("key") == Value{std::string{"example"}} && state.at("rounds") == Value{Number{3}} &&
            state.at("claim") == Value{true} && state.at("start") == Value{false}, "prayer status");
    require(prayer_event("2:-1").at("start") == Value{false}, "event stopped");
    for (auto bad : {"", "0:key:1:2", "1:x:2:key:0:1:0", "2:a", "3:4"})
        require(prayer_event(bad).empty(), "invalid prayer");
}

void shell_events() {
    auto state = shell_event("1:1:2:300:4:5:0:0:0:1:120:1");
    require(state.at("enabled") == Value{List{Value{true}, Value{false}, Value{false}, Value{false}}},
            "button order");
    require(state.at("storage") == Value{Number{120}} && state.at("first") == Value{true}, "first bet");
    for (auto bad : {"", "0:1", "1:0:2:0:0:0", "2:1:0:0:0:0:0:1:a", "4:0:0:0:0:0"})
        require(shell_event(bad).empty(), "invalid shell event");
}
} // namespace

int main() {
    round_events();
    prayer_events();
    shell_events();
}
