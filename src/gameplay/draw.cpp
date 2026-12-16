#include <ktmcore/gameplay/draw.hpp>
#include <algorithm>
#include <cmath>

namespace ktmcore::gameplay {
Blessing Blessing::describe(std::string_view key, std::span<const Record> prayers,
                            const std::map<ItemId,std::string>& skills, const Calendar::Catalog& items,
                            const std::string& fallback) {
    constexpr std::array names{"Kim","Mộc","Thủy","Hỏa","Thổ"};
    constexpr std::array colors{"ffea29","5eff29","29b4ff","ff2929","d3d1cf"};
    Blessing result;
    if (key.empty()) result.history = "Chưa Chúc phúc";
    auto rest = key;
    while (!rest.empty()) {
        auto split = rest.find('_');
        auto id = rest.substr(0,split);
        if (id.size() == 1 && id[0] >= '1' && id[0] <= '5') {
            auto i = std::size_t(id[0]-'1');
            if (!result.history.empty()) result.history += " - ";
            result.history += std::string("<color=#")+colors[i]+">"+names[i]+"</color>";
        }
        if (split == rest.npos) break;
        rest.remove_prefix(split+1);
    }
    for (auto it = prayers.rbegin(); it != prayers.rend(); ++it) {
        if (it->result != key) continue;
        result.word = it->word;
        result.thing = it->thing;
        for (auto effect : it->buffs) {
            if (!skills.contains(effect.id)) continue;
            if (!result.buffs.empty()) result.buffs += '\n';
            result.buffs += skills.at(effect.id)+" (Cấp "+std::to_string(effect.amount)+")";
        }
        for (auto award : it->items) {
            if (!items.contains(award.id)) continue;
            auto& info = items.at(award.id);
            BagItem row;
            row.item.id = award.id;
            row.item.count = award.amount;
            row.item.binding = 1;
            row.strong = 100;
            row.series = info.series;
            result.awards.push_back({row,info.record.name,info.record.icon.empty() ? fallback : info.record.icon});
        }
        break;
    }
    return result;
}
int Prayer::position(int angle) {
    int degree = std::abs(angle%360);
    return degree == 0 || degree > 288 ? 1 : 5-(degree-1)/72;
}
int Prayer::destination(int slot, int offset) {
    return (slot >= 1 && slot <= 4 ? slot-1 : 4)*72+offset;
}
void Prayer::apply(int action, std::string_view key, int stop, int rounds, int offset) {
    rolling = false;
    selected = -1;
    if (action != 1) {
        target = 0;
        if (!key.empty() && std::count(key.begin(),key.end(),'_') < 4) {
            auto id = key.substr(key.rfind('_')+1);
            selected = 0;
            for (char c : id)
                if (c >= '0' && c <= '9') selected = int(std::uint32_t(selected)*10U+unsigned(c-'0'));
            target = destination(selected,offset);
        }
        return;
    }
    start = target;
    target = destination(stop,offset);
    total = std::int64_t(rounds)*360+target-start;
    life = walked = speed = 0;
    snap = false;
    rolling = true;
}
void Prayer::step(double delta) {
    if (!rolling) return;
    if (snap) {
        walked = double(total);
        rolling = false;
        return;
    }
    life += delta;
    bool rising = walked <= std::floor(double(total)/2);
    speed += life*(rising ? .01 : -.01);
    walked += speed*life;
    if (!rising) {
        walked = std::min(walked,double(total));
        if (speed <= 0) {
            rolling = snap = walked < double(total);
            return;
        }
    }
    double angle = std::fmod(-start-walked,360.);
    selected = position(int(angle < 0 ? angle+360 : angle));
}
double Prayer::angle() const { return rolling ? start+walked : target; }

DrawCell PrizeDraw::named(const DrawPrize& data, const Calendar::Catalog& items) {
    DrawCell cell;
    cell.quantity = data.quantity;
    cell.effect = data.effect;
    if (items.contains(data.id)) {
        auto& info = items.at(data.id);
        cell.name = info.record.name;
        BagItem row;
        row.item = {-1,data.id,-1,0,0,1,0,-1};
        row.strong = 100;
        row.series = info.series;
        cell.source = row;
    }
    return cell;
}
bool PrizeDraw::receive(std::span<const DrawPrize> data, int pos, std::span<const int> fields,
                        const Calendar::Catalog& items, int rounds) {
    warning.clear();
    if (fields.empty() || (fields[0] != 0 && rows.empty())) return false;
    bool valid = pos >= 0 && pos < size;
    switch (fields[0]) {
        case 0:
            if (data.size() != size) {
                warning = "Thông tin vòng quay bị lỗi!";
                return false;
            }
            rows.clear();
            history.clear();
            for (auto& row : data) rows.push_back(named(row,items));
            stop = pos;
            remaining = 0;
            index = valid ? pos : -1;
            claim = valid && rows[std::size_t(index)].source.has_value();
            begin = !claim;
            choices = true;
            break;
        case 1:
            if (fields.size() < 2 || !valid || fields[1] < 0) return false;
            begin = claim = false;
            stop = pos;
            remaining = size*std::int64_t(rounds)+pos;
            pause = double(fields[1])/double(remaining);
            elapsed = 0;
            index = 0;
            break;
        case 2:
            if (valid && rows[std::size_t(pos)].quantity > 0 && rows[std::size_t(pos)].source)
                history.push_back(rows[std::size_t(pos)]);
            stop = -1;
            begin = choices = true;
            claim = false;
            break;
        case 3:
            if (fields.size() < 3) return false;
            choices = begin = fields[1] == 1;
            claim = fields[2] == 1;
            break;
        default: return false;
    }
    return true;
}
std::optional<PrizeDraw::Intent> PrizeDraw::request(int action, int method) {
    warning.clear();
    bool pending = stop >= 0 && stop < size;
    if (rows.empty()) warning = "Thông tin vòng quay bị lỗi!";
    else if (action == 1 && begin && pending) warning = "Hãy nhận vật phẩm trước rồi mới tiến hành quay tiếp!";
    else if (action == 2 && claim && !pending) warning = "Không có vật phẩm nào chưa nhận!";
    if (!warning.empty()) return {};
    if (action == 1 && begin && !pending && method >= 1 && method <= 3) begin = false;
    else if (action == 2 && claim && pending) claim = false;
    else return {};
    choices = false;
    return Intent{action,method};
}
bool PrizeDraw::step(double delta) {
    if (!running()) return false;
    elapsed += delta;
    if (elapsed < pause) return false;
    elapsed = 0;
    --remaining;
    index = (index+1)%size;
    if (!remaining) {
        index = stop;
        claim = true;
        begin = false;
    }
    return true;
}
} // namespace ktmcore::gameplay
