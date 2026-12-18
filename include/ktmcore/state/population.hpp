#pragma once
#include <ktmcore/serialization/message.hpp>
#include <array>
#include <deque>
#include <memory>
#include <set>

namespace ktmcore::state {
using std::int64_t;
struct Appearance {
    std::array<int64_t,5> gear;
    int64_t forge,series;
};
struct Entity {
    explicit Entity(serialization::Object row={}):fields(std::move(row)) {}
    serialization::Object fields;
    std::optional<int64_t> task={};
    int64_t serial=0;
    std::optional<Appearance> appearance;
    [[nodiscard]] int64_t number(int key) const;
    [[nodiscard]] std::string text(int key) const;
    void set(int key,int64_t value);
};
using Record=std::shared_ptr<Entity>;
using Records=std::map<int64_t,Record>;
using Keys=std::vector<int64_t>;
using Tasks=std::map<int64_t,int64_t>;
struct Arrival {
    int64_t id,x,y,direction,action;
    std::string path;
    int64_t x2,y2,camp=0;
};
struct Steering : Arrival {
    bool moving,walk,dead;
};
struct RoleEvents {
    Keys leave;
    Record spawn;
};
struct RoleQueue {
    std::deque<Record> pending;
    std::set<int64_t> live;
    std::vector<std::pair<int64_t,int64_t>> fallen;
    int64_t last=-1;
    void remove(int64_t id);
    void bot_death(int64_t id,int64_t now);
    [[nodiscard]] RoleEvents advance(int64_t frame,int64_t now);
    [[nodiscard]] std::optional<Steering> loaded(Arrival,Record actor,bool player,int64_t now);
};
struct MonsterQueue {
    std::deque<Record> pending;
    Records live;
    Keys order;
    int64_t last=-1,inserted=0;
    void receive(Record);
    void depart(int64_t id);
    int64_t advance(int64_t frame);
    [[nodiscard]] std::optional<Steering> loaded(Arrival);
};
struct FieldObjects {
    std::deque<Record> pending;
    Records live;
    Keys order;
    int64_t last=-1,serial=0;
    bool erase(int64_t id);
    bool advance(int64_t frame);
    void clear();
};
class Drops {
    std::map<int64_t,int64_t> expires;
    std::map<int64_t,std::size_t> positions;
    std::vector<std::optional<int64_t>> slots;
    std::vector<std::size_t> vacant;
    Keys snapshot;
    std::size_t cursor=0,used=0;
    int64_t last=-1;
    void expire(int64_t);
    void hide(int64_t);
public:
    std::deque<Record> pending;
    Records live;
    Keys order;
    // Packs hidden by the lifetime pass of the last advance, in slot order. A
    // pack may expire and reappear under the same ID within one advance.
    Keys expired;
    void remove(int64_t);
    void advance(int64_t frame,int64_t local_ms,int64_t server_delta);
    // Render positions: a vacated slot stays empty until the next arrival reuses it.
    [[nodiscard]] const auto& slot_ids() const { return slots; }
};
enum class UnitKind { npc,monster,gather,zone };
struct Unit {
    UnitKind kind;
    int64_t id,resource;
    std::string label;
    int64_t x,y,direction,serial=0;
};
struct Snapshot {
    std::vector<Unit> units;
    int64_t inserted=0;
    std::vector<Entity> observed;
};
class Population {
    Keys npc_order;
    std::vector<Entity> observed;
public:
    Drops packs;
    FieldObjects plants,areas;
    Records residents,monsters;
    MonsterQueue stage;
    bool changed=false;
    int64_t watch=0,revision=0;
    void clear();
    void mark(const Tasks& updates,const Tasks& previous={});
    // Decompressed input only. Drop resources must belong to the active catalog.
    bool receive(int command,std::span<const std::uint8_t>,int64_t map_id,
                 const serialization::Schema&,const std::set<int64_t>& catalog);
    void add(int command,Record);
    void remove(int command,std::string_view payload,int64_t map_id);
    void advance_objects(int64_t frame);
    int64_t advance_monsters(int64_t frame);
    [[nodiscard]] std::optional<Snapshot> drain();
};
} // namespace ktmcore::state
