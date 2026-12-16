#pragma once
#include <ktmcore/session/batch.hpp>
namespace ktmcore::session {
enum class ActionResult { ignored,sent,failed };
struct PlayAction {
    enum class Kind { bonus_claim,abandon,title,swap_set,craft,portrait,specials,territories,talk,take,collect,
                      mount,challenge,second_password,save_settings,travel,distribute,pk_mode,sort_bag,fight,save_auto };
    Kind kind;
    // For abandon use db and task id. For take use db and goods id.
    // For travel use id as the goal and db as the item. For distribute use id as the route.
    std::int64_t id=0,db=0;
    std::optional<std::int64_t> profession={};
    std::string text={};
    std::u32string answer={};
    serialization::Object changes={};
    bool automatic=false,confirmed=false,from_panel=false,use_npc=false;
};
// A failed write must trigger the host's interruption path. The caller supplies
// encoded settings and a synchronous sender. Never replay an emitted frame.
[[nodiscard]] ActionResult perform(Receiver&,const serialization::Schema&,const PlayAction&,const Send&);
} // namespace ktmcore::session
