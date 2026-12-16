#include <ktmcore/gameplay/calendar.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
int main() {
    Activity a;
    a.id = 5;
    a.minimum = 50;
    a.tip = "hint";
    a.state = ActivityState::ended;
    require(Calendar::listing(a,0).next == "Toàn ngày","null slots");
    a.slots.emplace();
    require(Calendar::listing(a,0).state == ActivityState::join,"empty slots");
    *a.slots = {{10,30},{10,0},{14,30}};
    auto check = [&](int offset){return Calendar::listing(a,(630+offset)*60000);};
    require(check(0).all == "10:30, 10:00, 14:30" && check(0).next == "10:30, 14:30",
            "retain input order but sort upcoming times");
    require(check(0).state == ActivityState::join && check(4).state == ActivityState::ended &&
            check(5).state == ActivityState::open && check(9).state == ActivityState::open &&
            check(10).state == ActivityState::ended,"first slot and boundary rules");
    a.state = ActivityState::open;
    require(check(10).state == ActivityState::open && check(11).state == ActivityState::ended,
            "exactly ten minutes preserves the configured state");
    require(Calendar::warning(a,49,false) == "Bạch Hổ Đường yêu cầu cấp 50!" &&
            Calendar::warning(a,50,false) == a.tip,"level before hint and movement");
    a.rewards = {1,7,2};
    a.weekdays = {8};
    Calendar::Catalog items{{1,{{"item","",false},2,true}},{2,{{"hat","icon",true},4,false}}};
    auto list = Calendar::select({&a,1},0,6*86400000,49,items,"fallback");
    require(list.entries.size() == 1 && list.day == 8 && list.level == 49,"Sunday at midnight");
    auto& rewards = list.entries.front().rewards;
    require(rewards.size() == 2 && rewards[0].unbound && rewards[0].icon == "fallback" &&
            rewards[0].strong == -1 && rewards[0].source.strong == 100 &&
            rewards[1].blocked && rewards[1].source.series == 4 && rewards[1].source.item.id == 2,
            "omit unknown items and keep reward eligibility");
}
