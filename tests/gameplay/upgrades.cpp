#include <ktmcore/gameplay/upgrades.hpp>
#include "../test_support.hpp"
using namespace ktmcore::gameplay;
namespace {
ForgeEvent add(const BagItem& row) {
    ForgeEvent event;
    event.owner = 7;
    event.action = ForgeEvent::add;
    event.id = row.item.db;
    event.key = ForgeSelection::key(row);
    return event;
}
}
int main() {
    Upgrades data;
    data.items[1] = {{"source","",true},1,0,3,0,10};
    data.items[2] = {{"crystal","",false},18,0,1,114,1,0,90};
    data.items[3] = {{"scroll","",false}};
    data.items[4] = {{"product","",true},1,0,3,0,10};
    data.items[5] = {{"signet","",true},1,0,16};
    data.items[506] = {{"stone","",false}};
    data.steps = {{1,1000},{2,1000}};
    data.types = {{3,150}};
    data.recipes = {{1,3,4}};
    data.experience = {{1,100},{2,200},{3,0}};
    Stock goods;
    for (int id : {1,2,3,5,506}) {
        auto& row = goods.emplace_back();
        row.item = {id+20,id,-1,0,0,1,0,id};
    }
    goods[0].item.forge = 1;
    goods[3].params[0] = "1|95";
    UpgradeSession session;
    session.owner = 7;
    session.goods = goods;
    session.locked = 100;
    session.windows = {{"UIEnhance",true},{"UISignetEnhance",true},{"UIEquipLevelUp",true}};
    UpgradePanel panel(UpgradePanel::enhance);
    auto stage = panel.tick(session,data,std::array{add(goods[0]),add(goods[1])});
    require(stage.opening && stage.view->preview == "10%" && stage.view->fee == "100",
            "integer equipment factor and inclusive minimum");
    ForgeEvent submit;
    submit.owner = 7;
    submit.action = ForgeEvent::submit;
    submit.selection = stage.view->selection;
    auto order = panel.tick(session,data,{&submit,1});
    require(order.request && order.request->order.stones == std::vector<ItemId>{22},"selected db ids");
    goods[1].params[0] = "changed";
    require(!panel.tick(session,data,{&submit,1}).request,"stale submit rejected");
    data.items[2].value = 1080;
    require(!panel.submit(session,data).request,"120% is excluded for enhancement");
    panel.free_mode = true;
    require(panel.submit(session,data).request->order.stones.empty(),"free mode does not consume stones");
    require(data.limit(1) == 14 && data.limit(4) == 16,"refined limit");
    UpgradePanel signet(UpgradePanel::signet);
    stage = signet.tick(session,data,std::array{add(goods[3]),add(goods[4])});
    require(stage.view->preview == "+1 (95/100) => +2 (5/200)" &&
            signet.submit(session,data).request->command == 50075,"signet level carry");
    data.items[2].value = 420;
    UpgradePanel level(UpgradePanel::level_up);
    stage = level.tick(session,data,std::array{add(goods[0]),add(goods[2]),add(goods[1])});
    require(stage.view->preview == "120%" && stage.view->ready && level.submit(session,data).request->command == 50137,
            "120% accepted for equipment upgrade");
    require(stage.view->selection->keys.at(-3).db == 23,"recipe included in snapshot");
    level.remove(-3,true);
    level.sync(goods,data);
    require(level.hidden.contains(22) && level.stock.size() == 5 && level.view(data).bag.size() == 3,
            "manual recipe removal hides the stone but preserves inventory");
    level.clear();
    require(level.tick(session,data,{}).view->bag.size() == 5,"reopening restores the omitted stone");
    session.owner = 8;
    require(level.tick(session,data,{}).close && !level.opened,"owner mismatch cancels panel");
}
