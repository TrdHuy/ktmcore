#pragma once

#include <ktmcore/protocol/activity.hpp>
#include <set>

namespace ktmcore::protocol {
struct WelfareRow { Prize prize; int state; };
struct Roll {
    std::int64_t start;
    int step, record;
    std::string goods;
    double elapsed = 0;
    bool published = false;
};

class Welfare {
public:
    void daily(bool online, bool open, int record, int step, std::string_view history,
               std::vector<Prize> gifts, std::int64_t now);
    void milestones(bool level, int progress, std::vector<std::uint32_t> flags, std::vector<Prize> gifts);
    [[nodiscard]] std::optional<std::string> claim(std::int64_t role, std::int64_t id) const;
    [[nodiscard]] std::optional<std::int64_t> reward(std::string_view text);
    [[nodiscard]] bool roll(std::string_view text, std::int64_t now);
    [[nodiscard]] bool advance(std::int64_t now, double delta);
    [[nodiscard]] const auto& rows() const { return rows_; }
    [[nodiscard]] bool hint() const { return !hints_.empty(); }
    [[nodiscard]] const auto& rolling() const { return rolling_; }
    [[nodiscard]] auto step() const { return step_; }
    [[nodiscard]] auto record() const { return record_; }
    [[nodiscard]] auto received_ms() const { return received_ms_; }

private:
    void refresh();
    enum class Mode { none, online, weekly, level, series } mode_ = Mode::none;
    std::vector<WelfareRow> rows_;
    std::set<std::int64_t> hints_;
    std::optional<Roll> rolling_;
    int record_ = 0, step_ = 0;
    std::int64_t received_ms_ = 0;
};

class WelfareTabs {
public:
    bool open(int kind);
    [[nodiscard]] std::optional<int> receive(int code);
    void dismiss() { dismissed_ = true; }
    [[nodiscard]] int replied() const { return replied_; }
    [[nodiscard]] int waiting() const { return waiting_; }
private:
    std::set<int> tabs_;
    bool dismissed_ = false;
    int waiting_ = 0, replied_ = 0;
};
} // namespace ktmcore::protocol
