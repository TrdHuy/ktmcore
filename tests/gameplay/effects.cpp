#include <ktmcore/gameplay/effects.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
namespace {
Clip clip(int handle, bool loop = true) {
    return {handle,4,loop,false,10,0,"key","sound"};
}
}
int main() {
    double remaining = .25;
    require(!Effects::advance_aura_timer(remaining,.125,false,false) && remaining==.125,"unscheduled wall time");
    require(!Effects::advance_aura_timer(remaining,.25,false,false) && remaining==0,"skipped owner");
    require(!Effects::advance_aura_timer(remaining,.125,true,true),"dead owner");
    require(Effects::advance_aura_timer(remaining,0,false,true),"first live turn");
    remaining = -1;
    require(!Effects::advance_aura_timer(remaining,10,false,true) && remaining==-1,"permanent");
    remaining = .1250005;
    require(Effects::advance_aura_timer(remaining,.125,false,true),"timer epsilon");
    Effects fx;
    ActorPoints points{{1,{100,100}},{2,{200,300}}};
    fx.burst(7,{},0,1,points,60,false);
    auto stale = fx.take();
    require(stale && !fx.take(), "busy request");
    fx.clear();
    fx.burst(7,{},0,1,points,60,false);
    fx.complete(*stale,clip(1));
    require(fx.advance(.1,points).empty(), "discard prior scene result");
    auto job = fx.take();
    require(job && job->epoch != stale->epoch, "request new scene");
    fx.complete(*job,clip(2));
    require(fx.advance(.1,points).front().clip == 2 && fx.sounds().size() == 1, "replacement");
    fx.burst(7,{},.3,1,points,60,false);
    fx.burst(7,{},.1,1,points,60,false);
    require(fx.explosions() == 2, "drop redundant pending explosion");
    fx.clear();
    fx.aura(1,3,0,200,true,0,60);
    fx.complete(*fx.take(),clip(3));
    require(fx.overlays({},false,.3,false,{},points).size() == 1, "keep on death");
    require(fx.overlays(points,false,.01).empty() && !fx.attached(), "expire on return");
    fx.aura(1,3,0,200,true,0,60);
    require(fx.overlays(points,false,.3,false,{},{},std::array<ActorId,1>{2}).size()==1,"wait for owner turn");
    require(fx.overlays(points,false,.01,false,{},{},std::array<ActorId,1>{1}).empty(),"expire on owner turn");
    fx.aura(1,3,0,200,true,0,60);
    fx.aura(1,3,0,200,false,0,60);
    require(!fx.attached(),"explicit removal ignores turns");
    fx.cast(1,7,"male","female",1,60,true);
    auto voice = fx.take();
    require(voice && voice->name == "female" && !fx.attached(), "audio independent of visibility");
    fx.complete(*voice,clip(4));
    fx.advance(.01,points);
    require(fx.sounds().size() == 1, "play cast");
    fx.clear();
    fx.spawn({1,4,{0,0},{100,0},-1,100,0,true},points,60,false);
    fx.complete(*fx.take(),clip(4));
    fx.advance(.5,points);
    fx.advance(.5,points);
    auto end = fx.advance(.01,points);
    require(end.size() == 1 && end[0].point == Position{100,0}, "linear endpoint included");
    require(fx.advance(.1,points).empty(), "linear expiry");
    fx.spawn({2,3,{10,10},{10,10},-1,0,.1,true},points,60,false);
    auto fly = fx.take();
    require(fly.has_value(), "stationary");
    fx.complete(*fly,clip(5),std::pair{"FadeOut",clip(6)});
    fx.advance(.1,points);
    require(fx.advance(.1,points).front().clip == 6 && !fx.take(), "companion clip");
    fx.clear();
    for (int i = 1; i <= 210; ++i) fx.monster_rank(i,2,60);
    require(fx.attached() == 200, "aura cap");
    fx.aura(1,73,0,-1,false,0,60);
    require(fx.attached() == 199, "despawn");
}
