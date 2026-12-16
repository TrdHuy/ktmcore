#pragma once
#include <ktmcore/protocol/welfare.hpp>
#include <ktmcore/serialization/message.hpp>
namespace ktmcore::session {
struct RewardUpdate {
    bool publish=false,refresh=false,invalid=false;
    std::optional<std::int64_t> notice={};
};
struct RewardRow {
    protocol::Prize prize;
    std::int64_t state=0,activity=0,amount=0;
    bool available=false;
};
class Rewards {
    protocol::Welfare page;
    protocol::Monthly monthly;
    std::vector<protocol::BonusRow> bonuses;
    std::vector<RewardRow> visible;
    int category=0;
    void refresh();
public:
    using Request=std::pair<int,std::string>;
    int replied=0;
    bool invalid_total=false;
    std::map<protocol::BonusKind,protocol::BonusSummary> overview;
    serialization::Object metadata;
    void clear();
    [[nodiscard]] std::optional<Request> open(int kind,std::int64_t role);
    [[nodiscard]] std::optional<Request> claim(std::int64_t role,int id,int activity=0);
    [[nodiscard]] bool can_buy() const { return category==850 && monthly.buy(); }
    [[nodiscard]] const auto& rows() const { return visible; }
    [[nodiscard]] bool rolling() const { return page.rolling().has_value(); }
    [[nodiscard]] const auto& welfare() const { return page; }
    [[nodiscard]] bool advance(std::int64_t now,double delta);
    [[nodiscard]] RewardUpdate receive(int cmd,std::span<const std::uint8_t>,const serialization::Schema&,
                                       int level,std::int64_t now);
};
} // namespace ktmcore::session
