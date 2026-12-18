#include <ktmcore/session/world.hpp>
#include <ktmcore/protocol/boards.hpp>
#include "../protocol/fields.hpp"

namespace ktmcore::session {
using namespace serialization;
using namespace protocol;
void World::activity(const Frame& frame,const Schema& schema,ActivityUpdate& out) {
    const auto& body=frame.body;
    auto cmd=frame.command;
    if (cmd==616) {
        if (auto row=decode_message(schema,"activity_icon_state_data",body))
            if (auto v=detail::field(*row,1))
                if (auto states=std::get_if<Object>(&v->data))
                    for (auto& [id,value]:*states)
                        if (auto n=std::get_if<std::int64_t>(&value.data)) icons[id]=*n;
    } else if (cmd==50071) {
        // Even a malformed bonus response ends the pending request.
        out.bonus_received=true;
        out.bonus=decode_message(schema,"bonus_download",body);
    } else if (cmd==50072 || cmd==50095 || cmd==50135) {
        std::string text(body.begin(),body.end());
        out.event=cmd==50072?shell_event(text):cmd==50095?round_event(text):prayer_event(text);
    } else if (cmd==50154) {
        auto row=decode_message(schema,"g2_c_lucky_circle",body,{3});
        auto v=row?detail::field(*row,3):nullptr;
        auto fields=v?std::get_if<List>(&v->data):nullptr;
        auto kind=fields && !fields->empty()?std::get_if<std::int64_t>(&fields->front().data):nullptr;
        switch (kind?draw_status(*kind,fields->size()):DrawStatus::missing) {
        case DrawStatus::accept: out.board=std::move(row); break;
        case DrawStatus::short_reply: out.notice=BoardNotice::short_draw; break;
        case DrawStatus::missing: out.notice=BoardNotice::missing_draw; break;
        case DrawStatus::ignore: break;
        }
    } else {
        static const Boards charts({},{{26,"standings"},{50061,"g2_c_event_notification"},{50062,"g2_c_kill_streak"},
            {50063,"g2_c_event_state"},{50064,"song_jin_battle_ranking_info"},{50081,"faction_pvp_ranking_info"},
            {50124,"guild_war_report"}},26);
        out.board=charts.decode(schema,cmd,body);
        if (!out.board) {
            if (cmd==26 || cmd==50081) out.notice=BoardNotice::no_ranking;
            if (cmd==50124) out.notice=BoardNotice::no_war_report;
        }
    }
}
} // namespace ktmcore::session
