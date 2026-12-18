#include <ktmcore/gameplay/inspection.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
using namespace ktmcore::serialization;
int main() {
    RoleVisuals visuals;
    visuals.schools[3] = {"school",2};
    visuals.items[17] = {11,2,3};
    visuals.glow = true;
    visuals.parts["FemaleHead"][0] = "base";
    visuals.parts["FemaleWeapon"][3] = "sword";
    visuals.parts["FemaleMantle"][0] = "base";
    Object row{{2,{9LL}},{3,{std::string("abc")}},{4,{1LL}},{5,{3LL}},{7,{52LL}},{36,{std::string("guild")}}};
    require(!Inspection::build(50098,row,visuals) && !Inspection::build(111,row,visuals),"code and id guard");
    auto other = Inspection::build(50099,row,visuals);
    require(other && !other->full && !other->male && other->color == "00ff00" &&
            other->guild == "guild" && other->level == 52,"brief card fields");
    Object piece{{2,{17LL}},{3,{3LL}},{4,{20LL}},{13,{2LL}}};
    Object full{{1,{9LL}},{3,{1LL}},{4,{3LL}},{27,{List{{piece}}}}};
    auto card = Inspection::build(111,full,visuals);
    require(card && card->gear.size() == 1 && card->glow && card->glow->level == 16 &&
            card->color == "ffffff" && card->element == "Vô","fallback when series unavailable");
    require(card->skin.at("Weapon") == "sword" && card->skin.at("Rider").empty() &&
            card->skin.at("Mantle").empty() && card->skin.at("Head") == "base","unmounted standing preview");
    BagCatalog catalog{{17,{"sword","",true}}};
    card->prepare(catalog,false);
    require(card->slots.at(3).actions.empty(),"other players never offer gear actions");
    Stock goods(2);
    goods[0].item = {10,17,3,2,0,1,0,0};
    goods[1].item = {20,17,103,1,0,1,0,0};
    ProfileState role;
    role.id = 9;
    role.wealth = 34567;
    auto state = ProfileState::snapshot(role,goods,true);
    auto own = Inspection::profile(state,visuals,1);
    own->prepare(catalog,true);
    auto& options = own->slots.at(3).actions;
    require(state.wealth == 3 && options.size() == 2 && options[0].item.db == 20 &&
            options[0].item.worn->slot == 103 && options[1].action == Inspection::Action::share,
            "reserve tooltip keeps the actual equipped position");
    std::vector<Inspection::Pose> frames{{{8,true}},{{8,true},{9,false}},{{9,true}},{{9,true}}};
    auto layers = Inspection::preview(frames,11,1);
    require(layers[1].at(0) == .2 && layers[3].at(0) == .45 && layers[1].size() == 1,
            "first drawable frame per hand");
    require(Inspection::preview(frames,10,1).front().empty() && Inspection::preview(frames,11,0).empty(),
            "single hand and disabled glow");
}
