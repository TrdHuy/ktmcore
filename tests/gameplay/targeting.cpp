#include <ktmcore/gameplay/targeting.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    std::array mobs{Monster{1,{111,0},10,3,2,0}, Monster{2,{110.5f,0},20,3,2,0},
                    Monster{3,{100,0},10,3,2,10}};
    std::array players{Player{11,20,{40,0},2,false,true,true,true},
                       Player{12,30,{60,0},3,false,true,true,true},
                       Player{13,40,{70,0},3,false,true,true,true}};
    Population pop{mobs,players,{},1,1,true,{true,true,true,false,false}};
    AutoTarget a;
    require(a.find(pop,true,100) == 13, "combined checkboxes use descending HP");
    pop.rules.elemental = false;
    require(a.find(pop,true,100) == 11, "HP only");
    require(a.find(pop,false,200) == 1, "farm health excludes players");
    pop.allowed = false;
    require(a.find(pop,false,-1) == 1, "fractional distance tie");
    require(a.choose(0,pop,false,100) == 1, "start targeting");
    a.path_failed(1,true);
    require(a.choose(200,pop,false,100) == 2, "failed path retarget");
    a.force(300,11,pop,true,false);
    require(a.choose(400,pop,false,100) == 11, "forced retaliation");
    a.advance(20300);
    require(a.attacker == -1, "retaliation expiry");
    Hunt h;
    require(h.tick(0,false,true,3,pop,false).attack == 1, "quest start");
    h.path_failed(1);
    --mobs[0].hp;
    require(h.tick(200,false,true,3,pop,false).attack == 1, "progress beats failure");
    require(h.tick(5200,false,true,3,pop,false).attack == 2, "idle timeout");
    require(h.tick(5400,true,true,3,pop,true).stop, "stop");
    require(h.tick(6400,false,true,3,pop,false).report && h.assigned == -1, "report delay");
    Spells book;
    auto& s = book.skills[55];
    s.id = 55;
    s.target = "enemy";
    s.radius = 90;
    std::array learned{Learned{55,1}};
    CombatSkills data{book,{},learned,true,{100,100,100},0};
    Casting cast;
    require(cast.prepare(55,data,pop,5,false,false).stop == 70, "approach");
    auto second = cast.prepare(55,data,pop,5,true,false);
    require(second.skill == 55 && second.target == -1 && cast.waiting, "retry margin");
    require(!cast.prepare(55,data,pop,5,false,false).skill, "one outstanding cast");
    cast.resolve(2);
    require(!cast.waiting && cast.selected == -1, "rejected");
    cast.selected = 11;
    s.target = "revivable";
    s.type = 2;
    pop.allowed = true;
    require(cast.choose_target(s,pop,true,true).id == 11, "explicit revive kept");
}
