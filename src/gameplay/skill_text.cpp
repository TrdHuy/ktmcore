#include <ktmcore/gameplay/skill_text.hpp>
#include <algorithm>
#include <cmath>

namespace ktmcore::gameplay {
namespace {
using Numbers = std::array<int,3>;
std::string paint(std::string value, std::string_view color) {
    return "<color=#"+std::string(color)+">"+value+"</color>";
}
std::string sign(std::int64_t value) { return (value >= 0 ? "+" : "")+std::to_string(value); }
std::string fill(std::string text, const std::vector<std::string>& args) {
    for (std::size_t i = 0; i < args.size(); ++i) {
        auto token = "{"+std::to_string(i)+"}";
        for (auto at = text.find(token); at != text.npos; at = text.find(token,at+args[i].size()))
            text.replace(at,token.size(),args[i]);
    }
    return text;
}

template<class Map>
std::vector<int> ordered(const Map& map, const std::vector<int>& base,
                         const std::vector<int>& added = {}) {
    std::vector<int> result;
    result.reserve(map.size());
    for (auto ids : {&base,&added}) {
        for (int id : *ids)
            if (map.contains(id) && std::find(result.begin(),result.end(),id) == result.end())
                result.push_back(id);
    }
    if (result.size() != map.size()) {
        auto offset = std::ssize(result);
        for (auto& [id,value] : map)
            if (std::find(result.begin(),result.end(),id) == result.end()) result.push_back(id);
        std::sort(result.begin()+offset,result.end());
    }
    return result;
}

std::string element_text(int element) {
    constexpr const char* names[] = {"Vô","Kim","Mộc","Thủy","Hỏa","Thổ"};
    constexpr const char* colors[] = {"cccccc","ffe552","77ff33","61d7ff","ff4242","debba0"};
    if (element < 0 || element > 5) element = 0;
    return paint(names[element],colors[element]);
}
}

std::string SymbolText::argument(std::string_view op, const Numbers& v) const {
    if (op == "neg") return sign(-std::int64_t(v[0]));
    if (op == "product") return std::to_string(std::int32_t(std::uint32_t(v[1])*std::uint32_t(v[2])));
    if (op == "state") return states.contains(v[0]) ? states.at(v[0]) : "";
    if (op == "channel") return v[2] == 1 ? "ngoại" : v[2] == 2 ? "nội" : "nội ngoại";
    bool plus = op.starts_with('+');
    if (plus) op.remove_prefix(1);
    if (op.empty() || op.front() < '0' || op.front() > '2') return {};
    auto number = v[op.front()-'0'];
    if (op.size() == 1) return plus ? sign(number) : std::to_string(number);
    auto divisor = op.substr(1);
    if (divisor != "/18" && divisor != "/100") return {};
    // Utils.Truncate(float, 1) scales in double, then returns a single.
    // Keep the negative zero and shortest round-tripping integer used by .NET.
    float time = float(number)/(divisor == "/18" ? 18.f : 100.f);
    float duration = float(std::trunc(double(time)*10)/10);
    if (duration == 0) return std::signbit(duration) ? "-0" : "0";
    if (std::abs(duration) >= 16777216.f) {
        // Int32 / 18 has at most nine decimal digits and a ULP of at most 8.
        for (int unit : {100,10}) {
            auto value = std::llround(double(duration)/unit)*unit;
            if (float(value) == duration) return std::to_string(value);
        }
    }
    auto tenths = std::int64_t(std::nearbyint(double(duration)*10));
    auto text = std::to_string(tenths/10);
    if (tenths < 0 && tenths > -10) text = "-0";
    if (tenths%10) text += "."+std::to_string(std::abs(tenths%10));
    return text;
}

std::string SymbolText::format(std::string_view name, const std::vector<std::string>& args) const {
    auto it = ids.find(std::string(name));
    if (it == ids.end() || !descriptions.contains(it->second)) return "Symbol Not Found :"+std::string(name);
    return fill(descriptions.at(it->second),args);
}

std::string SymbolText::describe(int key, const Numbers& values) const {
    auto it = rules.find(key);
    if (it == rules.end() || !descriptions.contains(it->second.symbol)) return {};
    std::vector<std::string> args;
    for (auto& op : it->second.arguments) args.push_back(argument(op,values));
    return fill(descriptions.at(it->second.symbol),args);
}

const std::vector<int>& SkillText::order(const Skill& skill) const {
    static const std::vector<int> empty;
    auto it = book_.curve_order.find(skill.curve);
    return it == book_.curve_order.end() ? empty : it->second;
}

Description SkillText::expand(const SkillCard& card) const {
    Description out;
    auto skill = book_.skill(card.id);
    for (auto& line : card.lines) {
        if (line.level && skill)
            append(out,*skill,line.properties,order(*skill),*line.level,card.support,false,false,{});
        else out.push_back(line);
    }
    return out;
}

Description SkillText::describe(int id, int level, const SkillSupport& support) const {
    Description out;
    if (auto skill = book_.skill(id))
        append(out,*skill,book_.display_properties(id,level,support),order(*skill),level,support,false,false,{});
    return out;
}

std::string SkillText::trigger(const Trigger& t) const {
    if (t.lost_buff != -1) {
        auto skill = book_.skill(t.lost_buff);
        if (!skill) return {};
        return "Khi mất trạng thái "+paint("["+skill->name+"]","ffd429")+", có tỷ lệ";
    }
    if (t.when_hit && t.hit_target) return "Khi bị đánh trúng hoặc bị đánh trúng có tỷ lệ";
    if (t.hit_target) return "Đánh trúng mục tiêu có tỷ lệ";
    if (t.hp_below != -1)
        return "Khi sinh lực giảm xuống dưới "+paint(std::to_string(t.hp_below)+"%","ffd429")+", có tỷ lệ";
    if (t.when_hit) return "Khi bị đánh trúng có tỷ lệ";
    if (t.crit) return "Khi đánh chí mạng có tỷ lệ";
    if (t.after_die) return "Khi bị trọng thương có tỷ lệ";
    if (t.total_crit > 0) return "Khi đánh chí mạng tổng cộng "+std::to_string(t.total_crit)+" lần, có";
    for (auto ids : {&t.hit_by,&t.hit_with}) {
        if (ids->empty()) continue;
        std::string names;
        for (int id : *ids) {
            auto skill = book_.skill(id);
            if (!skill) continue;
            if (!names.empty()) names += ", ";
            names += "<color=yellow>["+skill->name+"]</color>";
        }
        std::string action = ids == &t.hit_by ? "Khi bị đánh trúng bởi" : "Khi đánh trúng mục tiêu bằng";
        return action+" một trong các kỹ năng "+names+", có";
    }
    const std::string timers[] = {"Nếu không dùng kỹ năng trong vòng",
        "Nếu không dùng kỹ năng làm mất trạng thái ẩn thân trong vòng","Sau mỗi"};
    for (std::size_t i = 0; i < 3; ++i)
        if (t.timers[i] != -1) return timers[i]+" "+symbols_.argument("0/18",{t.timers[i]})+" giây, có";
    return {};
}

void SkillText::automatic(Description& out, int id, int level, const SkillSupport& support, Chain chain) const {
    auto values = book_.automatic(id,level);
    if (!values || !triggers.contains(id) || !chain.automatic.insert(id).second) return;
    auto& entry = triggers.at(id);
    auto skill = book_.skill(entry.cast);
    auto condition = trigger(entry);
    if (!skill || condition.empty()) return;
    int cast = values->level == -1 ? level : values->level;
    out.push_back({condition+" "+paint(std::to_string(values->percent)+"%","ffd429")+" kích hoạt:"});
    out.push_back({skill->name+" (Cấp "+std::to_string(cast)+")","42ff29"});
    append(out,*skill,book_.display_properties(skill->id,cast,support),order(*skill),cast,support,false,false,chain);
    if (values->delay/18 > 0)
        out.push_back({"Giãn cách kích hoạt liên tục: "+paint(std::to_string(values->delay/18)+" giây","ffd429")});
    if (values->maximum > 0)
        out.push_back({"Kích hoạt tối đa: "+paint(std::to_string(values->maximum)+" lần","ffd429")});
}

void SkillText::append(Description& out, const Skill& skill, const Properties& props,
                       const std::vector<int>& base, int level, const SkillSupport& support,
                       bool child, bool preview, Chain chain) const {
    static const SkillBonus empty;
    // Separators and trimming count only the lines this call adds.
    const auto start = out.size();
    auto blank = [&] { out.push_back({"","ffffff"}); };
    auto& bonus = support.contains(skill.id) ? support.at(skill.id) : empty;
    auto keys = ordered(props,base,preview ? empty.order : bonus.order);
    auto symbol = [&](int id) { return symbols_.names.contains(id) ? symbols_.names.at(id) : std::string{}; };
    std::unordered_map<std::string,Numbers> fields;
    for (int key : keys) fields[symbol(key)] = props.at(key).values;
    auto numbers = [](Numbers v) {
        return std::vector<std::string>{std::to_string(v[0]),std::to_string(v[1]),std::to_string(v[2])};
    };
    if (!child) {
        if (fields.contains("skill_cost_v"))
            out.push_back({symbols_.format("skill_cost_v",numbers(fields.at("skill_cost_v"))),"3d9eff"});
        bool supplied = fields.contains("skill_attackradius");
        auto radius = supplied ? fields.at("skill_attackradius") : Numbers{skill.radius};
        if (radius[0] > 0) {
            auto args = numbers(radius);
            if (!supplied) args.resize(1);
            out.push_back({symbols_.format("skill_attackradius",args),"3d9eff"});
        }
    }
    std::vector<int> targets;
    std::unordered_map<int,Description> groups;
    auto group = [&](int id) -> Description& {
        if (!groups.contains(id)) targets.push_back(id);
        return groups[id];
    };
    auto label = [&](const Skill& target) {
        out.push_back({"Hỗ trợ: "+paint("["+target.name+"]","0dff00"),"f868f1"});
    };
    static const std::set<std::string> additions = {
        "addmissilethroughrate","addpowerwhencol","addrangewhencol","addmissilenum","decautoskillcdtime",
        "addmissilerange","addmissilerange2","addmissilerange3","addmissilerange4","addmissilerange5","addmissilerange6"
    };
    for (int key : keys) {
        auto name = symbol(key);
        auto v = props.at(key).values;
        auto args = numbers(v);
        std::string text;
        if (name == "skill_statetime" || name == "missile_lifetime_v") {
            if (name == "missile_lifetime_v" || (!child && v[0] > 0))
                text = symbols_.format(name,{symbols_.argument("0/18",v)});
        } else if (name == "missile_hitcount" || name == "skill_maxmissile") {
            text = symbols_.format(name,args);
        } else if (name == "missile_ablility" || name == "missile_speed_v" ||
                   name == "missile_range" || name == "skill_attackradius") {
            if (preview) text = symbols_.format(name,{args[name == "missile_range" ? 2 : 0]});
        } else if (name == "skill_cost_v") continue;
        else if (name == "skill_param1_v") {
            if (skill.curve == "miyingzong") text = "Cự ly di chuyển tối đa: "+paint(args[0],"ffff1a");
        } else if (name == "seriesdamage_r") {
            text = symbols_.format(name,{args[0],element_text(skill.element)});
        } else if (name == "addedwith_enemycount") {
            out.push_back({symbols_.format(name,{args[2],args[1]})});
            auto next = chain;
            auto linked = book_.skill(v[0]);
            if (linked && next.links.emplace(key,v[0]).second) {
                // Property source changes, elemental and support context remain the parent's.
                auto values = book_.properties(linked->id,level);
                Spells::merge_values(values,bonus.props);
                append(out,skill,values,order(*linked),level,support,true,false,next);
            }
        } else if (additions.contains(name)) {
            if (name == "decautoskillcdtime") args = {symbols_.argument("2/18",v)};
            else args.erase(args.begin());
            group(v[0]).push_back({symbols_.format(name,args)});
        } else if (name == "addstartskill" || name == "addflyskill" || name == "addvanishskill") {
            auto source = book_.skill(v[0]);
            auto& rows = group(v[0]);
            auto linked = book_.skill(name == "addstartskill" ? v[1] : v[0]);
            auto next = chain;
            if (source && linked && next.links.emplace(key,linked->id).second) {
                rows.push_back({"Khi thi triển <color=yellow>["+source->name+
                                "]</color> đồng thời thi triển <color=yellow>["+linked->name+"]</color>"});
                append(rows,*linked,book_.display_properties(linked->id,v[2],support),order(*linked),
                       v[2],support,true,false,next);
            }
        } else text = symbols_.describe(key,v);
        if (!text.empty() && text.find('{') == text.npos) out.push_back({text});
    }
    if (!child && bonus.damage > 0)
        out.push_back({"Sát thương cộng thêm từ các kỹ năng hỗ trợ: "+paint(std::to_string(bonus.damage)+"%","ffff1a")});
    std::string previous = "0";
    for (auto name : {"skill_mintimepercast_v","skill_mintimepercastonhorse_v"}) {
        auto delay = symbols_.argument("0/18",fields[name]);
        if (delay != "0" && delay != previous) out.push_back({symbols_.format(name,{delay})});
        previous = delay;
    }
    if (!child) {
        for (int id = 1793; id <= 1798; ++id) {
            if (!props.contains(id)) continue;
            auto v = props.at(id).values;
            if (auto target = book_.skill(v[0]))
                out.push_back({symbols_.format(symbol(id),{target->name,std::to_string(v[1]),std::to_string(v[2])}),"4ce600"});
        }
    }
    for (int id : targets) {
        if (auto target = book_.skill(id)) {
            label(*target);
            out.insert(out.end(),groups[id].begin(),groups[id].end());
        }
    }
    if (!child) {
        auto link = fields["addenchant"];
        int enchant = link[0];
        if (link[1] > 0 && book_.related.contains(enchant)) {
            if (out.size() > start) blank();
            auto& ids = book_.related_order.contains(enchant) ? book_.related_order.at(enchant) : empty.order;
            for (int id : ordered(book_.related.at(enchant),ids)) {
                auto target = book_.skill(id);
                if (!target) continue;
                label(*target);
                const auto& sequence = book_.enchant_order.contains(enchant) && book_.enchant_order.at(enchant).contains(id)
                    ? book_.enchant_order.at(enchant).at(id) : empty.order;
                append(out,*target,book_.enchant(enchant,id,link[1]),sequence,link[1],support,true,true,chain);
            }
        }
        auto event = [&](const std::string& name, int fallback, std::string message) {
            int id = fields.contains(name) ? fields.at(name)[0] : fallback;
            auto target = book_.skill(id);
            if (!target || target->curve == "empty") return;
            if (out.size() > start) blank();
            out.push_back({message+": "+paint("["+target->name+" (Cấp "+std::to_string(level)+")]","0dff00"),"ffadfa"});
            auto before = out.size();
            append(out,*target,book_.display_properties(id,level,support),order(*target),level,support,true,false,chain);
            // Unity's AppendLine still adds a line for a child with no visible properties.
            if (out.size() == before) blank();
        };
        event("skill_startevent",skill.start_skill,"Đồng thời thi triển");
        event("skill_flyevent",-1,"Đồng thời thi triển");
        event("skill_vanishedevent",skill.vanish_skill,"Kết thúc thi triển");
        event("skill_collideevent",skill.finish_skill,"Đánh trúng thi triển");
    }
    if (fields.contains("autoskill")) {
        auto v = fields.at("autoskill");
        automatic(out,v[0],v[1],support,chain);
    }
    while (out.size() > start && out.back().text.empty()) out.pop_back();
}
} // namespace ktmcore::gameplay
