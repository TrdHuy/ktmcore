#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
enum class MailAction { list, read, claim, erase };

struct MailSnapshot {
    std::vector<serialization::Object> letters;
    std::int64_t selected;
    bool open, detail;
};

class Mailbox {
public:
    [[nodiscard]] std::optional<std::string> request(MailAction action, std::int64_t role,
                                                     std::int64_t id = 0, bool refresh = false);
    void load(std::vector<serialization::Object> rows);
    [[nodiscard]] bool read(const serialization::Object& detail);
    [[nodiscard]] std::optional<std::int64_t> acknowledge(MailAction action, std::string_view reply);
    [[nodiscard]] std::optional<MailSnapshot> snapshot();
private:
    std::vector<std::int64_t> order_;
    std::map<std::int64_t,serialization::Object> letters_;
    std::int64_t selected_ = 0;
    bool opening_ = false, changed_ = false, open_ = false, detail_ = false;
};
} // namespace ktmcore::protocol
