#include <ktmcore/session/recovery.hpp>
#include <algorithm>
namespace ktmcore::session {
namespace {
bool enough(Text value) {
    std::size_t units=0;
    for (char32_t c:value) {
        units+=c>0xffff ? 2 : 1;
        if (units>=8) return true;
    }
    return false;
}
bool decimal(char32_t c) {
    // Unicode decimal digit blocks, identified by their zero.
    constexpr char32_t starts[]={
        0x30,0x660,0x6f0,0x7c0,0x966,0x9e6,0xa66,0xae6,0xb66,0xbe6,0xc66,0xce6,0xd66,
        0xde6,0xe50,0xed0,0xf20,0x1040,0x1090,0x17e0,0x1810,0x1946,0x19d0,0x1a80,0x1a90,
        0x1b50,0x1bb0,0x1c40,0x1c50,0xa620,0xa8d0,0xa900,0xa9d0,0xa9f0,0xaa50,0xabf0,
        0xff10,0x104a0,0x10d30,0x11066,0x110f0,0x11136,0x111d0,0x112f0,0x11450,0x114d0,
        0x11650,0x116c0,0x11730,0x118e0,0x11950,0x11c50,0x11d50,0x11da0,0x11f50,0x16a60,
        0x16ac0,0x16b50,0x1d7ce,0x1d7d8,0x1d7e2,0x1d7ec,0x1d7f6,0x1e140,0x1e2f0,0x1e4f0,
        0x1e950,0x1fbf0};
    auto i=std::upper_bound(std::begin(starts),std::end(starts),c);
    return i!=std::begin(starts) && c-i[-1]<10;
}
bool separator(char32_t c) { return c==U'.' || c==U'-' || space(c); }
bool digits(Text s) {
    if (s.size()==16 && s.ends_with(U'\n')) s.remove_suffix(1);
    return s.size()>=7 && s.size()<=15 &&
        std::all_of(s.begin(),s.end(),[](char32_t c){return decimal(c) || separator(c);});
}
bool area(Text s) {
    if (digits(s)) return true;
    if (s.starts_with(U'(')) s.remove_prefix(1);
    for (int count=0;count<4 && !s.empty() && decimal(s.front());++count) {
        s.remove_prefix(1);
        auto rest=s;
        if (rest.starts_with(U')')) rest.remove_prefix(1);
        if (digits(rest) || (!rest.empty() && separator(rest.front()) && digits(rest.substr(1)))) return true;
    }
    return false;
}
bool blank(Text s) {
    return std::all_of(s.begin(),s.end(),[](char32_t c){return c<=32;});
}
} // namespace
bool contact_email(Text s) {
    if (s.ends_with(U'\n')) s.remove_suffix(1);
    auto at=s.find(U'@');
    if (at==0 || at==Text::npos || s.find(U'@',at+1)!=Text::npos ||
        std::any_of(s.begin(),s.end(),space)) return false;
    auto dot=s.find(U'.',at+2);
    return dot!=Text::npos && dot+1<s.size();
}
bool phone(Text s) {
    if (s.size()>28 || blank(s)) return false;
    if (area(s)) return true;
    if (s.starts_with(U'+')) s.remove_prefix(1);
    for (int count=0;count<3 && !s.empty() && decimal(s.front());++count) {
        s.remove_prefix(1);
        if (area(s) || (!s.empty() && separator(s.front()) && area(s.substr(1)))) return true;
    }
    return false;
}
bool valid_secret(Text s) {
    return enough(s) && s.find_first_of(U"!@#$%^&*(),.?\\[]{}|<>")!=Text::npos &&
           std::any_of(s.begin(),s.end(),[](char32_t c){return c>=U'A' && c<=U'Z';});
}
bool Recovery::challenge() const {
    return !sending && (current==Mode::registration || current==Mode::recover);
}
Step Recovery::submit() {
    sending=true;
    return {Page::submit};
}
Step Recovery::begin(Mode mode,Form f) {
    if (sending || mode==Mode::idle || mode==Mode::email) return {};
    if (mode!=Mode::registration && !enough(f.user)) return {{},FormError::user};
    if (mode==Mode::replace && !valid_secret(f.password)) return {{},FormError::secret};
    if (mode!=Mode::recover && f.password!=f.repeat) return {{},FormError::mismatch};
    if (!contact_email(f.email)) return {{},FormError::email};
    if (mode==Mode::registration && !phone(f.phone)) return {{},FormError::phone};
    clear();
    current=mode;
    if (current==Mode::replace) return submit();
    return {Page::local};
}
bool Recovery::renew(Text letters,std::array<unsigned,3> marked) {
    if (!challenge() || letters.size()!=6) return false;
    std::sort(marked.begin(),marked.end());
    if (marked.back()>=6 || std::adjacent_find(marked.begin(),marked.end())!=marked.end()) return false;
    answer.clear();
    for (auto i:marked) answer.push_back(letters[i]);
    return true;
}
Step Recovery::local(Text input) {
    if (!challenge() || answer.empty()) return {};
    if (input!=answer) return {{},FormError::answer};
    return submit();
}
Step Recovery::confirm(Text input,std::string_view digest) {
    if (sending || current!=Mode::email) return {};
    if (blank(input)) return {{},FormError::empty};
    if (!expected.empty() && digest!=expected) return {{},FormError::answer};
    return submit();
}
Step Recovery::complete(std::optional<int> code,std::string captcha) {
    if (!sending) return {};
    auto previous=current;
    clear();
    bool registration=previous==Mode::registration;
    if (code!=(registration ? 0 : 200)) return {registration?Page::registration:Page::recover,FormError::rejected};
    if (previous==Mode::recover) {
        current=Mode::email;
        expected=std::move(captcha);
        return {Page::email};
    }
    return {previous==Mode::email ? Page::replace : Page::done};
}
void Recovery::clear() { *this=Recovery{}; }
} // namespace ktmcore::session
