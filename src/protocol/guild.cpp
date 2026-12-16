#include <ktmcore/protocol/guild.hpp>
#include "fields.hpp"
#include "../text.hpp"
#include <algorithm>
#include <utility>

namespace ktmcore::protocol {
using namespace serialization;
using std::int64_t;
using std::to_string;
using Op = GuildOp;
using Kind = GuildView::Kind;

namespace {
int64_t number(const Object& row, int tag, int64_t fallback = 0) {
    auto n = detail::number(row,tag);
    return n ? *n : fallback;
}
const List& list(const Object& row, int tag) {
    static const List empty;
    auto value = detail::field(row,tag);
    if (value) if (auto data = std::get_if<List>(&value->data)) return *data;
    return empty;
}
bool contains(const List& entries, int64_t id) {
    for (const auto& value : entries)
        if (auto row = std::get_if<Object>(&value.data); row && number(*row,1)==id) return true;
    return false;
}
bool can_edit(GuildRole role) { return role.rank == 1 || role.rank == 2; }
std::string pair(int64_t first, int64_t second) { return to_string(first)+":"+to_string(second); }
} // namespace

void Guild::clear() { *this = Guild{}; }
std::optional<GuildView> Guild::snapshot() { return std::exchange(pending_,std::nullopt); }

GuildRequest Guild::request(GuildRole role, const GuildIntent& intent) {
    const auto op = intent.op;
    const auto id = intent.id, value = intent.value;
    const auto prefix = pair(role.id,role.guild);
    switch (op) {
    case Op::leave_members: members_.clear(); return request(role,{Op::open});
    case Op::leave_land: opened_ = false; territories_.clear(); return request(role,{Op::open});
    case Op::leave_board: board_.reset(); return request(role,{Op::open});
    case Op::open:
        if (role.guild > 0) return {op,prefix};
        break;
    case Op::create:
        if (role.guild <= 0 && intent.has_word && !intent.text.empty()) {
            std::string ascii;
            for (unsigned char ch : intent.text) {
                if (ch < 128) ascii += static_cast<char>(ch);
                else if (ch >= 240) ascii += "??";
                else if (ch >= 192) ascii += '?';
            }
            pending_ = GuildView{};
            return {op,std::move(ascii)};
        }
        break;
    case Op::recruit: return {op,to_string(id)};
    case Op::apply: return {op,pair(value,id)};
    case Op::members:
        if (value > 0 && (value == 1 || value <= number(members_,4))) return {op,prefix+":"+to_string(value)};
        break;
    case Op::kick:
        if (role.rank == 1 && intent.confirmed && contains(list(members_,1),id)) return {op,pair(role.guild,id)};
        break;
    case Op::ask: case Op::rank:
        if (id == role.id || !contains(list(members_,2),id)) break;
        if (op == Op::ask) return {op,to_string(id)};
        if (can_edit(role) && (value == 0 || value == 3 || value == 4 || (value == 2 && role.rank == 1)))
            return {op,pair(id,value)};
        break;
    case Op::quit: case Op::donate: case Op::withdraw: case Op::slogan: case Op::profit:
        if (role.guild <= 0 || number(info_,1) != role.guild) break;
        if (op == Op::quit && role.family_rank == 1 && intent.confirmed) return {op,to_string(role.guild)};
        if (op == Op::donate && value > 0 && value <= role.cash && intent.confirmed) return {op,prefix+":"+to_string(value)};
        if (op == Op::withdraw && number(info_,10) > 1 && value >= 1 && value <= number(info_,10))
            return {op,to_string(value)};
        if (!can_edit(role)) break;
        if (op == Op::slogan && !intent.text.empty()) return {op,{},Object{{1,Value{role.guild}},{2,Value{intent.text}}}};
        if (op == Op::profit && value >= 50 && value <= 100) return {op,pair(role.guild,value)};
        break;
    case Op::vote: case Op::shares: case Op::offices: case Op::ballot: {
        if (value <= 0 || (value > 1 && (!board_ || value > board_->total))) break;
        if (op == Op::offices) return {op,prefix};
        if (op == Op::shares) return {op,pair(role.guild,value)};
        if (op == Op::vote) return {op,prefix+":"+to_string(value)};
        if (!board_ || board_->operation != Op::vote || !contains(board_->rows,id)) break;
        const auto name = detail::field(board_->data,4);
        if (name && std::holds_alternative<std::string>(name->data) && !std::get<std::string>(name->data).empty()) break;
        return {op,prefix+":"+to_string(id)};
    }
    case Op::land: opened_ = true; return {op,to_string(role.guild)};
    case Op::castle: case Op::tax:
        if (!opened_ || !can_edit(role) || !territories_.contains(id)) break;
        if (op == Op::castle && intent.confirmed && territories_.at(id) != 1) return {op,pair(role.guild,id)};
        if (op == Op::tax && value >= 1 && value <= 5) return {op,pair(role.guild,id)+":"+to_string(value)};
        break;
    default: break;
    }
    return {};
}

void Guild::receive(GuildRole role, Op op, Object data) {
    if (data.empty()) return;
    if (op == Op::open) {
        if (!detail::number(data,1)) return;
        info_ = std::move(data);
        pending_ = GuildView{Kind::info,op,info_};
    } else if (op == Op::members) {
        for (int tag : {1,2}) if (list(data,tag).empty()) detail::write(data,tag,Value{List{}});
        members_ = std::move(data);
        pending_ = GuildView{Kind::members,op,members_};
        pending_->actor = role.id;
        pending_->rank = role.rank;
    } else if (op == Op::vote || op == Op::shares || op == Op::offices) {
        const int tag = op == Op::vote ? 5 : (op == Op::shares ? 3 : 2);
        board_ = GuildView{Kind::board,op,std::move(data)};
        board_->rows = list(board_->data,tag);
        if (op != Op::offices) {
            board_->page = number(board_->data,op == Op::vote ? 7 : 2,1);
            board_->total = number(board_->data,op == Op::vote ? 6 : 1,1);
        }
        pending_ = board_;
    } else if (op == Op::slogan && !info_.empty()) {
        auto text = detail::field(data,2);
        if (!text) return;
        detail::write(info_,11,*text);
        pending_ = GuildView{Kind::info,op,info_};
        pending_->update = true;
    } else if (op == Op::land && opened_) {
        territories_.clear();
        pending_ = GuildView{Kind::land,op};
        pending_->edit = can_edit(role);
        pending_->total = std::max<int64_t>(0,number(data,1));
        if (!pending_->total) return;
        std::map<int64_t,std::size_t> positions;
        for (const auto& entry : list(data,2)) {
            const auto row = std::get_if<Object>(&entry.data);
            if (!row) continue;
            auto id = number(*row,2);
            territories_[id] = number(*row,8);
            const auto [it,first] = positions.emplace(id,pending_->rows.size());
            if (first) pending_->rows.push_back(entry);
            else pending_->rows[it->second] = entry;
        }
    }
}

GuildRequest Guild::reply(GuildRole& role, Op op, std::string_view text) {
    if ((op == Op::castle || op == Op::tax) && opened_) return request(role,{Op::land});
    if (op == Op::ballot && board_ && board_->operation == Op::vote) return request(role,{Op::vote,0,1});
    const auto fields = split_fields(text);
    if (op == Op::create && fields.size() >= 3 && fields[0] == "0") {
        if (auto id = parse_integer(fields[1])) {
            role.guild = *id;
            role.rank = 1;
            return request(role,{Op::open});
        }
    }
    auto status = parse_integer(fields.front());
    if (!status) return {};
    if (op == Op::rank || op == Op::kick) {
        if (op == Op::rank && *status != -1) role.rank = *status;
        if (op == Op::kick && *status == 1) role.guild = role.rank = 0;
        if (!members_.empty()) {
            members_.clear();
            pending_ = GuildView{Kind::hide_members,op};
            return request(role,{Op::members,0,1});
        }
    } else if (!info_.empty()) {
        if (op == Op::donate) {
            pending_ = GuildView{Kind::donated,op};
            pending_->donated = *status;
        } else if (op == Op::profit || op == Op::withdraw) {
            detail::write(info_,op == Op::profit ? 8 : 10,Value{*status});
            pending_ = GuildView{Kind::info,op,info_};
            pending_->update = true;
        }
    }
    return {};
}

std::optional<InvitationData> Guild::invitation(GuildRole role, Op op, std::string_view text) {
    const auto fields = split_fields(text);
    if (fields.size() < 4) return {};
    const auto id = parse_integer(fields[0]), group = parse_integer(fields[2]);
    if (!id || !group) return {};
    if (!((op == Op::apply && role.guild > 0 && role.rank == 1) ||
          (op == Op::recruit && role.guild <= 0 && role.family_rank == 1))) return {};
    return InvitationData{op,*id,*group,std::string(fields[1]),std::string(fields[3])};
}

GuildRequest Guild::answer(GuildRole role, const InvitationData& invite, bool accept) {
    const auto prefix = to_string(accept)+":"+pair(invite.id,invite.group)+":";
    if (invite.op == Op::apply) return {Op::accept_application,prefix+to_string(role.guild)};
    if (invite.op == Op::recruit) return {Op::accept_recruit,prefix+pair(role.family,role.id)};
    return {};
}
} // namespace ktmcore::protocol
