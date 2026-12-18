#include <ktmcore/gameplay/tasks.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    Tasks t;
    std::array<Task,3> rows;
    for (int i = 0; i < 3; ++i) {
        rows[i].id = 1+i;
        rows[i].prev = i == 0 ? -1 : i;
        rows[i].next = i+2;
        rows[i].maximum = 80;
    }
    rows[2].next = 1;
    rows[1].kind = 1;
    rows[1].count = 3;
    rows[1].target = 71;
    rows[1].experience = 1200000;
    rows[1].silver = 120001001;
    rows[1].rewards = "1,2#bad#4,5#1,3,8";
    t.start(rows,{},std::array{std::pair{0,1}});
    require(t.chain(0).size() == 3 && t.goal(2,1).pickup, "chain cycle");
    require(!t.receive(125,{-1000,2}).empty(), "bag full");
    t.receive(125,{88,2});
    t.receive(125,{88,2});
    require(t.active.size() == 1 && t.goal(2,1).type == Goal::monster, "unique record");
    auto view = t.detail(2,1,{{1,{"a","b",3}}});
    require(view && view->db == 88 && view->items.size() == 2 &&
            view->rewards == "Kinh nghiệm: 1.200.000, Bạc: 1 Ức 2000 Vạn 1001", "rewards");
    QuestCasting cast;
    cast.queue_quest(2,71,16,42);
    auto goal = t.goal(2,1);
    std::array mobs{Monster{16,{},1,71,2}};
    Population data{mobs};
    goal.db = 89;
    require(!cast.valid_quest(2,goal,t,data), "wrong instance");
    goal.db = 88;
    require(cast.valid_quest(2,goal,t,data), "queued");
    t.receive(139,{88,2,3});
    require(!cast.valid_quest(2,goal,t,data), "completed before cast");
    cast.waiting = true;
    cast.cancel_input();
    require(cast.waiting && !cast.quest && cast.selected == -1, "wire still busy");
    t.receive(139,{88,2,-2});
    require(t.completed.contains(2) && t.next(0)->id == 3, "advance");
}
