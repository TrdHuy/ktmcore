#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ktmcore::session {
struct RoleEntry {
    int slot, id, sex, faction;
    std::string name;
    int level;
    std::int64_t deletion;
    std::array<int,5> gear;
};
struct Choice { std::string name; int level, faction, sex; bool assigned; };
class Roster {
public:
    [[nodiscard]] static Roster parse(std::string_view text);
    [[nodiscard]] const auto& rows() const { return rows_; }
    [[nodiscard]] const RoleEntry* assigned(int slot) const;
    [[nodiscard]] int selected(int slot) const;
    [[nodiscard]] std::vector<Choice> choices() const;
private:
    std::vector<RoleEntry> rows_;
};

[[nodiscard]] std::vector<int> villages(std::string_view text);
[[nodiscard]] std::string create_role(std::string_view identity, int sex, std::string_view nickname,
                                      int server, int village);
enum class NameError { none, closed, invalid, taken, throttled, duplicate, unknown };
struct CreationResult { NameError error; std::int64_t seconds = -1; };
[[nodiscard]] CreationResult creation_result(std::string_view text);

enum class GateError { none, full, list, limit, locked, temporary, wait, invalid };
struct GateResult { GateError error; std::int64_t minutes = 0; };
[[nodiscard]] GateError list_error(std::string_view reply);
[[nodiscard]] GateResult init_error(std::int64_t code, std::int64_t seconds);
// PlayZone_Network.cs answers a rejected entry while already in the game
// scene. Every dialog there quits the application, except -40 (keep waiting)
// and -60 (drop the connection and game data without a dialog).
enum class PlayError { none, missing, locked, suspended, second_password, wait, reload, invalid };
[[nodiscard]] PlayError play_error(bool decoded, std::int64_t code);
[[nodiscard]] constexpr bool fatal(PlayError e) {
    return e!=PlayError::none && e!=PlayError::wait && e!=PlayError::reload;
}

enum class GateAction { none, ping, close };
// Times are signed milliseconds, as in the client, so a start before the
// clock's zero still counts whole periods.
class RoleGate {
public:
    void start(std::int64_t now);
    void acknowledge(std::int64_t now);
    [[nodiscard]] GateAction check(std::int64_t now);
private:
    bool started_ = false;
    std::int64_t last_ = 0, received_ = 0;
};
class Release {
public:
    Release(int version, std::string_view revision);
    [[nodiscard]] std::string report(std::int64_t role) const;
    void receive(std::string_view text);
    [[nodiscard]] bool take_warning();
private:
    int version_, resources_ = 0;
    bool warning_ = false;
};
} // namespace ktmcore::session
