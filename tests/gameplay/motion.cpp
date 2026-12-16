#include <ktmcore/gameplay/motion.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;

int main() {
    Motion m;
    require(Motion::sector(123.72) == 0 && Motion::sector(123.75) == 6, "sector gap");
    require(m.sample({1,0},0) == 0 && m.sample({1,0},999) == -1, "repeat limit");
    require(m.sample({1,0},1000) == 0 && m.sample({0,1},1199) == -1, "turn limit");
    require(m.sample({0,1},1200) == 4 && m.sample({},1201) == -2, "release");
    require(Motion::coordinate(" -00002147483648 ") == INT32_MIN, "minimum");
    require(!Motion::coordinate("+2147483648") && !Motion::coordinate("+-5"), "bad integer");
    require(Motion::decode_nodes("ignored|+0_-0_xyz|100_200").size() == 2, "optional suffix");
    require(Motion::decode_nodes("ignored|+0_-0|bad").empty(), "reject partial path");
    Journey route{{10,20},{50,60},std::vector<Position>{{10,20},{50,20},{50,60}}};
    require(Motion::entry_headings(*route.path,route.origin) == std::vector<int>{6,4}, "two poses");
    m.stamina(59,1000);
    require(m.tired && !m.exhausted, "admission rounds down");
    auto packet = m.start(route);
    require(packet && packet->path == "10_20|50_20|50_60" && m.walking, "packet encoding");
    m.defer_departure({10,20},5);
    require(!m.packet.index() && m.integrate({10,20},5,1) == Position{10,20}, "wait pose");
    m.release_departure();
    require(std::get<MovePacket>(m.packet) == *packet, "release packet");
    require(m.integrate({10,20},5,3) == Position{50,20} && m.path.size() == 1, "one timed hop");
    m.stamina(50,1000);
    require(!m.exhausted && m.tired, "exact five percent");
    m.cancel();
    m.start(route);
    m.defer_departure({10,20});
    m.cancel();
    m.release_departure();
    require(!m.packet.index() && m.path.empty(), "cancel pending send");
    Navigation nav;
    nav.journey = [](Position a, Position b, Position) { return Journey{a,b,std::vector{a,b}}; };
    require(m.redirect(nav,{0,0},RemoteMove{{500,0},{600,0},"",true}) == Position{500,0}, "snap");
    require(m.redirect(nav,{500,0},RemoteStop{{520,0},2}) == Position{520,0} && m.facing == 2, "close");
    m.redirect(nav,{520,0},RemoteStop{{600,0},7});
    require(m.integrate({520,0},10,1) == Position{600,0} && m.facing == 7, "final heading");
}
