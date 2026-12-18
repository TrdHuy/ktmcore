#pragma once
#include <ktmcore/state/updates.hpp>
#include <ktmcore/state/relations.hpp>
namespace ktmcore::state {
struct MoneyNotice { std::string text,chat; };
[[nodiscard]] std::string money(int64_t);
[[nodiscard]] MoneyNotice wallet(Gain,int64_t amount);
[[nodiscard]] std::string wallet_label(Gain,int64_t amount);
[[nodiscard]] int percent(int64_t current,int64_t maximum);
[[nodiscard]] std::optional<std::size_t> mantle(int64_t value,std::span<const double> levels);
[[nodiscard]] std::optional<std::size_t> office(int64_t rank,std::span<const int64_t> levels);
struct HeaderFlags { bool leader,name,hp,mp; };
struct Header {
    std::string name,title,guild;
    int hp_sample,mp_sample,hp,mp;
    Position point,bubble;
};
[[nodiscard]] Header header(const Entity&,Position point,Position focus,float zoom,HeaderFlags);
[[nodiscard]] bool show_header(bool leader,bool has_record,bool activation,bool tracking,bool sampled);
} // namespace ktmcore::state
