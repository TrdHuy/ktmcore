#include <ktmcore/protocol/forge.hpp>
#include "../text.hpp"
#include <array>

namespace ktmcore::protocol {
using serialization::Value;

serialization::Object forge_fields(ForgeOp op, const ForgeOrder& order) {
    serialization::List stones;
    for (auto id : order.stones) stones.push_back(Value{id});
    const Value item{order.item}, currency{order.currency}, list{std::move(stones)};
    switch (op) {
    case ForgeOp::enhance: return {{1,item},{2,list},{3,currency}};
    case ForgeOp::compose: return {{1,list},{2,currency}};
    case ForgeOp::split: return {{1,item},{2,currency}};
    case ForgeOp::signet: return {{1,item},{2,list},{3,Value{order.kind}}};
    case ForgeOp::refine: return {{1,item},{2,Value{order.recipe}},{3,list},{4,Value{order.product}}};
    case ForgeOp::clear: return {};
    }
    return {};
}

std::optional<ForgeResult> forge_result(ForgeOp op, std::string_view text) {
    if (op == ForgeOp::refine) return ForgeResult{false,true,false,false,false};
    if (op == ForgeOp::clear) return ForgeResult{true,false,false,false,false};
    auto field = text.substr(0,text.find(':'));
    while (!field.empty() && static_cast<unsigned char>(field.front()) <= 32) field.remove_prefix(1);
    while (!field.empty() && static_cast<unsigned char>(field.back()) <= 32) field.remove_suffix(1);
    const auto code = parse_integer(field);
    if (!code || *code < INT32_MIN || *code > INT32_MAX) return {};
    if (*code != 1 && (op != ForgeOp::enhance || *code == -1)) return {};
    const bool effect = *code == 1 && (op == ForgeOp::enhance || op == ForgeOp::signet);
    return ForgeResult{true,false,effect,effect || op == ForgeOp::split,op == ForgeOp::split};
}

std::optional<ForgeNotice> forge_notice(std::string_view text, std::int64_t role) {
    auto parts = split_fields(text);
    std::array<std::int64_t,5> values;
    if (parts.size() != values.size()) return {};
    for (std::size_t i = 0; i < values.size(); ++i) {
        const auto value = parse_integer(parts[i]);
        if (!value) return {};
        values[i] = *value;
    }
    if (values[1] != role) return {};
    return ForgeNotice{values[0] > 0,values[2],values[3],values[4]};
}

void CraftFeedback::sent(std::int64_t recipe, std::int64_t profession) {
    recipe_ = recipe;
    profession_ = profession;
}

void CraftFeedback::clear() { sent(-1,-1); }

CraftResult CraftFeedback::finish(std::string_view text) {
    const auto parts = split_fields(text);
    if (parts.front() == "-1") {
        clear();
        return {true,{}};
    }
    std::array<std::int64_t,3> values;
    if (parts.size() < values.size()) return {};
    for (std::size_t i = 0; i < values.size(); ++i) {
        auto value = parse_integer(parts[i]);
        if (!value || *value < INT32_MIN || *value > INT32_MAX) return {};
        values[i] = *value;
    }
    if (recipe_ > 0 && values[0] == recipe_ && profession_ > 0) values[0] = profession_;
    clear();
    return {true,Profession{values[0],values[1],values[2]}};
}
} // namespace ktmcore::protocol
