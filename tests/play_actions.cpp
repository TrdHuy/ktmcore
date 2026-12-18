#include <ktmcore/session/play_actions.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"c2_g_auto_path_change_map","int int bool",{}},
                              {"c2_g_distribute_skill_point","int %int",{}}});
    require(bool(schema),"schema");
    for(bool active:{false,true}) {
        Receiver r;
        r.context.active=active;
        r.world.bind({{1,{int64_t{17}}}});
        using Op=PlayAction::Kind;
        auto run=[&](PlayAction intent) {
            int count=0;
            auto result=perform(r,*schema,intent,[&](int cmd,auto data) {
                ++count;
                if(argc>1) {
                    std::cout<<" "<<cmd<<"=";
                    for(auto b:data)std::cout<<int(b)<<",";
                }
                return true;
            });
            if(argc>1)std::cout<<" #"<<count<<"\n";
            require(result==(count?ActionResult::sent:ActionResult::ignored),"event");
        };
        for (auto op:{Op::bonus_claim,Op::abandon,Op::title,Op::swap_set,Op::craft,Op::portrait,Op::specials,
                      Op::territories,Op::talk,Op::take,Op::collect,Op::mount,Op::challenge,Op::second_password,
                      Op::save_settings,Op::travel,Op::distribute}) {
            PlayAction intent{op};
            intent.id=9;
            intent.db=8;
            intent.profession=3;
            intent.text="sample";
            intent.answer=U"aé𐐀";
            intent.changes={{4,{int64_t{2}}}};
            run(intent);
        }
        for (int mode:{-1,0,1,2,3,4,5,6,7}) run({Op::pk_mode,mode});
        for(bool set:{false,true}) {
            PlayAction sort{Op::sort_bag};
            sort.automatic=set;
            run(sort);
            PlayAction fight{Op::fight,9};
            fight.confirmed=set;
            run(fight);
            PlayAction save{Op::save_auto};
            save.from_panel=set;
            save.text="IgIIAQ==";
            run(save);
        }
        if(active) {
            require(r.world.character.role.text(52)=="IgIIAQ==","persist auto before write");
            int sent=0;
            PlayAction save{Op::save_auto};
            save.from_panel=true;
            require(perform(r,*schema,save,[&](int,auto){++sent;return false;})==ActionResult::failed && sent==1,"stop after first failure");
        }
    }
}
