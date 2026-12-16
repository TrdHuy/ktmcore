#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
using Event = std::map<std::string, serialization::Value>;

[[nodiscard]] Event round_event(std::string_view body);
[[nodiscard]] Event prayer_event(std::string_view body);
[[nodiscard]] Event shell_event(std::string_view body);

struct Step { std::int32_t id, threshold; };
struct RewardState { bool available; int state; };
struct WeeklyReward { bool available; std::optional<std::size_t> index; };
struct OnlineReward {
    std::int64_t seconds;
    bool available;
    std::int32_t current, next;
};
struct Receipt { bool valid; std::int32_t id, amount; };

bool flagged(std::span<const std::uint32_t> words, std::int64_t bit);
std::int64_t reward_bit(std::int32_t index, bool by_level, bool badge);
RewardState reward_state(std::span<const Step> steps, int progress,
                         std::span<const std::uint32_t> flags, int id, bool by_level);
OnlineReward online_reward(std::span<const Step> steps, int seconds, int claimed,
                           std::int64_t received, std::int64_t now);
WeeklyReward weekly_reward(std::span<const Step> steps, int days, int claimed);
std::optional<int> day_state(std::string_view days, int current, int day);
std::string update_day(std::string_view days, int day, int value);
std::int32_t quote_price(std::int32_t listed, std::int32_t custom, int currency, int discount);
bool hint(std::string_view text);
Receipt received(std::string_view text, int index);
std::vector<std::pair<std::int32_t,std::int32_t>> items(std::string_view text);

class Monthly {
public:
    void load(bool owned, int current, std::string days, std::vector<int> gifts);
    [[nodiscard]] bool buy() const { return !gifts_.empty() && !owned_; }
    [[nodiscard]] int selected() const { return selected_; }
    [[nodiscard]] const std::string& days() const { return days_; }
    [[nodiscard]] int state(int day) const;
    [[nodiscard]] int status(int day) const;
    [[nodiscard]] std::optional<std::string> claim(std::int64_t role, int day);
    [[nodiscard]] std::optional<std::int64_t> reply(std::string_view text);
private:
    bool owned_ = false;
    int current_ = 0, selected_ = -1;
    std::string days_;
    std::vector<int> gifts_;
};

enum class EventKind { shells, rounds, prayer, draw };
enum class DrawStatus { accept, ignore, short_reply, missing };
[[nodiscard]] DrawStatus draw_status(std::int64_t kind, std::size_t count);
[[nodiscard]] std::optional<std::string> event_request(EventKind kind, std::int64_t action,
                                                      std::int64_t argument);

enum class BonusKind : std::int64_t { first = 1, daily = 27, total = 38, spending = 39 };
struct Prize {
    std::int64_t id, threshold;
    std::string goods;
};
struct BonusRow {
    BonusKind activity;
    Prize prize;
    std::int64_t state, amount;
};
struct BonusSummary {
    bool hint;
    std::int64_t amount;
};
struct BonusPage {
    bool invalid_total = false;
    std::optional<BonusSummary> summary;
    std::vector<BonusRow> rows;
};
struct BonusUpdate {
    bool changed = false;
    std::optional<BonusKind> activity;
    std::optional<std::int64_t> error;
};
[[nodiscard]] BonusPage bonus_page(BonusKind kind, std::string_view state, std::span<const Prize> gifts,
                                   std::int64_t display_fallback = 0);
[[nodiscard]] BonusUpdate bonus_update(std::string_view text, std::span<BonusRow> rows);
} // namespace ktmcore::protocol
