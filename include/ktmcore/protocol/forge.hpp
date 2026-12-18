#pragma once

#include <ktmcore/serialization/message.hpp>

namespace ktmcore::protocol {
enum class ForgeOp { enhance, compose, split, signet, refine, clear };
struct ForgeOrder {
    std::int64_t item, currency, kind, recipe, product;
    std::vector<std::int64_t> stones;
};
struct ForgeResult {
    bool clear, close, effect, refresh, remove_source;
};
struct ForgeNotice {
    bool positive;
    std::int64_t db, forge, binding;
};
[[nodiscard]] serialization::Object forge_fields(ForgeOp op, const ForgeOrder& order);
[[nodiscard]] std::optional<ForgeResult> forge_result(ForgeOp op, std::string_view text);
[[nodiscard]] std::optional<ForgeNotice> forge_notice(std::string_view text, std::int64_t role);

struct Profession {
    std::int64_t id, level, experience;
};
struct CraftResult {
    bool accepted;
    std::optional<Profession> progress;
};
class CraftFeedback {
public:
    void sent(std::int64_t recipe, std::int64_t profession);
    void clear();
    [[nodiscard]] CraftResult finish(std::string_view text);
    // The recipe awaiting its result, or -1.
    [[nodiscard]] std::int64_t recipe() const { return recipe_; }
private:
    std::int64_t recipe_ = -1;
    std::int64_t profession_ = -1;
};
} // namespace ktmcore::protocol
