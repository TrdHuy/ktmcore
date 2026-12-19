#include <ktmcore/state/population.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"
#include <algorithm>

namespace ktmcore::state {
namespace {
int64_t sum(int64_t a,int64_t b) { return int64_t(std::uint64_t(a)+std::uint64_t(b)); }
Record next(std::deque<Record>& pending,int64_t& last,int64_t frame) {
    if (last==frame || frame%5 || pending.empty()) return {};
    last=frame;
    auto row=pending.front();
    pending.pop_front();
    return row;
}
void cancel(std::deque<Record>& pending,int64_t id) {
    // Keep a tombstone to consume the original frame slot.
    for (auto& row:pending) if (row && row->number(1)==id) row.reset();
}
Steering steer(Arrival a) {
    bool walk=a.action==2;
    bool moving=(walk || a.action==3) && (!a.path.empty() ||
        (a.x2!=-1 && a.y2!=-1 && (a.x!=a.x2 || a.y!=a.y2)));
    if (moving && !a.path.empty()) a.x2=a.y2=-1;
    bool dead=a.action==10;
    return {std::move(a),moving,moving && walk,dead};
}
} // namespace

int64_t Entity::number(int key) const {
    auto n=protocol::detail::number(fields,key);
    return n ? *n : 0;
}
std::string Entity::text(int key) const {
    auto f=protocol::detail::field(fields,key);
    auto text=f?std::get_if<std::string>(&f->data):nullptr;
    return text?*text:"";
}
void Entity::set(int key,int64_t value) { protocol::detail::write(fields,key,{value}); }

void RoleQueue::remove(int64_t id) {
    std::erase_if(fallen,[&](auto pair){return pair.first==id;});
    live.erase(id);
    cancel(pending,id);
}
void RoleQueue::bot_death(int64_t id,int64_t now) {
    if (live.contains(id) && std::none_of(fallen.begin(),fallen.end(),[&](auto pair){return pair.first==id;}))
        fallen.emplace_back(id,now);
}
RoleEvents RoleQueue::advance(int64_t frame,int64_t now) {
    RoleEvents events;
    std::erase_if(fallen,[&](auto pair) {
        if (now<pair.second || std::uint64_t(now)-std::uint64_t(pair.second)<3000) return false;
        live.erase(pair.first);
        events.leave.push_back(pair.first);
        return true;
    });
    events.spawn=next(pending,last,frame);
    if (events.spawn) {
        auto id=events.spawn->number(1);
        std::erase_if(fallen,[&](auto pair){return pair.first==id;});
        live.insert(id);
    }
    return events;
}
std::optional<Steering> RoleQueue::loaded(Arrival a,Record actor,bool player,int64_t now) {
    if (!live.contains(a.id) || !actor) return {};
    if (player && !actor->text(33).empty()) a.action=8;
    else if (player) actor->set(51,a.camp);
    if (!player && a.action==10) bot_death(a.id,now);
    return steer(std::move(a));
}
void MonsterQueue::receive(Record row) {
    if (row->number(9)>0) pending.push_back(row);
    else if (auto it=live.find(row->number(1));it!=live.end()) it->second=row;
}
void MonsterQueue::depart(int64_t id) {
    live.erase(id);
    std::erase(order,id);
    cancel(pending,id);
}
int64_t MonsterQueue::advance(int64_t frame) {
    auto row=next(pending,last,frame);
    if (!row || row->number(9)<=0) return 0;
    inserted=row->number(1);
    if (live.insert_or_assign(inserted,row).second) order.push_back(inserted);
    return inserted;
}
std::optional<Steering> MonsterQueue::loaded(Arrival a) {
    auto it=live.find(a.id);
    if (it==live.end() || it->second->number(9)<=0) return {};
    auto& row=it->second;
    if (a.action==10) {
        row=std::make_shared<Entity>(*row);
        row->set(9,0);
    }
    row->set(6,a.x);
    row->set(7,a.y);
    row->set(8,a.direction);
    return steer(std::move(a));
}
void FieldObjects::clear() { pending.clear(); live.clear(); order.clear(); last=-1; }
bool FieldObjects::erase(int64_t id) {
    std::erase_if(pending,[&](auto& row){return row->number(1)==id;});
    std::erase(order,id);
    return live.erase(id)>0;
}
bool FieldObjects::advance(int64_t frame) {
    auto row=next(pending,last,frame);
    if (!row) return false;
    row->serial=serial=sum(serial,1);
    auto id=row->number(1);
    if (live.insert_or_assign(id,row).second) order.push_back(id);
    return true;
}
void Drops::hide(int64_t id) {
    auto it=positions.find(id);
    if (it==positions.end()) return;
    vacant.push_back(it->second);
    slots[it->second].reset();
    positions.erase(it);
    expires.erase(id);
    live.erase(id);
    std::erase(order,id);
}
void Drops::remove(int64_t id) {
    std::erase_if(pending,[&](auto& row){return row->number(2)==id;});
    hide(id);
}
void Drops::expire(int64_t server) {
    if (snapshot.empty()) {
        if (expires.empty()) return;
        for (auto id:slots) if (id) snapshot.push_back(*id);
        cursor=0;
    }
    while (cursor<snapshot.size()) {
        if (used>1) { used=0; return; }
        auto id=snapshot[cursor++];
        auto it=expires.find(id);
        if (it==expires.end()) continue;
        ++used;
        if (server>=it->second) {
            hide(id);
            expired.push_back(id);
        }
    }
    snapshot.clear();
}
void Drops::advance(int64_t frame,int64_t local,int64_t delta) {
    if (frame==last) return;
    last=frame;
    expired.clear();
    expire(sum(local,delta));
    if (frame%5 || pending.empty()) return;
    auto row=pending.front();
    pending.pop_front();
    auto id=row->number(2);
    if (!live.emplace(id,row).second) return;
    order.push_back(id);
    if (vacant.empty()) {
        positions[id]=slots.size();
        slots.push_back(id);
    } else {
        auto pos=vacant.back();
        vacant.pop_back();
        positions[id]=pos;
        slots[pos]=id;
    }
    expires[id]=sum(local,60000);
}

void Population::clear() {
    observed.clear();
    packs=Drops{};
    areas.clear();
    plants.clear();
    npc_order.clear();
    residents.clear();
    monsters.clear();
    stage=MonsterQueue{};
    changed=false;
}
void Population::mark(const Tasks& updates,const Tasks& previous) {
    auto apply=[](const Tasks& tasks,Records& records,int tag,bool initial=false) {
        bool touched=false;
        for (auto& [id,row]:records) {
            if (initial && row->task) continue;
            auto it=tasks.find(row->number(tag));
            if (it!=tasks.end()) { row->task=it->second; touched=true; }
        }
        return touched;
    };
    if (!previous.empty()) apply(previous,residents,2,true);
    if (updates.empty()) return;
    if (apply(updates,residents,2)) revision=sum(revision,1);
    apply(updates,stage.live,11);
    apply(updates,plants.live,2);
    apply(updates,areas.live,4);
}
bool Population::receive(int command,std::span<const std::uint8_t> bytes,int64_t map_id,
                         const serialization::Schema& schema,const std::set<int64_t>& catalog) {
    using namespace serialization;
    std::optional<Object> fields;
    switch(command) {
        case 147: fields=decode_message(schema,"new_goods_pack_data",bytes,{2,5}); break;
        case 50039: fields=decode_message(schema,"grow_point_object",bytes,{1,2}); break;
        case 50050: fields=decode_message(schema,"dynamic_area",bytes,{1,4}); break;
        // NPC.AutoID starts at zero on GameServer. Protobuf omits the
        // default actor ID 0; the positive template field is the discriminator.
        case 408: fields=decode_message(schema,"npcrole",bytes,{2}); break;
        case 122: fields=decode_message(schema,"monster_data",bytes,{1}); break;
        case 148: case 409: case 127: case 50040: case 50051:
            remove(command,std::string(bytes.begin(),bytes.end()),map_id);
            return true;
        default: return false;
    }
    if (!fields) return false;
    auto row=std::make_shared<Entity>(std::move(*fields));
    if (command==147 && !catalog.contains(row->number(5))) return false;
    if (command==408 && (row->number(1)<0 || row->number(2)<=0)) return false;
    add(command,row);
    return true;
}
void Population::add(int command,Record row) {
    if (!row) return;
    auto id=row->number(1);
    switch (command) {
        case 147: packs.pending.push_back(row); break;
        case 50039: plants.pending.push_back(row); break;
        case 50050: areas.pending.push_back(row); break;
        case 408:
            if (residents.emplace(id,row).second) { npc_order.push_back(id); changed=true; }
            break;
        case 122:
            monsters[id]=row;
            stage.receive(row);
            if (watch && row->number(11)==watch) observed.push_back(*row);
            changed=true;
            break;
    }
}
void Population::remove(int command,std::string_view payload,int64_t map_id) {
    auto tokens=split_fields(payload);
    if (tokens.size()!=2) return;
    auto id=parse_integer(tokens[0]),map=parse_integer(tokens[1]);
    if (!id || !map) return;
    if (command==148) packs.remove(*id);
    else if (command==127) {
        if (monsters.erase(*id)) { stage.depart(*id); changed=true; }
    } else if (*map==map_id) {
        if (command==409 && residents.erase(*id)) { std::erase(npc_order,*id); changed=true; }
        if (command==50040 && plants.erase(*id)) changed=true;
        if (command==50051 && areas.erase(*id)) changed=true;
    }
}
void Population::advance_objects(int64_t frame) {
    if (plants.advance(frame)) changed=true;
    if (areas.advance(frame)) changed=true;
}
int64_t Population::advance_monsters(int64_t frame) {
    auto id=stage.advance(frame);
    if (id) changed=true;
    return id;
}
std::optional<Snapshot> Population::drain() {
    if (!changed) return {};
    changed=false;
    Snapshot out;
    for (auto id:npc_order) {
        auto& n=*residents.at(id);
        out.units.push_back({UnitKind::npc,id,n.number(2),n.text(3),n.number(5),n.number(6),n.number(8)});
    }
    for (auto id:stage.order) {
        auto& n=*stage.live.at(id);
        if (n.number(9)>0)
            out.units.push_back({UnitKind::monster,id,n.number(11),n.text(2),n.number(6),n.number(7),n.number(8)});
    }
    for (auto id:plants.order) {
        auto& n=*plants.live.at(id);
        out.units.push_back({UnitKind::gather,sum(0x7F400000,id),n.number(2),n.text(3),n.number(4),n.number(5),0,n.serial});
    }
    for (auto id:areas.order) {
        auto& n=*areas.live.at(id);
        out.units.push_back({UnitKind::zone,sum(0x7F410000,id),n.number(4),n.text(5),n.number(2),n.number(3),0,n.serial});
    }
    out.inserted=stage.inserted;
    stage.inserted=0;
    out.observed.swap(observed);
    return out;
}
} // namespace ktmcore::state
