#include <ktmcore/gameplay/shells.hpp>
#include <ktmcore/gameplay/tasks.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
namespace {
bool allowed(int bet) { return bet == 2 || bet == 10 || bet == 50; }
std::string prize(std::string amount, std::string what) {
    return "[color=green]"+amount+"[/color] [color=yellow]"+what+"[/color]";
}
}
std::string Shells::item_name(const BagCatalog& items, ItemId id) {
    std::string result = "[lb]";
    if (items.contains(id))
        for (char c : items.at(id).name) {
            if (c == '[') result += "[lb]";
            else result += c;
        }
    return result+"]";
}
void Shells::record(std::string color, std::string verb, std::string value, std::string what) {
    if (history.size() == 20) history.pop_front();
    history.push_back("[color=#"+color+"]"+verb+" "+prize(value,what)+".[/color]");
}
void Shells::finish(const ShellResult& result) {
    stage = result.stage;
    ++stage_version;
    played = true;
    cleared = false;
    if (result.success && result.first) record("2aceef","Cược",std::to_string(bet),shell_name);
}
std::optional<Shells::Intent> Shells::request(int action, int amount) {
    warning.clear();
    if (!action) return Intent{0,-1};
    if (action < 1 || action > 3 || !enabled[std::size_t(action)] || left > 0) return {};
    if (action == 1) {
        if (!allowed(amount)) {
            warning = "Hãy đặt cược số vỏ sò của bạn!";
            return {};
        }
        bet = amount;
    }
    enabled.fill(false);
    return Intent{action,action == 1 ? bet : -1};
}
void Shells::receive(const ShellResult& result, const BagCatalog& items, bool already_open) {
    if (result.kind == 0 && already_open) {
        enabled = result.enabled;
        return;
    }
    left = 0;
    pending.reset();
    shell_name = item_name(items,746);
    if (result.kind == 0) {
        cleared = played = false;
        stage_labels.clear();
        ++stage_version;
        history.clear();
        storage = result.storage;
        stage = result.stage;
        pos = result.position;
        bet = allowed(result.bet) ? result.bet : 2;
    } else if (result.kind == 1) {
        if (result.success) {
            storage = result.storage;
            pos = result.position >= 0 && result.position < cells ? result.position : 0;
            if (result.count > 0) {
                pending = result;
                left = result.count;
                interval = result.ms/1000./left;
                elapsed = 0;
                enabled.fill(false);
                return;
            }
        }
        finish(result);
    } else if ((result.kind == 2 || result.kind == 3) && result.success) {
        cleared = true;
        ++stage_version;
        auto value = std::to_string(result.number);
        if (result.kind == 3) record("ff8438","Đổi được",value,shell_name);
        else if (result.type == 0) record("ff52ab","Nhận",value+" cái",item_name(items,result.item));
        else if (result.type >= 1 && result.type <= 3) {
            constexpr std::array names{"Tinh hoạt lực","Bạc","Đồng khóa"};
            record("ff52ab","Nhận",result.type == 1 ? value : Tasks::money(result.number),
                   names[std::size_t(result.type-1)]);
        }
    }
    enabled = result.enabled;
}
bool Shells::advance(double delta) {
    if (left <= 0 || !pending) return false;
    elapsed += delta;
    if (elapsed < interval) return false;
    elapsed = 0;
    pos = (pos+1)%cells;
    if (!--left) {
        finish(*pending);
        enabled = pending->enabled;
        pending.reset();
    }
    return true;
}
const ShellConfig::Cell* Shells::cell(const ShellConfig& config) const {
    for (auto& row : config.cells)
        for (auto& group : row.positions)
            if (std::find(group.begin(),group.end(),pos) != group.end()) return &row;
    return nullptr;
}
bool Shells::valid_stage(const ShellConfig& config) const {
    return stage >= 0 && stage < 6 && std::size_t(stage) < config.exchange.size() && pos >= 0 && pos < cells;
}
bool Shells::treasure(const ShellConfig& config) const {
    return std::find(config.treasure.begin(),config.treasure.end(),pos) != config.treasure.end();
}
std::string Shells::reward(const ShellConfig& config, const BagCatalog& items) const {
    if (cleared || left > 0) return {};
    bool chest = treasure(config);
    if (!valid_stage(config)) {
        if (!played) return {};
        return chest ? "Chúc mừng bạn nhận được Bảo rương!" : "Thật đáng tiếc, cần chút may mắn nữa thôi!";
    }
    if (!config.rates.contains(bet)) return {};
    auto factor = std::int64_t(config.rates.at(bet));
    std::string result = "Nhận được ";
    if (chest) return result+prize(std::to_string(factor)+" cái",item_name(items,745));
    auto row = cell(config);
    if (!row || std::size_t(stage) >= row->values.size()) return {};
    auto value = row->values[std::size_t(stage)];
    switch (row->type) {
        case 0: result += prize(std::to_string(value*factor),"Tinh hoạt lực"); break;
        case 1: case 2: result += prize(Tasks::money(value*factor),row->type == 1 ? "Bạc khóa" : "Đồng khóa"); break;
        case 3: result += prize(std::to_string(factor)+" cái",item_name(items,value)); break;
        default: return {};
    }
    auto amount = std::int64_t(config.exchange[std::size_t(stage)])*bet/100;
    return result+" hoặc đổi được "+prize(std::to_string(amount),shell_name);
}
std::vector<std::string> Shells::stages(const ShellConfig& config, const BagCatalog& items) {
    if (cleared || left > 0 || !valid_stage(config)) return {};
    if (treasure(config)) return stage_labels.empty() ? std::vector<std::string>(6) : stage_labels;
    stage_labels.clear();
    if (auto row = cell(config)) {
        for (int value : row->values) {
            if (row->type == 3) stage_labels.push_back(items.contains(value) ? items.at(value).name : "");
            else stage_labels.push_back((row->type == 0 ? std::to_string(value) : Tasks::money(value))+" "+row->name);
        }
    }
    return stage_labels;
}
} // namespace ktmcore::gameplay
