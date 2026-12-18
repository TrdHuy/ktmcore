#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
struct GuildRole { std::int64_t id, guild, family, rank, family_rank, cash; };
enum class GuildOp {
    open, create, members, ask, rank, kick, quit, donate, withdraw, profit, slogan,
    recruit, apply, accept_application, accept_recruit, vote, shares, offices, ballot,
    land, castle, tax, leave_members, leave_land, leave_board
};
struct GuildIntent {
    GuildOp op;
    std::int64_t id = 0;
    std::int64_t value = (op == GuildOp::vote || op == GuildOp::shares ||
                          op == GuildOp::offices || op == GuildOp::ballot) ? 1 : 0;
    bool confirmed = false;
    std::string text{};
    bool has_word = false;
};
struct GuildRequest {
    GuildOp op = GuildOp::open;
    std::optional<std::string> body;
    std::optional<serialization::Object> fields{};
};
struct InvitationData {
    GuildOp op;
    std::int64_t id, group;
    std::string sender, title;
};
struct GuildView {
    enum class Kind { close, info, members, hide_members, board, land, donated };
    Kind kind = Kind::close;
    GuildOp operation = GuildOp::open;
    serialization::Object data{};
    serialization::List rows{};
    std::int64_t page = 1, total = 1, actor = 0, rank = 0, donated = 0;
    bool update = false, edit = false;
};
class Guild {
public:
    void clear();
    [[nodiscard]] bool land_open() const { return opened_; }
    [[nodiscard]] std::optional<GuildView> snapshot();
    [[nodiscard]] GuildRequest request(GuildRole role, const GuildIntent& intent);
    void receive(GuildRole role, GuildOp op, serialization::Object data);
    [[nodiscard]] GuildRequest reply(GuildRole& role, GuildOp op, std::string_view text);
    [[nodiscard]] static std::optional<InvitationData> invitation(GuildRole role, GuildOp op, std::string_view text);
    [[nodiscard]] static GuildRequest answer(GuildRole role, const InvitationData& invite, bool accept);
private:
    serialization::Object info_, members_;
    std::optional<GuildView> pending_, board_;
    bool opened_ = false;
    std::map<std::int64_t,std::int64_t> territories_;
};
} // namespace ktmcore::protocol
