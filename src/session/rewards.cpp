#include <ktmcore/session/rewards.hpp>
#include <ktmcore/state/population.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::session {
using namespace serialization;
using namespace protocol;
using state::Entity;
using std::int64_t;
namespace {
template<class T>
const T* get(const Object& row,int tag) {
    auto v=detail::field(row,tag);
    return v?std::get_if<T>(&v->data):nullptr;
}
std::vector<Entity> children(const Object& row,int tag) {
    std::vector<Entity> out;
    if (auto list=get<List>(row,tag)) for (auto& item:*list)
        if (auto entry=std::get_if<Object>(&item.data)) out.emplace_back(*entry);
    return out;
}
std::vector<Prize> prizes(const Object& page) {
    std::vector<Prize> out;
    for (auto& item:children(page,1)) out.push_back({item.number(1),item.number(2),item.text(3)});
    return out;
}
std::string label(const Object& row,int tag) {
    std::string result;
    for (auto& gift:children(row,tag)) {
        if (!result.empty()) result+='|';
        result+=std::to_string(gift.number(1))+","+std::to_string(gift.number(2));
    }
    return result;
}
} // namespace
void Rewards::clear() { *this=Rewards{}; }
std::optional<Rewards::Request> Rewards::open(int kind,int64_t role) {
    if (kind!=541 && kind!=543 && kind!=553 && kind!=634 && kind!=637 && kind!=850) return {};
    clear();
    category=kind;
    return Request{kind,std::to_string(role)};
}
std::optional<Rewards::Request> Rewards::claim(int64_t role,int id,int activity) {
    std::optional<std::string> body;
    if (category==850) body=monthly.claim(role,id);
    else if (category==637) {
        for (auto& row:visible) if (row.prize.id==id && row.activity==activity && row.state==1)
            body=std::to_string(role)+":"+std::to_string(activity)+":"+std::to_string(id);
    } else body=page.claim(role,id);
    if (!body) return {};
    return Request{category+1,std::move(*body)};
}
void Rewards::refresh() {
    visible.clear();
    if (category==850) {
        if (auto config=get<Object>(metadata,5)) for (auto& gift:children(*config,1)) {
            int day=int(gift.number(1));
            visible.push_back({{day,day,gift.text(2)},monthly.status(day),0,0,monthly.state(day)==0});
        }
    } else if (category==637) {
        for (auto& row:bonuses) visible.push_back({row.prize,row.state,int64_t(row.activity),row.amount});
    } else for (auto& row:page.rows()) visible.push_back({row.prize,row.state});
}
bool Rewards::advance(int64_t now,double delta) {
    if (!page.advance(now,delta)) return false;
    detail::write(metadata,4,{int64_t(page.record())});
    detail::write(metadata,5,{int64_t(page.step())});
    refresh();
    return true;
}
RewardUpdate Rewards::receive(int cmd,std::span<const std::uint8_t> bytes,const Schema& schema,int level,int64_t now) {
    if (!category || (category!=cmd && category+1!=cmd)) return {};
    if (cmd==category+1) {
        std::string text(bytes.begin(),bytes.end());
        RewardUpdate result;
        if (category==850) {
            auto code=monthly.reply(text);
            if (!code) return {};
            if (*code>0 && *code<=8) result.notice=code;
            if (*code==0) detail::write(metadata,3,{monthly.days()});
        } else if (category==637) {
            auto update=bonus_update(text,bonuses);
            if (!update.changed) return {false,false,false,update.error};
        } else if (category<=543) {
            if (!page.roll(text,now)) return {};
        } else {
            auto status=page.reward(text);
            if (!status) return {};
            if (*status!=1) {
                if (*status==-101 || *status==-103 || *status==-2 || *status==-3) result.notice=status;
                return result;
            }
        }
        refresh();
        result.publish=true;
        return result;
    }
    replied=cmd;
    static const std::map<int,std::string_view> forms{{541,"every_day_on_line_event"},{543,"seven_days_login"},
        {553,"total_day_login_series"},{634,"level_up_gift_config"},{637,"rechage_acitivty"},{850,"yue_ka_data"}};
    auto decoded=decode_message(schema,forms.at(cmd),bytes);
    if (cmd==637) {
        overview.clear();
        bonuses.clear();
        invalid_total=false;
        if (!decoded) { visible.clear(); return {true,false,true}; }
        using Kind=BonusKind;
        constexpr std::pair<Kind,int> sections[]={{Kind::first,3},{Kind::daily,4},{Kind::total,2},{Kind::spending,1}};
        for (auto [kind,index]:sections) if (auto data=get<Object>(*decoded,index)) {
            auto status=get<std::string>(*data,kind==Kind::first?4:2);
            if (!status || status->empty()) continue;
            auto value=bonus_page(kind,*status,prizes(*data));
            if (value.summary) overview[kind]=*value.summary;
            invalid_total|=value.invalid_total;
            bonuses.insert(bonuses.end(),value.rows.begin(),value.rows.end());
        }
    } else if (!decoded) return {};
    else if (cmd==850) {
        auto config=get<Object>(*decoded,5);
        if (!config) return {};
        std::vector<int> days;
        for (auto& gift:children(*config,1)) days.push_back(int(gift.number(1)));
        if (days.empty()) return {};
        auto owned=get<bool>(*decoded,1);
        Entity data(*decoded);
        monthly.load(owned && *owned,int(data.number(2)),data.text(3),std::move(days));
    } else if (cmd==634 || cmd==553) {
        std::vector<std::uint32_t> flags;
        Entity data(*decoded);
        if (cmd==553) flags.push_back(std::uint32_t(data.number(5)));
        else if (auto list=get<List>(*decoded,2)) for (auto& v:*list)
            if (auto number=std::get_if<int64_t>(&v.data)) flags.push_back(std::uint32_t(*number));
        page.milestones(cmd==634,cmd==634?level:int(data.number(4)),std::move(flags),prizes(*decoded));
    } else {
        bool online=cmd==541;
        Entity data(*decoded);
        auto open=get<bool>(*decoded,online?2:3);
        std::vector<Prize> gifts;
        for (auto& item:children(*decoded,online?3:1))
            gifts.push_back({item.number(online?1:2),item.number(online?2:3),label(item.fields,online?3:1)});
        page.daily(online,open && *open,int(data.number(4)),int(data.number(5)),data.text(6),std::move(gifts),now);
    }
    metadata=std::move(*decoded);
    refresh();
    return {true,cmd==553 || cmd==634 || cmd==850};
}
} // namespace ktmcore::session
