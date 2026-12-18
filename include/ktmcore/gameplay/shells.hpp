#pragma once
#include <ktmcore/gameplay/bag.hpp>
#include <deque>

namespace ktmcore::gameplay {
struct ShellResult {
    int kind{}, stage{}, position{}, bet{}, count{}, ms{}, type{};
    bool success{}, first{};
    std::int64_t storage{}, number{};
    ItemId item{};
    std::array<bool,4> enabled{};
};
struct ShellConfig {
    struct Cell {
        int type{};
        std::string name;
        std::array<std::vector<int>,3> positions;
        std::vector<int> values;
    };
    std::vector<Cell> cells;
    std::vector<int> exchange, treasure;
    std::map<int,int> rates;
};
struct Shells {
    static constexpr int cells = 22;
    std::array<bool,4> enabled{};
    std::int64_t storage{}, stage_version{};
    int stage = -1, pos = -1, bet = 2, left{};
    bool cleared{}, played{};
    double interval{}, elapsed{};
    std::optional<ShellResult> pending;
    std::deque<std::string> history;
    std::string shell_name, warning;
    std::vector<std::string> stage_labels;
    struct Intent { int action, bet; };
    static std::string item_name(const BagCatalog& items, ItemId id);
    std::optional<Intent> request(int action, int amount);
    void receive(const ShellResult& result, const BagCatalog& items, bool already_open = false);
    bool advance(double delta);
    const ShellConfig::Cell* cell(const ShellConfig& config) const;
    bool valid_stage(const ShellConfig& config) const;
    bool treasure(const ShellConfig& config) const;
    std::string reward(const ShellConfig& config, const BagCatalog& items) const;
    std::vector<std::string> stages(const ShellConfig& config, const BagCatalog& items);
private:
    void record(std::string color, std::string verb, std::string value, std::string what);
    void finish(const ShellResult& result);
};
} // namespace ktmcore::gameplay
