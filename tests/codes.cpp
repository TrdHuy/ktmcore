#include <ktmcore/protocol/result_codes.hpp>
#include "test_support.hpp"
#include <iostream>
#include <set>
#include <type_traits>

using namespace ktmcore::protocol;
int main(int argc, char**) {
    static_assert(!std::is_convertible_v<Login,Ticket>);
    static_assert(!std::is_convertible_v<World,Login>);
    static_assert(static_cast<int>(Ticket::expired) == static_cast<int>(Login::full));
    require(static_cast<int>(World::bag_full) == -100, "different meanings per command");
    require(static_cast<int>(World::closing) != static_cast<int>(Login::closing), "closing values");
    const auto check = [argc](const char* label, auto value, int expected) {
        require(static_cast<int>(value) == expected,label);
        if (argc > 1) std::cout << label << ' ' << static_cast<int>(value) << '\n';
    };
    check("silent",World::silent,0);
    check("ok",World::ok,1);
    check("bound",World::bound,2);
    check("bad_record",World::bad_record,-1);
    check("bad_slot",World::bad_slot,-2);
    check("bad_config",World::bad_config,-3);
    check("stale",World::stale,-4);
    check("bad_action",World::bad_action,-5);
    check("short_items",World::short_items,-6);
    check("equipped",World::equipped,-7);
    check("missing_item",World::missing_item,-8);
    check("short_coins",World::short_coins,-9);
    check("short_gems",World::short_gems,-10);
    check("failed",World::failed,-11);
    check("forbidden",World::forbidden,-12);
    check("wrong_type",World::wrong_type,-13);
    check("no_currency",World::no_currency,-14);
    check("storage_failed",World::storage_failed,-15);
    check("no_attempts",World::no_attempts,-16);
    check("short_bound_gems",World::short_bound_gems,-17);
    check("bad_arguments",World::bad_arguments,-18);
    check("level_required",World::level_required,-19);
    check("missing",World::missing,-20);
    check("map_restricted",World::map_restricted,-21);
    check("player_limit",World::player_limit,-22);
    check("short_points",World::short_points,-24);
    check("wish_text_forbidden",World::wish_text_forbidden,-25);
    check("wish_too_long",World::wish_too_long,-26);
    check("self_wish",World::self_wish,-27);
    check("wish_target_missing",World::wish_target_missing,-28);
    check("wish_target_single",World::wish_target_single,-29);
    check("wish_cooldown",World::wish_cooldown,-30);
    check("wish_settlement",World::wish_settlement,-31);
    check("bag_full",World::bag_full,-100);
    check("claimed",World::claimed,-200);
    check("silent_failure",World::silent_failure,-201);
    check("has_trophy",World::has_trophy,-300);
    check("distance",World::distance,-301);
    check("taken",World::taken,-302);
    check("gather_interrupted",World::gather_interrupted,-303);
    check("outside_guild",World::outside_guild,-1000);
    check("guild_missing",World::guild_missing,-1001);
    check("leader_only",World::leader_only,-1002);
    check("guild_ineligible",World::guild_ineligible,-1003);
    check("other_bid",World::other_bid,-1004);
    check("rank_undefined",World::rank_undefined,-1005);
    check("city_locked",World::city_locked,-1006);
    check("siege_locked",World::siege_locked,-1007);
    check("outside_window",World::outside_window,-2001);
    check("event_locked",World::event_locked,-2002);
    check("ended",World::ended,-2003);
    check("penalty",World::penalty,-2004);
    check("throttled",World::throttled,-2005);
    check("short_membership",World::short_membership,-2006);
    check("not_city_owner",World::not_city_owner,-3001);
    check("single",World::single,-3002);
    check("instance_missing",World::instance_missing,-4000);
    check("queued",World::queued,-4001);
    check("in_instance",World::in_instance,-4002);
    check("bad_mode",World::bad_mode,-4003);
    check("at_cap",World::at_cap,-4004);
    check("guild_registered",World::guild_registered,-4005);
    check("storage_timeout",World::storage_timeout,-10000);
    check("busy",World::busy,-11000);
    check("unregistered",World::unregistered,-11001);
    check("duplicate_server",World::duplicate_server,-11002);
    check("server_fault",World::server_fault,-11003);
    check("unsupported",World::unsupported,-11004);
    check("disabled",World::disabled,-11005);
    check("closing",World::closing,-11006);
    check("home",World::home,-11007);
    check("expired",Ticket::expired,-100);
    check("old_client",Ticket::old_client,-2);
    check("full",Login::full,-100);
    check("old_client",Login::old_client,-3);
    check("expired",Login::expired,-1);
    check("closing",Login::closing,-2);
    check("match_ended",Match::match_ended,-4006);
    // The table names each value once per family and agrees with the enums.
    const auto names = code_names();
    require(names.size() == 78,"table size");
    std::set<std::pair<std::string_view,std::string_view>> seen;
    for (const auto& code : names) require(seen.insert({code.family,code.name}).second,"unique name");
    require(names.front().family == "World" && names.front().name == "silent" && names.front().value == 0,"first");
    require(names.back().family == "Match" && names.back().value == -4006,"last");
}

