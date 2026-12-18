#include <ktmcore/protocol/welfare_tabs.hpp>

namespace ktmcore::protocol {
namespace {
bool supported(int kind) {
    switch (kind) {
    case 637: case 541: case 543: case 553: case 634: case 850: return true;
    default: return false;
    }
}
} // namespace

void WelfareBook::clear() { *this = WelfareBook{}; }

std::optional<std::string> WelfareBook::open(int kind, std::int64_t role) {
    if (!supported(kind) || !tabs_.open(kind)) return {};
    pages_.try_emplace(kind);
    order_.push_back(kind);
    return std::to_string(role);
}

const Welfare* WelfareBook::page(int kind) const {
    const auto it = pages_.find(kind);
    return it == pages_.end() ? nullptr : &it->second.state;
}

Welfare* WelfareBook::receive(int command) {
    auto category = tabs_.receive(command);
    if (!category) return nullptr;
    auto& current = pages_.at(*category);
    if (*category == command) current.pending = current.empty_month = false;
    return &current.state;
}

WelfareError WelfareBook::publish(int command, bool valid, bool invalid_total) {
    if (command <= 0 || error_ != WelfareError::none) return error_;
    const auto kind = supported(command) ? command : command - 1;
    auto it = pages_.find(kind);
    if (it == pages_.end()) return WelfareError::none;
    auto& current = it->second;
    if (command != kind) {
        if (valid) current.pending = true;
        else if (kind == 850) current.pending = false;
        return WelfareError::none;
    }
    if (!valid && kind == 850) {
        monthly_ = Monthly{};
        current.empty_month = current.pending = true;
    } else if (!valid || invalid_total) {
        error_ = !valid ? WelfareError::invalid : WelfareError::invalid_total;
        tabs_.dismiss();
    } else current.pending = true;
    return error_;
}

WelfareFrame WelfareBook::snapshot(std::int64_t now, double delta) {
    WelfareFrame frame;
    if (error_ != WelfareError::none) {
        clear();
        frame.dismiss = true;
        return frame;
    }
    for (const auto kind : order_) {
        auto& current = pages_.at(kind);
        if (!current.state.advance(now,delta) && !current.pending) continue;
        frame.kind = kind;
        frame.updates.push_back({kind,current.empty_month});
        current.empty_month = current.pending = false;
    }
    return frame;
}
} // namespace ktmcore::protocol
