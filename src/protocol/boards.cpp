#include <ktmcore/protocol/boards.hpp>
#include "fields.hpp"

namespace ktmcore::protocol {
Boards::Boards(std::map<int,int> options, std::map<int,std::string> types, int batch)
    : options_(std::move(options)), types_(std::move(types)), batch_(batch) {}

std::optional<int> Boards::request(int event) const {
    auto it = options_.find(event);
    if (it == options_.end()) return {};
    return it->second;
}

std::optional<serialization::Object> Boards::decode(const serialization::Schema& schema, int command,
                                                  std::span<const std::uint8_t> unwrapped) const {
    auto it = types_.find(command);
    if (it == types_.end()) return {};
    auto data = serialization::decode_message(schema,it->second,unwrapped);
    if (!data || command != batch_) return data;
    auto value = detail::field(*data,1);
    if (!value) return {};
    auto entries = std::get_if<serialization::List>(&value->data);
    if (!entries || entries->empty()) return {};
    return data;
}
} // namespace ktmcore::protocol
