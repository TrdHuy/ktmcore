#include <ktmcore/session/flow.hpp>
#include <algorithm>

namespace ktmcore::session {
namespace {
bool ascii_space(char32_t c) { return c==32 || (c>=9 && c<=13); }
bool digit(char32_t c) { return c>=U'0' && c<=U'9'; }
bool word(char32_t c) {
    return digit(c) || c==U'_' || (c>=U'a' && c<=U'z') || (c>=U'A' && c<=U'Z');
}
bool play_action(std::string_view op) {
    constexpr std::string_view names[]={
        "book","quest_detail","abandon","submission","signet_item","enhance_item","level_up_item",
        "crystals","production","title","sort_bag","swap_set","warehouse","inspect_item","bag_action",
        "bag_modify","use_items","top_function","bonus_map","bonus_claim","pk_mode","attributes",
        "profile","portrait","fight","trade","duel","draw","shells","rounds","prayer","standings",
        "stall","tree","hotkey","shop","welfare","guild","family","mail","friends","jump","sit",
        "lock_move","mount","auto_panel","save_auto","settings","save_settings","agenda","whisper",
        "select_peer","people","team","share_location","voice_begin","voice_stop","voice_release",
        "voice_send","voice_preview","voice_download","voice_notice","chat_warning","chat_route","chat",
        "second_password","message_reply","revive","challenge","specials","territories","open_world",
        "world_travel","navigate_here","open_bag","open_admin","confirm_quit","settings_quit","answer","leave"
    };
    return std::find(std::begin(names),std::end(names),op)!=std::end(names);
}
} // namespace
bool space(char32_t c) {
    return ascii_space(c) || (c>=0x2000 && c<=0x200a) ||
           Text(U"\u0085\u00a0\u1680\u2028\u2029\u202f\u205f\u3000").find(c)!=Text::npos;
}
bool accepts(Text text,bool empty,bool numbers,bool spaces,bool marks) {
    if (text.empty()) return empty;
    for (char32_t c:text) {
        if ((c>=U'a' && c<=U'z') || (c>=U'A' && c<=U'Z') || (c>=0x1ea0 && c<=0x1ef9) ||
            Text(U"àáâăđèéêìíòóôơùúưỳýĩũÀÁÂĂĐÈÉÊÌÍÒÓÔƠÙÚƯỲÝĨŨãõÃÕ").find(c)!=Text::npos ||
            (numbers && digit(c)) || (spaces && c==32) || (marks && Text(U".,;:+-*/()").find(c)!=Text::npos))
            continue;
        return false;
    }
    return true;
}
Text trimmed(Text text) {
    while (!text.empty() && space(text.front())) text.remove_prefix(1);
    while (!text.empty() && space(text.back())) text.remove_suffix(1);
    return text;
}
std::u32string standardize(Text input,bool remove,bool collapse) {
    auto text=trimmed(input);
    std::u32string out;
    for (std::size_t i=0;i<text.size();++i) {
        if (text[i]==32) {
            if (!collapse && remove) continue;
            if (collapse && i+1<text.size() && text[i+1]==32) ++i;
        }
        out.push_back(text[i]);
    }
    return out;
}
bool number(Text text) {
    while (!text.empty() && ascii_space(text.front())) text.remove_prefix(1);
    while (!text.empty() && ascii_space(text.back())) text.remove_suffix(1);
    bool negative=text.starts_with(U'-');
    if (negative || text.starts_with(U'+')) text.remove_prefix(1);
    if (text.empty()) return false;
    std::int64_t value=0;
    for (auto c:text) {
        if (!digit(c)) return false;
        value=value*10+(c-U'0');
        if (value>std::int64_t{INT32_MAX}+negative) return false;
    }
    return true;
}
bool email(Text text) {
    for (std::size_t i=2;i+2<text.size();++i) {
        if (text[i]!=U'@' || !word(text[i-1]) || (!word(text[i-2]) && text[i-2]!=U'.') ||
            (!word(text[i+1]) && text[i+1]!=U'.')) continue;
        for (auto c:text.substr(i+2)) {
            if (word(c)) return true;
            if (c!=U'.') break;
        }
    }
    return false;
}
InputIssue name_issue(Text name) {
    if (name.empty()) return InputIssue::empty;
    if (!accepts(name,false,true,false,false)) return InputIssue::invalid;
    if (name.size()<6) return InputIssue::short_name;
    if (name.size()>12) return InputIssue::long_name;
    return InputIssue::none;
}
void Flow::observe(std::string current,std::int64_t player) {
    phase=std::move(current);
    waiting_roles=false;
    role=player;
}
std::string Flow::decide(Intent intent) {
    issue=InputIssue::none;
    auto op=intent.op;
    if (op=="reconnect" || op=="exit_game") {
        if (phase!="disconnected" && !(phase=="resource_error" && op=="exit_game")) return {};
    } else if (op=="login" || op=="access") {
        if (phase!="guest" && phase!="lost") return {};
        if (op=="login") phase="authenticating";
    } else if (op=="server" || op=="back_login") {
        if (phase!="servers") return {};
    } else if (op=="role_back" || op=="role_exit") {
        if (phase!="roster" && !(phase=="authenticating" && waiting_roles) &&
            !(op=="role_back" && (phase=="creation" || phase=="role_error"))) return {};
        phase="guest";
    } else if (op=="new_role" || op=="select") {
        if (phase!="roster") return {};
        phase=op=="new_role"?"loading_villages":"entering";
    } else if (op=="create") {
        if (phase!="creation") return {};
        issue=name_issue(intent.name);
        if (issue==InputIssue::none && intent.village==-1) issue=InputIssue::village;
        if (issue!=InputIssue::none) return "invalid";
        phase="entering";
    } else if (op=="answer_update" || op=="answer_app_update" || op=="answer_network") {
        if (!intent.has_boolean_answer) return {};
    } else if (op!="outfit" && op!="retry") {
        if (phase!="playing") return {};
        if (op=="submit_editor") {
            if (role<=0 || role!=intent.role) return {};
        } else if (op=="retry_scene_pack") {
            if (intent.serial<=0) return {};
        } else if (!play_action(op)) return {};
    }
    return std::string(op);
}
} // namespace ktmcore::session
