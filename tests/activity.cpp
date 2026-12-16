#include <ktmcore/protocol/welfare.hpp>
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

void rewards() {
    const std::vector<Step> steps{{1,2}, {2,4}, {3,6}};
    const std::vector<std::uint32_t> bits{1};
    auto login = reward_state(steps, 2, bits, 1, false);
    require(!login.available && login.state == 1, "badge and claim have different bit positions");
    require(flagged(bits,0) && !flagged(bits,-1) && !flagged(bits,32), "bit bounds");
    require(reward_bit(33,false,false) == 31 && reward_bit(16,true,true) == 33, "level flag width");
    auto online = online_reward(steps, 4, 0, 100250, 130000);
    require(online.seconds == 33 && online.available && online.current == 1 && online.next == -1,
            "current reward computed before adding displayed time");
    auto week = weekly_reward(steps,4,1);
    require(week.available && week.index == 0, "weekly next step");
    require(day_state("1200",5,5) == 0 && !day_state("1200",5,0), "missing current day");
    require(update_day("1200",3,1) == "1210" && update_day("1200",5,1) == "1200", "update valid day");
    require(quote_price(113,71,1,75) == 84 && quote_price(113,71,3,50) == 71, "currency price");
    require(hint("0,1:2") && !hint("11:1"), "first state section");
    auto pairs = items("1,2|bad|3,4,5| 6 , -7 |7,2147483648");
    require(pairs.size() == 3 && pairs.back().second == -7, "item filtering");
    const auto pair = received("3,x",0);
    require(!pair.valid && pair.id == 3 && pair.amount == -1, "partial history");
}

void monthly_and_special() {
    Monthly card;
    require(!card.buy() && !card.claim(1,1), "no card");
    card.load(false,2,"00",{1,2});
    require(card.buy() && !card.claim(1,1), "not owned");
    card.load(true,31,"00",{1,2,31});
    require(!card.buy() && card.claim(1,2) == "1:2" && !card.claim(1,1), "selection lock");
    require(!card.reply("no") && card.selected() == 2, "malformed keeps selection");
    require(card.reply("2:0") == 0 && card.status(2) == 2 && !card.claim(1,31), "claimed");
    require(card.claim(1,1) && card.reply("1:5") == 5 && card.status(1) == 1, "retry");
    require(event_request(EventKind::shells,1,42) == "1:42" &&
            event_request(EventKind::shells,2,42) == "2:-1", "bet");
    require(!event_request(EventKind::draw,1,4) && event_request(EventKind::draw,2,4) == "2", "draw");
    require(draw_status(3,2) == DrawStatus::short_reply && draw_status(4,1) == DrawStatus::ignore &&
            draw_status(0,1) == DrawStatus::accept, "reply arity");
}

void bonus_states() {
    const std::vector<Prize> gifts{{4,2,"item"},{8,6,""}};
    auto first = bonus_page(BonusKind::first, "1:12", gifts);
    require(first.summary && first.summary->hint && first.rows.size() == 1 &&
            first.rows[0].prize.goods == "4,2|8,6", "single prize aggregate");
    require(bonus_page(BonusKind::first, "1:1x", gifts, 1).summary->amount == 1, "display conversion");
    require(bonus_page(BonusKind::total, "1:x", gifts).invalid_total, "invalid total");
    require(bonus_page(BonusKind::daily, "1,x:2", gifts).rows.empty(), "reject partial buttons");
    auto page = bonus_page(BonusKind::daily, "1,0:2", gifts);
    require(page.rows.size() == 2 && page.rows[0].state == 1 && page.rows[1].amount == 2, "button rows");
    auto update = bonus_update("1:27:2,0",page.rows);
    require(update.changed && page.rows[1].state == 2, "reference uses first returned value");
    require(bonus_update("-5:27:0",page.rows).error == -5 && !bonus_update("0:27:0,0,0",page.rows).changed,
            "known error or too many states");
}

void welfare_state() {
    Welfare sheet;
    sheet.daily(true,true,301,0,"",{{1,300,"4,2"}},1000);
    require(sheet.claim(7,1) == "7" && sheet.rows()[0].state == 1,"eligible online");
    require(!sheet.roll("0:1:1:301:bad",1000) && sheet.roll("0:1:1:302:5,3",1000),"validated roll");
    require(!sheet.claim(7,1) && !sheet.advance(1000,8.0) && !sheet.advance(1001,6.9),"first publication");
    require(sheet.advance(1002,0.1) && sheet.rows()[0].state == 2 && sheet.rows()[0].prize.goods == "5,3","scaled delay");
    sheet.daily(false,true,3,0,"",{{1,1,"a"}},1000);
    require(sheet.roll("0:1:1:3:4,1",1000) && !sheet.advance(7999,-1) && sheet.advance(8000,-1),"replay");
    sheet.milestones(true,5,{0},{{1,5,"1,2|invalid"}});
    require(sheet.hint() && sheet.claim(7,1) == "7:1" && sheet.rows()[0].prize.goods == "1,2","level");
    require(!sheet.reward("1:bad") && sheet.reward("1:1") == 1 && !sheet.hint() && !sheet.claim(7,1),"claim once");
    WelfareTabs tabs;
    require(tabs.open(2) && !tabs.open(2) && tabs.open(4),"tab lock");
    require(tabs.receive(3) == 2 && tabs.receive(4) == 4 && tabs.replied() == 4,"reply tracking");
    tabs.dismiss();
    require(!tabs.receive(2) && !tabs.open(2),"dismissed");
}
} // namespace

int main() {
    round_events();
    prayer_events();
    shell_events();
    rewards();
    monthly_and_special();
    bonus_states();
    welfare_state();
}
