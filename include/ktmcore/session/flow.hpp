#pragma once
#include <cstdint>
#include <string>
#include <string_view>
namespace ktmcore::session {
using Text=std::u32string_view;
[[nodiscard]] bool space(char32_t c);
[[nodiscard]] bool accepts(Text,bool empty=false,bool numbers=true,bool spaces=true,bool marks=true);
[[nodiscard]] Text trimmed(Text);
[[nodiscard]] std::u32string standardize(Text,bool remove,bool collapse=true);
[[nodiscard]] bool number(Text);
[[nodiscard]] bool email(Text);
enum class InputIssue { none, empty, invalid, short_name, long_name, village };
[[nodiscard]] InputIssue name_issue(Text);
struct Intent {
    std::string_view op;
    Text name={};
    std::int64_t village=-1,role=0,serial=0;
    bool has_boolean_answer=false;
};
struct Flow {
    std::string phase="guest";
    std::int64_t role=0;
    bool waiting_roles=false;
    InputIssue issue=InputIssue::none;
    void observe(std::string current,std::int64_t player);
    [[nodiscard]] std::string decide(Intent intent);
};
} // namespace ktmcore::session
