#include <ktmcore/state/scene_objects.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::state;
int main(int argc,char**) {
    using enum Group;
    SceneObjects scene;
    for (int i=1;i<=16;++i) for (auto kind:{player,drop,gather}) {
        auto item=std::make_shared<Entity>();
        item->set(1,i);
        scene.add(kind,i,item);
    }
    auto show=[&](auto rows) {
        if (argc<=1) return;
        for (auto& row:rows) std::cout<<row->number(1)<<',';
        std::cout<<"-\n";
    };
    for (int f=0;f<12;++f) {
        if (f==1) for (auto kind:{player,drop,gather}) {
            scene.remove(kind,3);
            scene.remove(kind,8);
            for (int i:{20,9,21}) {
                auto item=std::make_shared<Entity>();
                item->set(1,100+i);
                scene.add(kind,i,item);
            }
        }
        if (f==5) {
            scene.clear();
            for (auto kind:{player,drop,gather}) for (int i:{16,7}) {
                auto item=std::make_shared<Entity>();
                item->set(1,200+i);
                scene.add(kind,i,item);
            }
        }
        for (auto kind:{player,drop,gather}) {
            show(scene.entries(kind));
            show(scene.frame(kind));
        }
    }
    scene.remove(player,7);
    scene.remove(gather,7);
    scene.add(bot,7,std::make_shared<Entity>());
    require(scene.find(7) && !scene.find(7,true),"type checked after first match");
    Records peers{{1,std::make_shared<Entity>()},{2,std::make_shared<Entity>()}};
    scene.bind(player,peers,{2,1});
    require(scene.entries(player)[0]==peers[2],"bound order");
    peers.erase(2);
    peers[3]=std::make_shared<Entity>();
    scene.sync(player,peers,{1,3});
    require(scene.entries(player)[0]==peers[3],"vacancy reuse");
    SceneObjects query;
    query.add(player,4,{});
    query.add(player,5,peers[1]);
    query.add(drop,6,peers[1]);
    query.add(bot,6,peers[3]);
    require(query.find_objects().size()==3,"untyped skips null entries");
    auto snapshot=query.find_objects(Family::object);
    require(snapshot==std::vector<Record>{peers[1],peers[3]},"typed query checks first slot");
    require(query.find_objects(Family::goods)==std::vector<Record>{peers[1]},"drop filter");
    require(query.find_objects(Family::sprite)==std::vector<Record>{peers[3]},"sprite filter");
    query.clear();
    require(snapshot.size()==2 && query.find_objects().empty(),"detached snapshot");
}
