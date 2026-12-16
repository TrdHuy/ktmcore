#include <ktmcore/protocol/trade.hpp>
#include "../text.hpp"

namespace ktmcore::protocol {
using std::int64_t;

namespace {
std::string packet(int64_t role, int64_t peer, int action, int64_t amount) {
    using std::to_string;
    return to_string(role) + ":" + to_string(peer) + ":" + to_string(action) + ":" + to_string(amount);
}

TradeNotice outcome(int64_t result, bool mine) {
    if (result >= 0) return TradeNotice::completed;
    if (result == -1 || (mine && result == -1001))
        return mine ? TradeNotice::other_bag_full : TradeNotice::own_bag_full;
    if (result == -11 || (mine && result == -1011))
        return mine ? TradeNotice::own_bag_full : TradeNotice::other_bag_full;
    if (result == -2) return mine ? TradeNotice::own_money_short : TradeNotice::other_money_short;
    if (result == -12 && mine) return TradeNotice::other_money_short;
    return TradeNotice::none;
}
} // namespace

void Trade::clear() {
    *this = Trade{};
    changed_ = true;
}

std::optional<std::string> Trade::invite(int64_t role, int64_t peer, bool nearby) const {
    if (partner_ >= 0 || !nearby) return {};
    return packet(role,peer,1,-1);
}

std::optional<std::string> Trade::answer(int64_t role, int64_t peer, int64_t ticket, bool accepted) {
    if (partner_ >= 0) return {};
    if (accepted) {
        ticket_ = ticket;
        pending_ = peer;
    }
    return packet(role,peer,accepted ? 3 : 2,ticket);
}

TradeEvent Trade::receive(std::string_view text, int64_t role, const std::set<int64_t>& peers) {
    auto fields = split_fields(text);
    if (fields.size() < 4) return {};
    auto result = parse_integer(fields[0]), sender = parse_integer(fields[1]);
    auto recipient = parse_integer(fields[2]), action = parse_integer(fields[3]);
    if (!result || !sender || !recipient || !action) return {};
    const bool mine = *sender == role;
    const auto peer = mine ? *recipient : *sender;
    if ((!mine && *recipient != role) || !peers.contains(peer)) return {};
    if (partner_ >= 0 && (peer != partner_ || (*action >= 1 && *action <= 3))) return {};
    if ((*action == 4 || *action == 10 || *action == 11) && partner_ != peer) return {};
    TradeEvent event{TradeNotice::none,*result,peer,*action,mine};
    switch (*action) {
    case 1:
        if (mine && *result >= 0) {
            ticket_ = *result;
            pending_ = peer;
        } else if (mine) event.notice = TradeNotice::failed;
        else if (*result >= 0) event.notice = TradeNotice::request;
        break;
    case 2:
        if (!mine) event.notice = TradeNotice::declined;
        break;
    case 3:
        if (*result < 0) event.notice = TradeNotice::failed;
        else if (*result == ticket_ && pending_ == peer) {
            partner_ = peer;
            pending_ = -1;
            changed_ = true;
        }
        break;
    case 4:
        if (!mine && *result == ticket_) {
            clear();
            event.notice = TradeNotice::canceled;
        }
        break;
    case 10: event.notice = TradeNotice::unlocked; break;
    case 11:
        clear();
        event.notice = outcome(*result,mine);
        break;
    }
    return event;
}

bool Trade::update(int64_t role, TradeSheet sheet) {
    if (partner_ <= 0 || ticket_ <= 0 || (sheet.ticket && sheet.ticket != ticket_)) return false;
    if (!((sheet.first == role && sheet.second == partner_) ||
          (sheet.first == partner_ && sheet.second == role))) return false;
    sheet_ = std::move(sheet);
    changed_ = true;
    return true;
}

const Offer& Trade::offer(int64_t role) const {
    static const Offer empty;
    if (!sheet_) return empty;
    if (sheet_->first == role) return sheet_->left;
    if (sheet_->second == role) return sheet_->right;
    return empty;
}

std::optional<TradeView> Trade::snapshot(int64_t role) {
    if (!changed_) return {};
    changed_ = false;
    const auto& mine = offer(role);
    const auto& theirs = offer(partner_);
    return TradeView{partner_ >= 0,sheet_.has_value(),sent_lock_ || mine.lock == 1,
                     !sent_done_ && mine.lock == 1 && theirs.lock == 1,ticket_,partner_,mine,theirs};
}

std::optional<std::string> Trade::change(int64_t role, TradeChange op, int64_t cash) {
    if (partner_ < 0 || ticket_ < 0 || op.ticket.value_or(ticket_) != ticket_) return {};
    const auto peer = partner_;
    auto value = ticket_;
    switch (op.action) {
    case 4: clear(); break;
    case 5: case 6:
        if (op.amount <= 0 || (op.action == 5 && op.locked)) return {};
        value = op.item;
        break;
    case 7:
        if (sent_lock_ || offer(role).lock == 1 || op.amount < 0 || op.amount > cash) return {};
        value = op.amount;
        break;
    case 9:
        if (sent_lock_ || offer(role).lock == 1 || !sheet_) return {};
        sent_lock_ = true;
        break;
    case 11:
        if (sent_done_ || offer(role).lock != 1 || offer(peer).lock != 1) return {};
        sent_done_ = true;
        break;
    default: return {};
    }
    return packet(role,peer,op.action,value);
}
} // namespace ktmcore::protocol
