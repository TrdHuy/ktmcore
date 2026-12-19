#pragma once
#include <ktmcore/session/combat_frames.hpp>
#include <ktmcore/session/transition.hpp>
#include <ktmcore/session/rewards.hpp>
#include <ktmcore/protocol/social.hpp>
#include <ktmcore/protocol/forge.hpp>
#include <ktmcore/protocol/inventory.hpp>
#include <ktmcore/protocol/dialog.hpp>
#include <ktmcore/protocol/activity.hpp>
#include <ktmcore/protocol/family.hpp>
#include <ktmcore/protocol/guild.hpp>
#include <ktmcore/protocol/commerce.hpp>
#include <ktmcore/protocol/team.hpp>
#include <ktmcore/protocol/mail.hpp>
#include <ktmcore/state/abilities.hpp>
#include <ktmcore/state/goods.hpp>
#include <ktmcore/state/scene.hpp>
#include <ktmcore/serialization/framing.hpp>

namespace ktmcore::session {
// Install the anonymous repeated-row wrappers alongside the host catalog.
void install_world_layouts(serialization::Schema&);
struct SceneUpdate {
    struct Revival { std::int64_t id,x,y,direction; bool monster; };
    std::optional<Revival> revived;
    std::optional<serialization::Object> data;
};
struct WindowEvent {
    enum class Action { open, close, submit, create_family, create_guild, list_family };
    Action action=Action::open;
    std::string name;
    serialization::Object data;
    std::optional<serialization::Frame> request;
};
struct ProfileUpdate {
    std::optional<serialization::Object> row;
    std::optional<std::string> tip;
    std::optional<bool> allocated;
    bool unavailable=false,pin=false;
};
enum class BoardNotice { none, missing_draw, short_draw, no_ranking, no_war_report };
struct ActivityUpdate {
    protocol::Event event;
    std::optional<serialization::Object> board,bonus;
    BoardNotice notice=BoardNotice::none;
    bool bonus_received=false;
};
// Per-packet effects. A consumed but malformed packet must not
// trigger a second, host-side execution of the same handler.
struct WorldEvent {
    bool server_test=false;
    bool handled=true,level_changed=false,close_revival=false;
    state::Changes changes;
    RewardUpdate reward;
    ActivityUpdate activity;
    ProfileUpdate profile;
    std::optional<WindowEvent> window;
    std::optional<protocol::Appearance> equip;
    std::optional<state::Appearance> appearance;
    CombatUpdate combat;
    SceneUpdate scene;
    using Task=std::variant<serialization::Object,std::vector<std::int32_t>>;
    std::optional<Task> task;
    std::optional<serialization::Object> dialog_row;
    std::optional<protocol::ForgeResult> forge;
    bool production=false;
    protocol::TradeEvent trade;
    protocol::StallReply stall;
    bool top_up=false;
    struct ShopPurchase { std::int64_t status,remaining,offer; };
    std::optional<ShopPurchase> shop_purchase;
    protocol::GuildRequest query;
    std::optional<protocol::InvitationData> invitation;
    bool unavailable=false;
    protocol::ContactMessage contact;
    std::optional<protocol::DuelNotice> duel;
    std::optional<std::int64_t> mail_error;
    bool invited=false;
    state::GoodsEvent goods;
    state::Refresh refresh=state::Refresh::none;
    std::optional<std::pair<std::int64_t,std::int64_t>> peer_health;
    std::optional<state::Relocation> relocation;
    std::optional<state::Steering> arrival;
    std::optional<std::int64_t> left,gear;
    struct Motion {
        state::Entity data;
        bool monster,leader,path,speed,stop;
    };
    std::optional<Motion> motion;
    std::optional<state::Posture> posture;
    std::optional<state::BuffEvent> buff;
    std::optional<std::int64_t> balance;
    std::optional<serialization::Object> forced;
    std::optional<MapReply> map_reply;
    std::vector<state::Mark> marks;
};
class World {
public:
    state::Character character;
    state::RoleQueue player_stage,bot_stage;
    state::Population population;
    state::Hotkeys hotkeys;
    state::Goods goods;
    protocol::Trade trade;
    protocol::Stalls stalls;
    protocol::Shop shop;
    Rewards rewards;
    std::vector<int> territory_replies;
    protocol::Dialog dialog;
    [[nodiscard]] std::optional<serialization::Frame> dialog_reply(const serialization::Schema&,
        const protocol::DialogIdentity&,std::optional<std::int64_t> choice,std::int64_t index) const;
    std::map<std::int32_t,std::int64_t> icons;
    protocol::CraftFeedback craft;
    protocol::Family family;
    protocol::Guild guild;
    protocol::Team team;
    protocol::Contacts contacts;
    protocol::Mailbox mail;
    protocol::Duel duel;
    MapTransition transition;
    std::set<std::int64_t> titles,items;
    void entering();
    void bind(serialization::Object);
    // Input is already accepted by Ingest. The host unwraps compressed messages
    // only for commands that permit compression, and forwards other bodies as-is.
    [[nodiscard]] WorldEvent receive(const serialization::Frame&,const serialization::Schema&,bool active,
                                     std::int64_t now_ms=0);
private:
    void activity(const serialization::Frame&,const serialization::Schema&,ActivityUpdate&);
    void profile(const serialization::Frame&,const serialization::Schema&,ProfileUpdate&);
    void quest(const serialization::Frame&,const serialization::Schema&,WorldEvent&);
    void scene(const serialization::Frame&,const serialization::Schema&,WorldEvent&);
    void combat(const serialization::Frame&,const serialization::Schema&,std::int64_t now,CombatUpdate&);
    void windows(const serialization::Frame&,const serialization::Schema&,WorldEvent&);
    void groups(const serialization::Frame&,const serialization::Schema&,WorldEvent&);
    void market(const serialization::Frame&,const serialization::Schema&,WorldEvent&);
    void social(const serialization::Frame&,const serialization::Schema&,bool active,WorldEvent&);
    void remote(const serialization::Frame&,const serialization::Schema&,std::int64_t now_ms,WorldEvent&);
};
} // namespace ktmcore::session
