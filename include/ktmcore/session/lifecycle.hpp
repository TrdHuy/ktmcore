#pragma once
#include <ktmcore/session/roles.hpp>
#include <ktmcore/serialization/message.hpp>

namespace ktmcore::session {
struct Ready {
    bool accepted,active,announce;
};
[[nodiscard]] Ready begin_play(std::string_view reply,int role,bool transfer,bool pending);
enum class Resume { retry,home,drop,enter };
[[nodiscard]] Resume resume_reply(std::string_view reply,bool redirected,bool already_retried);
class Lifecycle {
    std::uint64_t generation=0;
    bool selecting=false;
    void leave_roles();
    void failure();
public:
    std::string phase="guest";
    bool list_sent=false,directory=false,waiting=false,rejected=false,village_error=false;
    std::int64_t map=0,x=0,y=0;
    [[nodiscard]] std::uint64_t revision() const {return generation;}
    std::uint64_t start(bool server);
    void authenticated(std::uint64_t revision,bool accepted,bool gated,bool roster,bool directory_error);
    void back(bool exit);
    // Server list back to the login form.
    bool back_login();
    // Roster to the village list, before villages_loaded.
    bool load_villages();
    void villages_loaded(bool ok);
    int select(int index,const Roster&);
    // For a host that resolved the roster slot itself; id is 0 when nothing was chosen.
    int select(int id);
    // Creation form to the pending request, before created.
    bool create();
    int created(bool ok,const Roster&);
    // For a host that validated the reply and the new roster itself.
    bool created(bool ok);
    bool entered(const serialization::Object& role,int expected,std::string_view sync);
    // For a host that validated the entry packet itself.
    bool entered(bool ok,std::int64_t region,std::int64_t px,std::int64_t py);
    // Leaving the game, or a request that failed to send while playing.
    void leave();
    bool interrupted();
    // Scene content that failed to load while playing.
    bool resources_failed();
    void snapshot(bool connected,bool active,bool transfer,bool resumable);
    [[nodiscard]] std::int64_t pending_map() const;
    void finish_region(bool loaded,bool played,bool missing,bool map_error);
    bool take_switch(bool pending);
    bool resume(bool pending);
    // A fatal rejection shows its message and leaves through resource_error,
    // whose only action is to exit, as Unity quits after the dialog.
    void resumed(bool success,bool resumable,bool fatal=false);
};
} // namespace ktmcore::session
