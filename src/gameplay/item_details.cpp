#include <ktmcore/gameplay/item_details.hpp>
#include <ktmcore/gameplay/crafting.hpp>
#include <ktmcore/gameplay/conversions.hpp>
#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>
#include <charconv>
#include <regex>

namespace ktmcore::gameplay {
namespace {
using std::to_string;
using std::string;
using std::int64_t;
using Values = std::array<int,3>;
using Args = std::vector<string>;
using Lines = std::vector<DetailLine>;
void replace(string& text, std::string_view key, std::string_view value) {
    for (auto i = text.find(key); i != string::npos; i = text.find(key,i+value.size()))
        text.replace(i,key.size(),value);
}
string strip(const string& text) {
    static const std::regex tags("<[a-zA-Z/].*?>");
    return std::regex_replace(text,tags,"");
}
string tint(const string& text, const string& color) { return "<color=#"+color+">"+text+"</color>"; }
string element(int index) {
    constexpr std::array colors{"cccccc","ffe552","77ff33","61d7ff","ff4242","debba0"};
    return tint(element_name(index),colors[std::size_t(index)]);
}
void plain(Lines& out, string text = {}, string color = "ffffff") {
    out.push_back({std::move(text),std::move(color),{}});
}
void rich(Lines& out, const string& text, const string& color = "ffffff") {
    out.push_back(DetailLine::colored(text,color));
}
bool inverted(const string& name) {
    return name.find("_resisttime") != string::npos || name.find("_resistrate") != string::npos;
}
Args arguments(Values v) {
    int64_t tenths = int64_t(v[1])*10/18;
    string amount = tenths < 0 ? "-" : "";
    amount += to_string(std::abs(tenths)/10)+"."+to_string(std::abs(tenths)%10);
    return {Conversions::signed_label(v[0]),amount,to_string(v[2])};
}
std::optional<int> integer(std::string_view token) {
    auto first = token.find_first_not_of(" \t\r\n");
    if (first == token.npos) return {};
    token = token.substr(first,token.find_last_not_of(" \t\r\n")-first+1);
    if (token.starts_with('+')) {
        token.remove_prefix(1);
        if (token.starts_with('-')) return {};
    }
    int result{};
    auto end = token.data()+token.size();
    auto parsed = std::from_chars(token.data(),end,result);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return {};
    return result;
}
}
DetailLine DetailLine::colored(string text, string color) {
    replace(text,"<enter>","\n");
    replace(text,"<br>","\n");
    replace(text,"<color>","</color>");
    DetailLine result{strip(text),std::move(color),{}};
    if (text.find("<color=") != string::npos) {
        static const std::regex unsupported("<(?!/color>|color=(?:#[0-9a-fA-F]{6}(?:[0-9a-fA-F]{2})?|[a-zA-Z]+)>)[a-zA-Z/].*?>");
        result.rich = std::regex_replace(text,unsupported,"");
    }
    return result;
}
string ItemDetails::slot_name(int slot) {
    constexpr std::array labels{"Mũ","Áo","Lưng","Vũ Khí","Giày","Tay","Phù","Nhẫn","Hạng Liên","Bội","Ngựa",
                               "Mặt Nạ","Mật Tịch","Trận pháp","Ấn","Phi Phong","Quan Ấn"};
    return slot >= 0 && std::size_t(slot) < labels.size() ? labels[std::size_t(slot)] : "Chưa mở";
}
string ItemDetails::type_name(int detail) {
    auto index = equipment::slot(detail);
    return index < 0 ? "Chưa mở" : slot_name(index);
}
int ItemDetails::compare_slot(int detail) {
    auto index = equipment::slot(detail);
    return index < 0 ? 3 : index;
}
string ItemDetails::currency(int unit) {
    constexpr std::array names{"Bạc khóa","Bạc","Đồng","Đòng khóa"};
    return unit >= 0 && unit < 4 ? names[std::size_t(unit)] : "Unknow";
}
string ItemDetails::sex_name(int value) { return value == 0 ? "Nam" : value == 1 ? "Nữ" : "Không rõ"; }
string ItemDetails::lifetime(int64_t ms) {
    auto seconds = ms/1000;
    if (seconds <= 3600) return "dưới 1 giờ";
    if (seconds < 86400) return to_string(seconds/3600)+" giờ";
    return to_string(seconds/86400)+" ngày";
}
string ItemDetails::price(const BagItem& row, const DetailItem& item, const DetailOffer* offer) const {
    if (!offer) return "Giá bán: "+Tasks::money(std::max<int64_t>(0,item.price/2))+" "+currency(row.item.binding == 1 ? 0 : 1);
    if (offer->guild > 0) return "Giá mua: "+to_string(offer->guild)+" Bang cống";
    if (offer->payment > 0) {
        if (!items.contains(offer->payment)) return {};
        return "Giá mua: "+to_string(offer->price)+" "+items.at(offer->payment).spec.record.name;
    }
    auto cost = offer->currency == 2 || offer->currency == 3 ? offer->price : item.price;
    return "Giá mua: "+Tasks::money(std::max<int64_t>(0,cost))+" "+currency(offer->currency);
}
void ItemDetails::byline(ItemCard& card, const BagItem& row, const DetailOffer* offer, const DetailContext& c) const {
    if (row.params.contains(3) && !row.params.at(3).empty()) {
        card.author = row.params.at(3);
        return;
    }
    if (!offer) return;
    int id = offer->reputation, rank = offer->rank;
    if (id > 0 && rank > 0 && c.reputation.contains(id) && c.reputation.at(id).ranks.contains(rank)) {
        auto& group = c.reputation.at(id);
        card.author = "Danh vọng "+group.name+" (Cấp "+to_string(rank)+") - "+group.ranks.at(rank);
        card.unmet = !c.standing.contains(id) || c.standing.at(id) < rank;
    } else if (offer->honor > 0) {
        double amount = float(double(float(c.wealth))/10000);
        int best = -1;
        for (std::size_t i = 0; i < c.mantles.size(); ++i)
            if (c.mantles[i] <= amount && (best < 0 || c.mantles[i] > c.mantles[std::size_t(best)])) best = int(i);
        card.author = "Vinh dự tài phú cấp "+to_string(offer->honor);
        card.unmet = best+1 < offer->honor;
    }
}
void ItemDetails::requirements(const DetailItem& item, const DetailContext& c, Lines& out) const {
    plain(out,"Yêu cầu trang bị:","057aff");
    auto line = [&](string title,string value,bool met) {
        rich(out,title+": "+(met ? value : tint(value,"5d8bda")));
    };
    int school = -1, branch = -1, series = -1;
    for (auto [type,value] : item.requirements) {
        switch (type) {
            case 1: branch = value; break;
            case 5: line("Yêu cầu cấp độ",to_string(value),c.level >= value); break;
            case 6: school = value; break;
            case 7: series = value; break;
            case 8: line("Giới tính",sex_name(value),c.sex == value); break;
        }
    }
    if (!c.factions.contains(school)) return;
    auto& faction = c.factions.at(school);
    line("Yêu cầu phái",faction.name,c.faction == school);
    for (auto& route : faction.branches)
        if (route.id == branch) {
            line("Yêu cầu nhánh",route.name,c.route == branch);
            break;
        }
    if (series != -1)
        rich(out,"Yêu cầu ngũ hành: "+tint(element_name(series),faction.element == series ? element_hue(series) : "5d8bda"));
}
int ItemDetails::activation(const DetailItem& item, int series, const Equipped& view, bool rolled, int count, Lines& out) const {
    auto slots = equipment::activation(equipment::slot(item.spec.detail));
    if (!slots) return -1;
    int needed = equipment::fed_by[std::size_t(series)];
    string target = needed ? " ("+element_name(needed)+")" : "";
    int active = 0;
    string labels;
    auto add = [&](string name,bool match){
        if (!labels.empty()) labels += " - ";
        labels += tint(name+target,match ? "ffff05" : "c2c2c2");
        if (match) ++active;
    };
    for (int slot : *slots) {
        int value = view.worn.contains(slot) ? int(view.worn.at(slot)->series) : 0;
        add(slot_name(slot),equipment::fits(equipment::feeds,value,series));
    }
    auto& c = view.context;
    int own = rolled && c.factions.contains(c.faction) ? c.factions.at(c.faction).element : 0;
    add("Nhân vật",equipment::fits(equipment::feeds,own,series) || (rolled && view.unlock));
    plain(out,"Kích hoạt ngũ hành: ("+to_string(rolled ? active : 0)+"/"+to_string(count)+")","057aff");
    rich(out,labels);
    return rolled ? (view.unlock ? count : active) : 0;
}
int ItemDetails::scale_roll(const GearRule& base, const GearRule& upgraded, std::size_t field, int roll) {
    if (roll == -1 || field >= 3) return 0;
    auto span = int64_t(base.maximum[field])-base.minimum[field];
    auto percent = span ? int64_t(roll)*100/span : 0;
    auto start = int64_t(upgraded.minimum[field]);
    return int(start+(upgraded.maximum[field]-start)*std::max<int64_t>(0,percent)/100);
}
void ItemDetails::attributes(const DetailItem& item, const BagItem& row, int series, const Equipped& view, Lines& out) const {
    bool rolled = !row.bag_name.empty();
    auto& generated = view.context.generated;
    if (rolled && !generated.contains(row.item.db)) return;
    for (int group : {1,5,7}) {
        if (group == 5 && !rolled) plain(out);
        std::vector<MagicProperty> props;
        if (group == 1) {
            for (std::size_t i = 0; i < item.basic.size(); ++i)
                props.push_back({item.basic[i].name,int(i),item.basic[i].index});
        } else {
            if (item.spec.detail == 12) continue;
            props = group == 5 ? item.spec.green : item.spec.hidden;
        }
        if (props.empty()) continue;
        std::stable_sort(props.begin(),props.end(),[](auto& a,auto& b){return a.index < b.index;});
        int count = int(props.size());
        std::span<const int> offsets;
        if (rolled) {
            auto& groups = generated.at(row.item.db);
            if (!groups.contains(group)) continue;
            auto& rolls = groups.at(group);
            count = std::min(count,rolls.count);
            if (count <= 0 || rolls.offsets.size() < 3*std::size_t(count)) continue;
            offsets = rolls.offsets;
            if (group == 5) plain(out);
        }
        int active = group == 7 ? activation(item,series,view,rolled,count,out) : 0;
        if (active < 0) continue;
        for (std::size_t i = 0; i < std::size_t(count); ++i) {
            auto& prop = props[i];
            string name = prop.name;
            string bounds;
            Values values{};
            Args args;
            if (group == 1) {
                auto& base = item.basic[std::size_t(prop.level)];
                for (std::size_t k = 0; k < 3; ++k) {
                    int offset = rolled ? offsets[i*3+k] : 0;
                    if (offset != -1) values[k] = base.values[k]+offset;
                }
                args = arguments(values);
            } else {
                auto base = rating.modifier(prop);
                auto up = rating.modifier({name,int(prop.level+row.item.forge),prop.index});
                if (!up || (rolled && !base)) continue;
                if (rolled) {
                    for (std::size_t k = 0; k < 3; ++k)
                        values[k] = scale_roll(*base,*up,k,offsets[i*3+k]);
                    if (group == 7 && inverted(name)) values[0] = -values[0];
                    args = arguments(values);
                    bounds = " "+tint("("+to_string(up->minimum[0])+" - "+to_string(up->maximum[0])+")","ff4de4");
                } else {
                    args = arguments(up->minimum);
                    args[0] += " đến "+to_string(up->maximum[0]);
                }
            }
            bool available = group != 7 || active > 0;
            string label;
            if (name == "damage_series_resist") {
                constexpr std::array resist{"ngũ hành tương ứng","độc công","lôi công","hỏa công","vật công","băng công"};
                label = string("Kháng ")+resist[std::size_t(series)]+": "+args[0];
            } else label = symbols.format(name,args);
            if (label.starts_with("Symbol Not Found :")) {
                plain(out,label);
                continue;
            }
            if (!available && rolled) label = strip(label);
            rich(out,label+bounds,group == 1 ? "05ffe6" : available ? "2df600" : "c2c2c2");
            if (group == 7 && available) --active;
        }
        if (group == 5) plain(out);
    }
}
void ItemDetails::enhancement(const DetailItem& item, int forge, int series, Lines& out) const {
    if (item.spec.detail < 1 || item.spec.detail > 11 || item.enhancement.empty()) return;
    int maximum = 0;
    for (auto& step : item.enhancement) maximum = std::max(maximum,step.index);
    plain(out);
    plain(out,"Cường hóa: ("+to_string(forge)+"/"+to_string(maximum)+")","057aff");
    for (auto& step : item.enhancement) {
        if (!symbols.ids.contains(step.name)) {
            plain(out,"Symbol Not Found :"+step.name);
            continue;
        }
        auto values = step.values;
        if (inverted(step.name)) values[0] = -values[0];
        auto args = arguments(values);
        bool reached = forge >= step.index;
        if (step.name == "ignoreresist_p") args = {reached ? element(series) : element_name(series),args[0]};
        auto prefix = "(+"+to_string(step.index)+") ";
        if (step.index < 10 && maximum >= 10) prefix += "  ";
        auto text = symbols.format(step.name,args);
        rich(out,prefix+(reached ? text : strip(text)),reached ? "2df600" : "c2c2c2");
    }
}
void ItemDetails::signet(const ItemParams& params, int series, Lines& out) const {
    std::array<int,2> ranks{}, progress{}, required{};
    for (std::size_t i = 0; i < 2; ++i) {
        if (!params.contains(int(i))) break;
        std::string_view pair = params.at(int(i));
        auto split = pair.find('|');
        auto rank = integer(pair.substr(0,split));
        if (!rank) break;
        ranks[i] = *rank;
        if (split == pair.npos) break;
        pair.remove_prefix(split+1);
        auto xp = integer(pair.substr(0,pair.find('|')));
        if (!xp) break;
        progress[i] = *xp;
        if (signet_experience.contains(*rank)) required[i] = signet_experience.at(*rank);
    }
    for (std::size_t i = 0; i < 2; ++i) {
        if (i) plain(out);
        string label = i ? "Nhược hóa" : "Cường hóa";
        auto amount = "(Luyện thành: "+to_string(progress[i])+"/"+to_string(required[i])+")";
        rich(out,tint(label+" ngũ hành tương khắc:","58e600")+" "+tint(Conversions::signed_label(ranks[i]),"ffdd1f")+" "+tint(amount,"1ffff8"));
        if (!series) continue;
        int target = (i ? equipment::defeated_by : equipment::defeats)[std::size_t(series)];
        string effect = i ? "Giảm thiểu hiệu quả khắc chế của " : "Tăng cường hiệu quả khắc chế đối với ";
        rich(out,"  "+effect+tint("Môn phái hệ "+element(target),element_hue(target)));
    }
}
void ItemDetails::suite(const DetailItem& item, const DetailContext& c, Lines& out) const {
    if (item.suite <= 0 || !sets.contains(item.suite)) return;
    auto& set = sets.at(item.suite);
    std::unordered_set<int64_t> active;
    std::size_t count = 0;
    auto include = [&](int64_t slot, const BagItem& piece) {
        if (slot >= 0 && slot < 100 && items.contains(piece.item.id) && items.at(piece.item.id).suite == item.suite) {
            ++count;
            active.insert(slot);
        }
    };
    if (c.owned) for (auto& row : *c.owned) include(row.item.slot,row);
    else for (auto& [slot,row] : c.worn) include(slot,row);
    plain(out);
    plain(out,set.name+"("+to_string(count)+"/3)","6060ff");
    for (std::size_t i = 0; i < set.pieces.size(); ++i)
        if (!set.pieces[i].empty()) plain(out,set.pieces[i],active.contains(int64_t(i)) ? "fff200" : "c2c2c2");
    for (std::size_t i = 0; i < 2 && i < set.effects.size(); ++i) {
        auto& prop = set.effects[i];
        auto values = prop.values;
        if (inverted(prop.name)) values[0] = -values[0];
        string text;
        if (symbols.ids.contains(prop.name))
            text = symbols.format(prop.name,{Conversions::signed_label(values[0]),to_string(values[1]),to_string(values[2])});
        rich(out,"("+to_string(i+2)+" cái)"+text,count >= i+2 ? "2df600" : "c2c2c2");
    }
}
void ItemDetails::book(const BookProperties& stats, const BagItem& row, int tier, const DetailContext& c, Lines& out) const {
    bool rolled = !row.bag_name.empty();
    int level = 1;
    string xp = "0", limit = tier > 1 ? "240" : "200";
    std::span<const int> offsets;
    if (rolled) {
        if (!c.generated.contains(row.item.db) || !row.params.contains(0)) return;
        auto& groups = c.generated.at(row.item.db);
        if (!groups.contains(3) || !groups.at(3).count || groups.at(3).offsets.size() < 4) return;
        offsets = groups.at(3).offsets;
        level = integer(row.params.at(0)).value_or(0);
        xp = row.params.contains(1) ? row.params.at(1) : "";
        limit = row.params.contains(2) ? row.params.at(2) : "";
    }
    rich(out,"Cấp: "+tint(to_string(level),"ffda05"));
    auto progress = xp+"/"+limit;
    if (progress.find('<') != string::npos) plain(out,"Luyện: "+progress);
    else rich(out,"Luyện: "+tint(progress,"ffda05"));
    plain(out);
    plain(out,"Thuộc tính cơ bản:","057aff");
    constexpr std::array names{"Sức","Thân","Ngoại","Nội"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        auto low = stats.low[i]/100;
        string value;
        if (rolled && offsets[i] != -1)
            value = Conversions::signed_label(int64_t(low)+offsets[i]+int64_t(stats.power)*level);
        else if (!rolled && low > 0)
            value = Conversions::signed_label(low)+" đến "+to_string(stats.high[i]/100);
        if (!value.empty()) rich(out,tint(string(names[i])+":","93f500")+" "+tint(value,"ffda05"));
    }
}
void ItemDetails::special_skills(const DetailItem& item, const DetailContext& c, Lines& out) const {
    if (!spells || !skill_text) return;
    auto support = spells->support(c.learned,c.faction,c.route);
    auto add = [&](int id,int level) {
        for (auto& row : skill_text->describe(id,level,support)) rich(out,row.text,row.tint);
    };
    if (item.spec.detail == 14 && item.book) {
        for (std::size_t i = 0; i < item.book->skills.size(); ++i) {
            auto skill = spells->skill(item.book->skills[i]);
            if (!skill) continue;
            plain(out);
            rich(out,tint("Kỹ năng "+to_string(i+1)+": "+tint(skill->name,"f5e400"),"057aff"));
            plain(out);
            rich(out,skill->description,"b8f2ff");
            for (int level : {1,10}) {
                plain(out);
                plain(out,"[Cấp "+to_string(level)+"]","00f2fa");
                add(skill->id,level);
            }
            plain(out);
        }
    } else {
        plain(out,"Hiệu quả trận pháp:","ff0ad2");
        for (int level : {1,5}) {
            if (level == 1) plain(out,"Cấp 1","52f1ff");
            else {
                plain(out);
                rich(out,tint("Cấp 5","52f1ff")+" [<color=red>Cấp cao nhất</color>]");
            }
            if (spells->skill(item.nearby)) {
                plain(out,"Hiệu quả toàn bản đồ","3aff33");
                add(item.nearby,level);
            }
            if (spells->skill(item.formation)) {
                plain(out,"Hiệu quả lân cận","3aff33");
                add(item.formation,level);
            }
        }
    }
}
ItemCard ItemDetails::card(const BagItem& row, const DetailItem& item, const Equipped& view, const DetailOffer* offer) const {
    ItemCard result;
    auto& c = view.context;
    auto& out = result.lines;
    auto& spec = item.spec;
    auto forge = row.item.forge;
    auto score = spec.record.equipment ? rating.calculate(spec,forge,row.params) : std::nullopt;
    result.name = rating.label(spec,forge);
    result.quality = score ? score->name_color : spec.record.equipment ? "green" : "";
    result.color = spec.record.equipment ? Rating::score_color(score) : "ffffff";
    result.units = score ? score->units : 0;
    result.icon = spec.record.icon;
    result.price = price(row,item,offer);
    byline(result,row,offer,c);
    string lock = row.item.binding == 1 ? "Đã khóa" : "Không khóa";
    string sale = spec.bind_type < 3 ? "Có thể bán" : "Không thể bán";
    auto expiry = !row.expires.empty() && c.milliseconds ? c.milliseconds(row.expires) : 0;
    UpgradeItem upgrade;
    upgrade.record.equipment = spec.record.equipment;
    upgrade.detail = spec.detail;
    upgrade.level = spec.level;
    upgrade.make_cost = item.make_cost;
    auto stones = Crystals::refined(row,upgrade,c.now,expiry);
    if (spec.record.equipment) {
        int series = row.series > 0 && row.series <= 5 ? int(row.series) : 0;
        int detail = spec.detail;
        auto wealth = Rating::wealth_text(score ? int64_t(score->value) : 0);
        rich(out,tint("Tài phú:","05ffe6")+" "+tint(wealth,"50ff29"));
        plain(out,type_name(detail)+" - "+lock+" - "+sale+" - "+(stones ? "Có thể phân giải" : "Không thể phân giải"));
        plain(out);
        requirements(item,c,out);
        plain(out);
        auto preferred = recommended_element(detail,series);
        if (preferred) rich(out,"Dùng cho "+tint("Môn phái hệ "+element_name(preferred),element_hue(preferred)));
        auto hue = row.strong <= 30 ? "ff3029" : row.strong <= 70 ? "ffb224" : "3aff24";
        rich(out,"Độ bền: "+tint(to_string(row.strong)+"/100",hue));
        rich(out,"Cấp trang bị: "+tint(to_string(spec.level),"ffc124"));
        rich(out,"Ngũ hành trang bị: "+tint(element_name(series),element_hue(series)));
        plain(out);
        if ((detail >= 1 && detail <= 11) || detail == 17 || detail == 18) {
            attributes(item,row,series,view,out);
            suite(item,c,out);
            enhancement(item,int(forge),series,out);
        } else if (detail == 12) {
            if (!row.bag_name.empty()) attributes(item,row,series,view,out);
            plain(out,"Thuộc tính thú cưỡi:","057aff");
            for (auto& prop : item.rider) {
                auto& v = prop.values;
                auto text = symbols.format(prop.name,{to_string(v[0]),to_string(v[1]),to_string(v[2])});
                rich(out,text,symbols.ids.contains(prop.name) ? "05ffe6" : "ffffff");
            }
            plain(out);
        } else if (detail == 14 && item.book) {
            book(*item.book,row,spec.level,c,out);
            special_skills(item,c,out);
        } else if (detail == 15) special_skills(item,c,out);
        else if (detail == 16 && (row.has_params || !row.params.empty())) signet(row.params,series,out);
    } else plain(out,lock+" - "+sale);
    if (stones) {
        plain(out);
        rich(out,"Phân giải thu được <color=yellow>"+to_string(*stones)+" Ngũ Hành Hồn Thạch</color>","64ff0a");
    }
    if (!row.expires.empty() && expiry > c.now)
        rich(out,"Thời gian sử dụng còn "+tint(lifetime(expiry-c.now),"ff42e0"),"ffee2e");
    if (!item.intro.empty()) {
        auto intro = item.intro;
        replace(intro,"<color=gold>","<color=yellow>");
        rich(out,intro);
    }
    return result;
}
ItemDetails::Equipped ItemDetails::equipment_context(const DetailContext& context) const {
    Equipped view{context};
    auto scan = [&](const BagItem& row) {
        if (row.item.slot < 0 || !items.contains(row.item.id)) return;
        if (context.owned) view.worn.try_emplace(int(row.item.slot),&row);
        if (view.unlock) return;
        for (auto& prop : items.at(row.item.id).enhancement)
            if (prop.name == "active_all_ornament") view.unlock = true;
    };
    if (context.owned) for (auto& row : *context.owned) scan(row);
    else for (auto& [slot,row] : context.worn) {
        view.worn[slot] = &row;
        scan(row);
    }
    return view;
}
const BagItem* ItemDetails::comparison(const DetailItem& item, const DetailContext& context) const {
    if (!item.spec.record.equipment) return nullptr;
    auto slot = compare_slot(item.spec.detail);
    if (context.owned) {
        for (auto& row : *context.owned) if (row.item.slot == slot) return &row;
        return nullptr;
    }
    return context.worn.contains(slot) ? &context.worn.at(slot) : nullptr;
}
std::optional<ItemPair> ItemDetails::details(const BagItem& row, const DetailContext& context, const DetailOffer* offer) const {
    auto it = items.find(row.item.id);
    if (it == items.end()) return {};
    auto view = equipment_context(context);
    ItemPair result{card(row,it->second,view,offer)};
    auto equipped = comparison(it->second,context);
    if (equipped && items.contains(equipped->item.id)) {
        bool same = row.item.slot >= 0 && row.item.slot < 100 && row.item.slot == equipped->item.slot;
        if (!same || row.item.db != equipped->item.db)
            result.other = card(*equipped,items.at(equipped->item.id),view,nullptr);
    }
    return result;
}
} // namespace ktmcore::gameplay
