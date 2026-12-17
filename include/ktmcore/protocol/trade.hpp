#pragma once

#include <ktmcore/serialization/message.hpp>
#include <set>

namespace ktmcore::protocol {
struct Offer {
    std::int64_t silver = 0;
    serialization::List items;
    int lock = 0;
};
struct TradeSheet {
    std::int64_t ticket, first, second;
    Offer left, right;
};
struct TradeChange {
    int action;
    std::optional<std::int64_t> ticket;
    std::int64_t amount = 0, item = 0;
    bool locked = false;
};
struct TradeView {
    bool open, valid, fixed, ready;
    std::int64_t ticket, peer;
    Offer mine, theirs;
};
enum class TradeNotice { none, request, declined, failed, canceled, unlocked, completed,
                         own_bag_full, other_bag_full, own_money_short, other_money_short };
struct TradeEvent {
    TradeNotice notice = TradeNotice::none;
    std::int64_t result = 0, peer = 0, action = 0;
    bool mine = false;
};
class Trade {
public:
    void clear();
    [[nodiscard]] std::optional<std::string> invite(std::int64_t role, std::int64_t peer, bool nearby) const;
    [[nodiscard]] std::optional<std::string> answer(std::int64_t role, std::int64_t peer,
                                                    std::int64_t ticket, bool accepted);
    TradeEvent receive(std::string_view text, std::int64_t role, const std::set<std::int64_t>& peers);
    [[nodiscard]] bool update(std::int64_t role, TradeSheet sheet);
    [[nodiscard]] std::optional<TradeView> snapshot(std::int64_t role);
    [[nodiscard]] std::optional<std::string> change(std::int64_t role, TradeChange op, std::int64_t cash = 0);
    [[nodiscard]] auto partner() const { return partner_; }
    // The exchange ticket agreed or requested, or -1.
    [[nodiscard]] auto ticket() const { return ticket_; }
private:
    [[nodiscard]] const Offer& offer(std::int64_t role) const;
    std::optional<TradeSheet> sheet_;
    std::int64_t ticket_ = -1, partner_ = -1, pending_ = -1;
    bool changed_ = false, sent_lock_ = false, sent_done_ = false;
};
} // namespace ktmcore::protocol
