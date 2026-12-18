#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace ktmcore::protocol {
// A result only has meaning within the command family that sent it.
enum class World : std::int32_t {
    silent = 0,
    ok = 1,
    bound = 2,
    bad_record = -1,
    bad_slot = -2,
    bad_config = -3,
    stale = -4,
    bad_action = -5,
    short_items = -6,
    equipped = -7,
    missing_item = -8,
    short_coins = -9,
    short_gems = -10,
    failed = -11,
    forbidden = -12,
    wrong_type = -13,
    no_currency = -14,
    storage_failed = -15,
    no_attempts = -16,
    short_bound_gems = -17,
    bad_arguments = -18,
    level_required = -19,
    missing = -20,
    map_restricted = -21,
    player_limit = -22,
    short_points = -24,
    wish_text_forbidden = -25,
    wish_too_long = -26,
    self_wish = -27,
    wish_target_missing = -28,
    wish_target_single = -29,
    wish_cooldown = -30,
    wish_settlement = -31,
    bag_full = -100,
    claimed = -200,
    silent_failure = -201,
    has_trophy = -300,
    distance = -301,
    taken = -302,
    gather_interrupted = -303,
    outside_guild = -1000,
    guild_missing = -1001,
    leader_only = -1002,
    guild_ineligible = -1003,
    other_bid = -1004,
    rank_undefined = -1005,
    city_locked = -1006,
    siege_locked = -1007,
    outside_window = -2001,
    event_locked = -2002,
    ended = -2003,
    penalty = -2004,
    throttled = -2005,
    short_membership = -2006,
    not_city_owner = -3001,
    single = -3002,
    instance_missing = -4000,
    queued = -4001,
    in_instance = -4002,
    bad_mode = -4003,
    at_cap = -4004,
    guild_registered = -4005,
    storage_timeout = -10000,
    busy = -11000,
    unregistered = -11001,
    duplicate_server = -11002,
    server_fault = -11003,
    unsupported = -11004,
    disabled = -11005,
    closing = -11006,
    home = -11007,
};
enum class Ticket : std::int32_t {
    expired = -100,
    old_client = -2,
};
enum class Login : std::int32_t {
    full = -100,
    old_client = -3,
    expired = -1,
    closing = -2,
};
enum class Match : std::int32_t {
    match_ended = -4006,
};
// Every named result, so hosts and tools can check their copies against one source.
struct CodeName {
    std::string_view family, name;
    std::int32_t value;
};
[[nodiscard]] std::span<const CodeName> code_names();
} // namespace ktmcore::protocol
