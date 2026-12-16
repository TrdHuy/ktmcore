#include <ktmcore/session/ingest.hpp>
#include <algorithm>
#include <string>

namespace ktmcore::session {
Ingest::Ingest(Commands commands, std::int32_t expected, std::int64_t role)
    : codes_(commands), expected_(expected) {
    if (expected == codes_.play) {
        auto value = std::to_string(role);
        role_.assign(value.begin(),value.end());
    }
}

Decision Ingest::route(const serialization::Frame& frame, Context state) {
    if (state.pending) return {Target::stop};
    const auto id = frame.command;
    const bool gameplay = state.active || (expected_ == codes_.play && reply_ && *reply_ == role_);
    if (id == codes_.switch_server)
        return {gameplay && !state.transfer && !state.failed ? Target::switch_server : Target::ignore};
    Decision decision;
    decision.acknowledge = id == codes_.heartbeat && !state.active;
    if (id == codes_.heartbeat || id == codes_.clock ||
        (state.active && id == codes_.ping && std::find(frame.body.begin(),frame.body.end(),':') == frame.body.end()))
        decision.timing = Timing::received;
    else if (state.active) decision.timing = Timing::clear;

    if (id == codes_.release) decision.target = Target::release;
    else if (id == expected_ && !reply_) {
        reply_ = frame.body;
        decision.target = Target::reply;
    } else if (id == codes_.inventory && (state.active || expected_ == codes_.sync ||
               expected_ == codes_.play || (expected_ == codes_.enter && reply_))) {
        decision.target = Target::inventory;
    } else if (gameplay) decision.target = Target::gameplay;
    return decision;
}
} // namespace ktmcore::session
