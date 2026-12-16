#pragma once
#include <ktmcore/gameplay/consumables.hpp>
#include <map>
#include <unordered_set>

namespace ktmcore::gameplay {
using ItemParams = std::map<int,std::string>;
struct BagItem {
    protocol::Item item{};
    bool indexed = true;
    std::int64_t strong = -1, series{};
    ItemParams params{};
    std::string started{}, expires{}, bag_name{};
    bool has_params{};
};
struct BagRecord { std::string name, icon; bool equipment{}; };
using BagCatalog = std::unordered_map<ItemId,BagRecord>;
using BagRows = std::span<const BagItem>;
using Stock = std::vector<BagItem>;
struct BagGrid {
    static Stock rows(BagRows goods, const BagCatalog& items);
    static Stock stock(BagRows goods, const BagCatalog& items);
    static const BagItem* find(BagRows stock, ItemId db);
};

struct ForgeKey {
    ItemId db{}, id{};
    std::int64_t index{}, count{}, binding{}, forge{};
    ItemParams params{};
    bool operator==(const ForgeKey&) const = default;
};
struct ForgeSelection {
    using Slots = std::map<int,ItemId>;
    int kind{};
    std::map<int,ForgeKey> keys;
    bool operator==(const ForgeSelection&) const = default;
    static ForgeKey key(const BagItem& row);
    static std::optional<ForgeSelection> snapshot(ItemId target, const Slots& slots,
                                                   BagRows stock, int kind);
};
struct ForgeEvent {
    enum Action { close, add, remove, submit, other, choose_kind } action{};
    std::int64_t owner = -1;
    ItemId id{};
    int index{};
    ForgeKey key{};
    std::optional<ForgeSelection> selection;
    bool check(std::int64_t role, BagRows goods, const BagCatalog& items, ItemId target,
               const ForgeSelection::Slots& slots, int kind) const;
};

struct SubmissionForm {
    int command{};
    bool required{};
    std::string tag, title, message, detail;
};
struct SubmissionResult {
    int command{};
    std::string warning{}, tag{};
    std::optional<BagItem> gear{};
    Stock rows{};
};
struct SubmissionCell {
    BagItem source;
    std::string name, icon;
    bool gear{}, unbound{};
    std::int64_t strong{};
};
struct SubmissionView {
    std::map<std::int64_t,SubmissionCell> placed, bag;
    std::int64_t capacity{};
    bool include_gear{};
    SubmissionForm form;
};
class Submission {
public:
    void open(SubmissionForm form, BagRows goods, const BagCatalog& records);
    void sync(BagRows goods);
    std::string put(ItemId db);
    void remove(int key);
    SubmissionResult submit() const;
    SubmissionView view(const std::unordered_set<std::string>& icons, int capacity = -1) const;

private:
    SubmissionForm form_;
    BagCatalog items_;
    bool gear_{};
    Stock stock_;
    std::map<int,BagItem> slots_;
    std::optional<BagItem> equipment_;
    bool retain(BagItem& previous);
    SubmissionCell cell(const BagItem& row, const std::unordered_set<std::string>& icons) const;
};
} // namespace ktmcore::gameplay
