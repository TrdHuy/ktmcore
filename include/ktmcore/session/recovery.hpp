#pragma once
#include <ktmcore/session/flow.hpp>
#include <array>
#include <optional>
namespace ktmcore::session {
[[nodiscard]] bool contact_email(Text);
[[nodiscard]] bool phone(Text);
[[nodiscard]] bool valid_secret(Text);
enum class Mode { idle, registration, recover, email, replace };
enum class Page { none, local, submit, email, replace, done, registration, recover };
enum class FormError { none, user, secret, mismatch, email, phone, answer, empty, rejected };
struct Form {
    Text user,email,phone,password,repeat;
};
struct Step {
    Page page=Page::none;
    FormError error=FormError::none;
};
// The host keeps the form, supplies challenge randomness and computes digests.
class Recovery {
    Mode current=Mode::idle;
    std::u32string answer;
    std::string expected;
    bool sending=false;
    [[nodiscard]] bool challenge() const;
    Step submit();
public:
    [[nodiscard]] Mode mode() const { return current; }
    [[nodiscard]] Step begin(Mode,Form);
    bool renew(Text letters,std::array<unsigned,3> marked);
    [[nodiscard]] Step local(Text input);
    [[nodiscard]] Step confirm(Text input,std::string_view digest);
    [[nodiscard]] Step complete(std::optional<int> code,std::string captcha={});
    void clear();
};
} // namespace ktmcore::session
