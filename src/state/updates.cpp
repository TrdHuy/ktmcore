#include <ktmcore/state/updates.hpp>
#include "../text.hpp"
#include "../protocol/fields.hpp"
#include <algorithm>

namespace ktmcore::state {
using namespace serialization;
using protocol::detail::field;
using protocol::detail::number;
using protocol::detail::write;
namespace {
int64_t delta(int64_t a,int64_t b) {
    return int64_t(std::uint64_t(a)-std::uint64_t(b));
}
std::optional<int64_t> parse(std::string_view s,bool trim=true,bool wide=false) {
    if (trim) {
        while (!s.empty() && (unsigned char)s.front()<=32) s.remove_prefix(1);
        while (!s.empty() && (unsigned char)s.back()<=32) s.remove_suffix(1);
    }
    auto n=parse_integer(s);
    if (!n || (!wide && (*n<INT32_MIN || *n>INT32_MAX))) return {};
    return n;
}
template<class T>
T* mutable_value(Object& row,int key) {
    for (auto& [tag,value]:row) if (tag==key) return std::get_if<T>(&value.data);
    return nullptr;
}
Entity* lookup(const Records& rows,int64_t id) {
    auto it=rows.find(id);
    return it==rows.end()?nullptr:it->second.get();
}
} // namespace

Entity* Character::actor(int64_t id) {
    return role.number(1)==id ? &role : lookup(peers,id);
}
const List& Character::titles() const {
    static const List empty;
    auto v=field(role.fields,63);
    auto list=v?std::get_if<List>(&v->data):nullptr;
    return list?*list:empty;
}
Changes Character::text(int cmd,std::string_view input,const std::set<int64_t>& catalog) {
    Changes out;
    if (!number(role.fields,1)) return out;
    auto fields=split_fields(input);
    // PlayZone_Network.cs: exactly two fields; only the second, the GM
    // flag, is read, and it applies to the leader whatever the first says.
    if (cmd==213) {
        if (fields.size()!=2) return out;
        if (auto auth=parse(fields[1])) role.set(43,*auth);
        return out;
    }
    bool funds=cmd==138 || cmd==170;
    bool title=cmd==50130 || cmd==50131;
    std::size_t needed=2;
    if (cmd==50122) needed=6;
    if (cmd==50133 || cmd==141) needed=4;
    if (cmd==50057 || funds) needed=3;
    if (fields.size()<needed || (funds && fields.size()!=3)) return out;
    int64_t v[6]{};
    for (std::size_t i=0;i<needed;++i) {
        auto n=parse(fields[i],!funds && !title,title || cmd==141 || (cmd==50070 && i==1));
        if (!n) return out;
        v[i]=*n;
    }
    auto who=actor(v[0]);
    if (cmd==50133) {
        role.set(47,v[0]);
        role.set(46,v[1]);
    } else if (cmd==50122 && who) {
        int keys[]={6,38,8,39,62};
        for (int i=0;i<5;++i) who->set(keys[i],v[i+1]);
    } else if (cmd==50070 && who) who->set(60,v[1]);
    else if (cmd==50130 && who) who->set(64,v[1]);
    else if (cmd==50131 && catalog.contains(v[1])) {
        auto list=mutable_value<List>(role.fields,63);
        Value item{v[1]};
        if (v[0]==1) {
            if (!list) write(role.fields,63,{List{item}});
            else if (std::find(list->begin(),list->end(),item)==list->end()) list->push_back(item);
        } else if (v[0]==-1 && list) std::erase(*list,item);
    } else if (cmd==50055) {
        out.portrait={{v[0],v[1]}};
        if (who) who->set(24,v[1]);
    } else if (cmd==50056) {
        for (int i=0;i<2;++i) {
            auto old=role.number(22+i);
            if (v[i]>old) out.gains.emplace_back(i?Gain::activity:Gain::stamina,std::int32_t(delta(v[i],old)));
            role.set(22+i,v[i]);
        }
    } else if (cmd==50057) {
        auto jobs=mutable_value<Object>(role.fields,56);
        if (auto job=jobs?mutable_value<Object>(*jobs,int(v[0])):nullptr) {
            write(*job,2,{v[1]});
            write(*job,3,{v[2]});
        }
    } else if (cmd==141 && who==&role) {
        int64_t reward=0;
        if (fields.size()>4) reward=parse(fields[4],true,true).value_or(0);
        else if (v[1]==role.number(5)) reward=delta(v[2],role.number(9));
        role.set(5,v[1]);
        role.set(9,v[2]);
        role.set(44,v[3]);
        if (reward>0) out.gains.emplace_back(Gain::experience,reward);
    } else if (funds && who==&role) {
        for (int i=0;i<2;++i) {
            int tag=cmd==138?(i?41:7):(i?40:32);
            auto old=role.number(tag);
            if (v[i+1]>old) out.gains.emplace_back(Gain(cmd==138?1-i:i+2),delta(v[i+1],old));
            role.set(tag,v[i+1]);
        }
    }
    return out;
}
bool Character::apply(int command,const Object& row,const Records& monsters) {
    if (!number(role.fields,1)) return false;
    if (command!=50069 && !number(row,1)) return false;
    Entity change(row);
    auto id=change.number(1);
    auto who=actor(id);
    if (command==50003 && id>0 && who==&role) {
        role.set(4,change.number(2));
        role.set(45,change.number(3));
        write(role.fields,30,{std::string("-1|-1|-1|-1|-1|-1|-1|-1|-1|-1")});
        write(role.fields,31,{std::string("-1_0")});
        return true;
    }
    if (command==50069) {
        auto list=mutable_value<List>(role.fields,59);
        if (!list) return false;
        for (auto& item:*list) {
            auto entry=std::get_if<Object>(&item.data);
            if (entry && number(*entry,1) && *number(*entry,1)==id) {
                write(*entry,2,{change.number(2)});
                write(*entry,3,{change.number(3)});
                return true;
            }
        }
    }
    if (command==166 && who) {
        for (int i=0;i<(who==&role?3:1);++i) {
            who->set(16+i*2,change.number(2+i));
            who->set(17+i*2,change.number(5+i));
        }
        return true;
    }
    if (command!=50068 && command!=50067) return false;
    auto title=field(row,2);
    if (!title) return false;
    if (who) {
        write(who->fields,command==50068?2:57,*title);
        if (command==50067 && field(row,3)) write(who->fields,58,*field(row,3));
    } else if (auto monster=lookup(monsters,id)) write(monster->fields,command==50068?2:3,*title);
    else return false;
    return true;
}
std::optional<Relocation> Character::relocate(std::string_view payload) {
    auto fields=split_fields(payload);
    if (fields.size()!=4) return {};
    int64_t v[4];
    for (int i=0;i<4;++i) {
        auto n=parse(fields[i],false);
        if (!n) return {};
        v[i]=*n;
    }
    if (v[0]<=0 || v[1]<0 || v[2]<0) return {};
    auto who=actor(v[0]);
    if (!who) who=lookup(bots,v[0]);
    if (!who || who->fields.empty()) return {};
    for (int i=0;i<3;++i) who->set(13+i,v[i+1]);
    return Relocation{v[0],v[1],v[2],v[3]};
}
Refresh Character::refresh(const Object& fields,Population& population) {
    Entity data(fields);
    auto id=data.number(1);
    if (id<=0) return Refresh::none;
    if (auto who=actor(id)) {
        if (who==&role) {
            for (int i=0;i<3;++i) role.set(16+2*i,data.number(5+i));
            return Refresh::local;
        }
        who->set(16,data.number(5));
        return Refresh::peer;
    }
    if (monster_health(population,id,data.number(5))) {
        population.changed=true;
        return Refresh::monster;
    }
    return Refresh::none;
}
std::optional<int64_t> Character::fall(std::string_view text) {
    auto id=parse(text);
    if (!id || *id<=0) return {};
    Entity* who=role.number(1)==*id ? &role : lookup(peers,*id);
    if (!who) who=lookup(bots,*id);
    if (who) who->set(16,0);
    return id;
}
bool monster_health(Population& population,int64_t id,int64_t hp,int64_t limit) {
    auto row=lookup(population.monsters,id);
    if (!row || (row->number(9)==hp && (limit<0 || row->number(10)==limit))) return false;
    auto& live=population.stage.live;
    if (lookup(live,id)==row && row->number(9)<=0 && hp>0)
        live[id]=std::make_shared<Entity>(*row);
    row->set(9,hp);
    if (limit>=0) row->set(10,limit);
    return lookup(live,id)==row;
}
void Hotkeys::change(Entity& role,std::optional<std::string> keys,std::optional<std::string> aura,int64_t now) {
    auto update=[&](int tag,const std::optional<std::string>& text) {
        if (!text) return;
        write(role.fields,tag,{*text});
        auto due=delta(now,-1000);
        for (auto& [key,time]:pending) if (key==tag) { time=due; return; }
        pending.emplace_back(tag,due);
    };
    update(30,keys);
    update(31,aura);
}
std::vector<Shortcut> Hotkeys::due(const Entity& role,int64_t now) {
    std::vector<Shortcut> packets;
    std::erase_if(pending,[&](auto item) {
        if (now<item.second) return false;
        packets.emplace_back(item.first==30?45002:45003,role.text(item.first));
        return true;
    });
    return packets;
}
std::optional<Shortcut> Hotkeys::toggle(Entity& role) {
    auto value=role.text(31);
    auto parts=split_fields(value,'_');
    if (parts.size()!=2 || (parts[1]!="0" && parts[1]!="1")) return {};
    auto id=parse_integer(parts[0]);
    if (!id || *id<=0) return {};
    auto text=std::to_string(*id)+(parts[1]=="0"?"_1":"_0");
    write(role.fields,31,{text});
    return Shortcut{45003,text};
}
} // namespace ktmcore::state
