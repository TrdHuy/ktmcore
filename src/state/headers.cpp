#include <ktmcore/state/headers.hpp>
#include "../protocol/fields.hpp"
#include <algorithm>

namespace ktmcore::state {
namespace {
std::string currency(Gain gain) {
    switch (gain) {
        case Gain::bound:return "Bạc khóa";
        case Gain::coins:return "Bạc";
        case Gain::gems:return "Đồng";
        case Gain::bound_gems:return "Đồng khóa";
        default:return {};
    }
}
} // namespace
std::string money(int64_t value) {
    std::string out;
    auto append=[&](int64_t n,std::string_view unit) {
        if (!out.empty()) out+=" ";
        out+=std::to_string(n);
        out+=unit;
    };
    if (value>=100000000) append(value/100000000," Ức");
    if (auto n=value/10000%10000;n>0) append(n," Vạn");
    if (value%10000 || out.empty()) append(value%10000,"");
    return out;
}
MoneyNotice wallet(Gain gain,int64_t amount) {
    auto name=currency(gain);
    if (name.empty()) return {};
    auto value=money(amount);
    return {name+" +"+value,"Nhận được "+value+" "+name};
}
std::string wallet_label(Gain gain,int64_t amount) {
    auto name=currency(gain);
    return name.empty()?std::string{}:name+"  "+money(amount);
}
int percent(int64_t current,int64_t maximum) {
    if (maximum<=0) return 0;
    auto numerator=int64_t(std::uint64_t(current)*100);
    return int(std::clamp<int64_t>(numerator/maximum,0,100));
}
std::optional<std::size_t> mantle(int64_t value,std::span<const double> levels) {
    std::optional<std::size_t> best;
    for (std::size_t i=0;i<levels.size();++i)
        if (levels[i]<=value/10000.0 && (!best || levels[i]>levels[*best])) best=i;
    return best;
}
std::optional<std::size_t> office(int64_t rank,std::span<const int64_t> levels) {
    for (std::size_t i=0;i<levels.size();++i) if (levels[i]==rank) return i;
    return {};
}
Header header(const Entity& role,Position point,Position focus,float zoom,HeaderFlags flags) {
    auto field=protocol::detail::field(role.fields,54);
    auto mount=field?std::get_if<bool>(&field->data):nullptr;
    bool mounted=mount && *mount;
    bool show=flags.leader || flags.name;
    Position anchor{focus.x+(point.x-focus.x)*zoom,focus.y+(point.y-focus.y)*zoom};
    int hp=role.number(17)?percent(role.number(16),role.number(17)):-1;
    int mp=flags.mp && role.number(19)?percent(role.number(18),role.number(19)):-1;
    return {show?role.text(2):"",show?role.text(57):"",show?role.text(58):"",hp,mp,
            flags.leader || flags.hp?std::max(hp,0):-1,flags.mp?std::max(mp,0):-1,
            {anchor.x,anchor.y-(mounted?90:70)*zoom},{anchor.x,anchor.y-(mounted?130:120)*zoom}};
}
bool show_header(bool leader,bool record,bool activation,bool tracking,bool sampled) {
    return !activation && (leader || (record && (!tracking || sampled)));
}
} // namespace ktmcore::state
