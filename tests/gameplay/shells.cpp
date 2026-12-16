#include <ktmcore/gameplay/shells.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
int main() {
    BagCatalog items{{746,{"[S]","",false}},{745,{"Chest","",false}}};
    Shells s;
    ShellResult data;
    data.enabled = {false,true,true,false};
    data.bet = 7;
    s.receive(data,items);
    require(s.bet == 2 && !s.request(1,7) && !s.warning.empty(),"invalid bet");
    require(s.request(1,50)->bet == 50 && !s.request(2,0),"one action before server reply");
    data.kind = 1;
    data.position = 21;
    data.count = 2;
    data.ms = 200;
    data.stage = 1;
    data.first = data.success = true;
    s.receive(data,items);
    s.receive({},items,true);
    require(s.left == 2 && s.pos == 21 && !s.request(1,2),"repeated open preserves turn");
    require(!s.advance(.05) && s.advance(.05) && s.pos == 0 && s.history.empty(),"wrap and defer result");
    require(s.advance(1) && s.pos == 1 && s.stage == 1 && s.history.size() == 1 &&
            s.enabled[1] && s.shell_name == "[lb][lb]S]]","final position and escaped item");
    ShellConfig config;
    config.exchange = {10,20};
    config.rates[50] = 25;
    config.treasure = {2};
    auto& cell = config.cells.emplace_back();
    cell.name = "Energy";
    cell.positions[1] = {1};
    cell.values = {7,10};
    auto previous = s.stages(config,items);
    require(previous.size() == 2 && previous[1] == "10 Energy","stages");
    s.pos = 2;
    require(s.stages(config,items) == previous && s.reward(config,items).find("Chest") != std::string::npos,
            "treasure preserves labels");
    data.kind = 3;
    for (int i = 0; i < 22; ++i) {
        data.number = i;
        s.receive(data,items);
    }
    require(s.history.size() == 20 && s.history.front().find("]2[/color]") != std::string::npos &&
            s.reward(config,items).empty(),"bounded history after exchange");
}
