#pragma once
#include <ktmcore/state/population.hpp>
#include <array>
namespace ktmcore::state {
enum class Group : unsigned { leader,player,monster,npc,stand_in,gather,area,portal,drop,bot };
enum class Family { any,object,sprite,goods,teleport };
class SceneObjects {
    struct Table {
        Records records;
        Keys insertion,keys;
        std::map<int64_t,std::size_t> positions;
        std::vector<std::optional<int64_t>> slots;
        std::vector<std::size_t> vacant;
        std::size_t index=0,used=0;
        void clear();
        Keys ordered() const;
    };
    std::array<Table,10> groups;
public:
    void add(Group,int64_t id,Record);
    void remove(Group,int64_t id);
    void clear();
    void bind(Group,const Records&,const Keys& order);
    void sync(Group,const Records&,const Keys& order);
    [[nodiscard]] Record find(int64_t id,bool sprite_only=false) const;
    [[nodiscard]] std::vector<Record> entries(std::optional<Group> kind={}) const;
    // Apply caller predicates to this detached snapshot, preserving scene order.
    [[nodiscard]] std::vector<Record> find_objects(Family family=Family::any) const;
    [[nodiscard]] std::vector<Record> frame(Group kind);
};
} // namespace ktmcore::state
