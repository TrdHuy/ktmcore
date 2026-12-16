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
    void villages_loaded(bool ok);
    int select(int index,const Roster&);
    int created(bool ok,const Roster&);
    bool entered(const serialization::Object& role,int expected,std::string_view sync);
    void snapshot(bool connected,bool active,bool transfer,bool resumable);
    [[nodiscard]] std::int64_t pending_map() const;
    void finish_region(bool loaded,bool played,bool missing,bool map_error);
    bool take_switch(bool pending);
    bool resume(bool pending);
    void resumed(bool success,bool resumable);
};
} // namespace ktmcore::session
