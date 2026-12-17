#include <ktmcore/session/roles.hpp>
#include "../text.hpp"
#include <algorithm>
#include <utility>

namespace ktmcore::session {
using std::string_view;
using std::to_string;
namespace {
string_view trimmed(string_view text) {
    while (!text.empty() && static_cast<unsigned char>(text.front()) <= 32) text.remove_prefix(1);
    while (!text.empty() && static_cast<unsigned char>(text.back()) <= 32) text.remove_suffix(1);
    return text;
}
std::optional<int> integer(string_view text) {
    auto n = parse_integer(trimmed(text));
    if (!n || *n < INT32_MIN || *n > INT32_MAX) return {};
    return static_cast<int>(*n);
}
} // namespace

Roster Roster::parse(string_view text) {
    Roster roster;
    auto parts = split_fields(text);
    if (parts.size() < 2 || parse_integer(parts[0]).value_or(0) <= 0) return {};
    auto entries = split_fields(parts[1],'|');
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto fields = split_fields(entries[i],'$');
        if (fields.size() != 7) continue;
        const auto id = integer(fields[0]), sex = integer(fields[1]), faction = integer(fields[2]), level = integer(fields[4]);
        const auto deletion = parse_integer(trimmed(fields[5]));
        if (!id || !sex || !faction || !level || !deletion) return {};
        std::array<int,5> gear{};
        const auto values = split_fields(fields[6],'_');
        if (values.size() == gear.size()) {
            for (std::size_t j = 0; j < gear.size(); ++j) {
                auto value = integer(values[j]);
                if (!value) return {};
                gear[j] = *value;
            }
        }
        const int slot = static_cast<int>(std::min<std::size_t>(3,i));
        roster.rows_.push_back({slot,*id,*sex,*faction,std::string(fields[3]),*level,*deletion,gear});
    }
    return roster;
}

const RoleEntry* Roster::assigned(int slot) const {
    for (auto it = rows_.rbegin(); it != rows_.rend(); ++it) if (it->slot == slot) return &*it;
    return nullptr;
}

int Roster::selected(int slot) const {
    if (slot < 0 || static_cast<std::size_t>(slot) >= rows_.size()) return 0;
    auto row = assigned(slot);
    return row ? row->id : 0;
}

std::vector<Choice> Roster::choices() const {
    std::vector<Choice> result;
    for (int i = 0; i < 4 && static_cast<std::size_t>(i) < rows_.size(); ++i) {
        auto row = assigned(i);
        result.push_back({row ? row->name : "",row ? row->level : 0,row ? row->faction : 0,rows_[i].sex,row != nullptr});
    }
    return result;
}

std::vector<int> villages(string_view text) {
    std::vector<int> ids;
    for (auto field : split_fields(text)) {
        auto id = integer(field);
        if (!id) return {};
        ids.push_back(*id);
    }
    return ids;
}

std::string create_role(string_view identity, int sex, string_view nickname, int server, int village) {
    return std::string(identity)+":"+to_string(sex)+":0:"+std::string(trimmed(nickname))+"$:"+
           to_string(server)+":"+to_string(village);
}

CreationResult creation_result(string_view text) {
    auto parts = split_fields(text);
    auto status = parse_integer(parts[0]);
    if (!status) return {NameError::unknown};
    switch (*status) {
    case -2: return {NameError::closed};
    case -3: return {NameError::invalid};
    case -4: return {NameError::taken};
    case -5: return {NameError::unknown};
    case -7: {
        auto time = parts.size() > 1 ? parse_integer(trimmed(parts[1])).value_or(0) : 0;
        return {NameError::throttled,time > 0 ? time/1000 : -1};
    }
    default: return {*status > 0 ? NameError::none : NameError::duplicate};
    }
}

GateError list_error(string_view reply) {
    const auto code = reply.substr(0,reply.find(':'));
    if (code.empty() || code == "-1") return GateError::none;
    return code == "-2" ? GateError::full : GateError::list;
}

GateResult init_error(std::int64_t code, std::int64_t seconds) {
    switch (code) {
    case -1: return {GateError::limit};
    case -2: return {GateError::full};
    case -10: return {GateError::locked};
    case -20: case -50: case -80: return {GateError::temporary,seconds/60};
    case -30: case -60: return {GateError::none};
    case -40: return {GateError::wait};
    default: return {GateError::invalid};
    }
}

PlayError play_error(bool decoded, std::int64_t code) {
    if (!decoded) return PlayError::missing;
    if (code >= 0) return PlayError::none;
    switch (code) {
    case -10: return PlayError::locked;
    case -70: return PlayError::suspended;
    case -30: return PlayError::second_password;
    case -40: return PlayError::wait;
    case -60: return PlayError::reload;
    default: return PlayError::invalid;
    }
}

void RoleGate::start(std::int64_t now) { started_ = true; last_ = received_ = now; }
void RoleGate::acknowledge(std::int64_t now) { if (started_) received_ = now; }

GateAction RoleGate::check(std::int64_t now) {
    if (!started_ || now-last_ < 120000) return GateAction::none;
    last_ = now;
    return now-received_ >= 121000 ? GateAction::close : GateAction::ping;
}

Release::Release(int version, string_view revision) : version_(version) {
    if (revision.starts_with('v')) revision.remove_prefix(1);
    auto n = parse_integer(revision);
    if (revision.size() <= 10 && n && *n >= 0 && *n <= INT32_MAX) resources_ = static_cast<int>(*n);
}

std::string Release::report(std::int64_t role) const {
    return to_string(role)+":-1:"+to_string(version_)+":"+to_string(resources_);
}

void Release::receive(string_view text) {
    auto fields = split_fields(text);
    if (fields.size() == 3 && parse_integer(fields.front()) == 1) warning_ = true;
}

bool Release::take_warning() { return std::exchange(warning_,false); }
} // namespace ktmcore::session
