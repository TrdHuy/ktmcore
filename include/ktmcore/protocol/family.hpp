#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
enum class FamilyOp { quit, kick, appoint, admit, deny };
enum class FamilyUpdate { none, kick, rank, application, notice };
struct FamilyActor { std::int64_t role, family, rank; };
struct FamilyView {
    enum class Mode { close, list, roster };
    Mode mode = Mode::close;
    serialization::Object data;
    std::vector<serialization::Object> choices, members, applicants;
    FamilyUpdate update = FamilyUpdate::none;
};
struct FamilyJoin {
    enum class Error { none, missing, already_member, full };
    std::optional<std::string> body;
    Error error = Error::none;
};
class Family {
public:
    void clear();
    void created();
    [[nodiscard]] bool listing() const { return listing_; }
    [[nodiscard]] bool opened() const { return !roster_.data.empty(); }
    void list(std::vector<serialization::Object> rows);
    void load(serialization::Object data);
    void notice(serialization::Value text);
    [[nodiscard]] bool update(FamilyUpdate action, std::string_view text);
    [[nodiscard]] std::optional<FamilyView> snapshot();
    [[nodiscard]] FamilyJoin join(std::int64_t role, std::int64_t member, std::int64_t family) const;
    [[nodiscard]] std::optional<std::string> manage(FamilyActor actor, FamilyOp action, std::int64_t id,
                                                    std::int64_t rank, bool confirmed) const;
    [[nodiscard]] std::optional<serialization::Object> edit(FamilyActor actor, std::string title, bool confirmed) const;
    [[nodiscard]] static std::optional<std::string> create(std::int64_t role, std::string_view title, bool has_word);
    [[nodiscard]] static std::optional<std::string> open(std::int64_t family);
    [[nodiscard]] static std::string list_packet(std::int64_t role);
    [[nodiscard]] static std::string destroy_packet(std::int64_t role, std::int64_t family);
private:
    std::map<std::int64_t,std::int64_t> sizes_;
    FamilyView roster_;
    bool listing_ = false;
    std::optional<FamilyView> pending_;
};
} // namespace ktmcore::protocol
