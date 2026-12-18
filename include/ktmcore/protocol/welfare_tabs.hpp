#pragma once
#include <ktmcore/protocol/welfare.hpp>

namespace ktmcore::protocol {
struct TabUpdate { int kind; bool empty_month; };
struct WelfareFrame {
    bool dismiss = false;
    int kind = 0;
    std::vector<TabUpdate> updates;
};
enum class WelfareError { none, invalid, invalid_total };

// The owner decodes a packet into the page selected by receive(), then calls
// publish(). The frame only contains changed page keys in opening order.
class WelfareBook {
public:
    [[nodiscard]] std::optional<std::string> open(int kind, std::int64_t role);
    [[nodiscard]] Welfare* receive(int command);
    [[nodiscard]] const Welfare* page(int kind) const;
    WelfareError publish(int command, bool valid, bool invalid_total = false);
    [[nodiscard]] WelfareFrame snapshot(std::int64_t now, double delta);
    [[nodiscard]] int waiting() const { return tabs_.waiting(); }
    [[nodiscard]] int replied() const { return tabs_.replied(); }
    [[nodiscard]] Monthly& month() { return monthly_; }
    void clear();
private:
    struct Page {
        Welfare state;
        bool pending = false, empty_month = false;
    };
    WelfareTabs tabs_;
    Monthly monthly_;
    std::vector<int> order_;
    std::map<int,Page> pages_;
    WelfareError error_ = WelfareError::none;
};
} // namespace ktmcore::protocol
