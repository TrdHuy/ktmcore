#include <ktmcore/session/world.hpp>
#include <ktmcore/serialization/layouts.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::session;
using namespace ktmcore::serialization;
int main(int argc,char**) {
    auto schema=build_schema({{"goods_data","int int int int text text int text int int int int int %text",{}}});
    require(bool(schema),"schema");
    World w;
    Object job{{2,{int64_t{1}}},{3,{int64_t{0}}}};
    Object item{{1,{int64_t{4}}},{2,{int64_t{7}}},{4,{int64_t{1}}},{9,{int64_t{8}}},{10,{int64_t{0}}}};
    w.bind({{1,{int64_t{1}}},{27,{List{Value{item}}}},{56,{Object{{5,{job}}}}}});
    w.craft.sent(2,5);
    auto check=[&](int command,Bytes data) {
        auto e=w.receive({command,data},*schema,true);
        require(e.handled,"routed");
        ktmcore::state::Entity row(w.goods.storage.rows(0).front());
        auto& jobs=std::get<Object>(w.character.role.fields.back().second.data);
        ktmcore::state::Entity progress(std::get<Object>(jobs.front().second.data));
        require(row.number(9)==8,"never change count");
        if(argc>1) std::cout<<command<<" "<<e.goods.reload<<" "<<row.number(2)<<" "<<row.number(4)<<" "
            <<row.number(10)<<" "<<e.production<<" "<<progress.number(2)<<" "<<progress.number(3)<<" "
            <<bool(e.forge)<<" "<<(e.forge && e.forge->effect)<<"\n";
        return e;
    };
    auto text=[&](int cmd,std::string_view str){return check(cmd,Bytes(str.begin(),str.end()));};
    require(!text(163,"1:2:4:2:1").goods.reload,"wrong actor");
    require(!text(163,"0:1:4:2:1").goods.reload,"silent change");
    require(text(163,"1:1:4:3:1").goods.reload,"enhance");
    require(!check(428,{8,5}).goods.reload,"absent db");
    require(check(428,{8,4,16,9,32,42,72,11,80,2}).goods.reload,"replace properties");
    require(text(50058,"2").production,"start");
    require(!text(50059,"bad").production,"retain pending recipe");
    require(text(50059,"2:4:5").production,"finish");
    require(text(50059,"-1").production,"cancel");
    for (int cmd:{50047,50048,50049,50075,50137,50138})
        for (auto value:{"1:3","-1","bad"}) text(cmd,value);
}
