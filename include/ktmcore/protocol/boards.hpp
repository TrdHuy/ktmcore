#pragma once

#include <ktmcore/serialization/message.hpp>
#include <memory>

namespace ktmcore::protocol {
enum class RoundState { none, preparing, start, end };
struct TeamStanding {
    std::int64_t id;
    serialization::Object fields;
    std::shared_ptr<serialization::Object> members;
};

class Boards {
public:
    Boards(std::map<int,int> options, std::map<int,std::string> types, int batch);
    [[nodiscard]] std::optional<int> request(int event) const;
    [[nodiscard]] std::optional<serialization::Object> decode(const serialization::Schema& schema,
        int command, std::span<const std::uint8_t> unwrapped) const;
private:
    std::map<int,int> options_;
    std::map<int,std::string> types_;
    int batch_;
};
} // namespace ktmcore::protocol
