#include <ktmcore/network/requests.hpp>

namespace ktmcore::network {
bool RequestQueue::enqueue(std::string path, Mode mode, RequestId listener, double timeout, bool has_body) {
    if (path.empty()) return false;
    if (timeout <= 0 || mode == Mode::binary || mode == Mode::get_data) timeout = 30;
    pending_.push_back({std::move(path), mode, listener, timeout, has_body});
    return true;
}

std::vector<Request> RequestQueue::dispatch(double now) {
    std::vector<Request> result;
    for (const auto& item : pending_) {
        auto [it, first] = paths_.emplace(item.path, serial_ + 1);
        if (first) {
            ++serial_;
            active_.emplace(serial_, Active{item.path, now, item.timeout, item.mode == Mode::progress, {}});
            Method method = Method::get;
            if (item.has_body && item.mode == Mode::form) method = Method::form;
            if (item.has_body && item.mode == Mode::binary) method = Method::binary;
            result.push_back({serial_, item.path, item.listener, method});
        }
        active_.at(it->second).listeners.push_back(item.listener);
    }
    pending_.clear();
    return result;
}

std::vector<RequestEvent> RequestQueue::update(double now, const std::map<RequestId, Response>& states) {
    std::vector<RequestEvent> events;
    for (auto it = active_.begin(); it != active_.end();) {
        const auto& [id, request] = *it;
        auto found = states.find(id);
        auto state = found == states.end() ? Response{} : found->second;
        if (state.done || now - request.start > request.timeout) {
            const auto kind = state.done ? EventKind::done : EventKind::timeout;
            for (auto listener : request.listeners)
                events.push_back({kind, id, listener, 0, request.path});
            paths_.erase(request.path);
            it = active_.erase(it);
        } else {
            if (request.progress)
                events.push_back({EventKind::progress, id, request.listeners.front(), state.progress, {}});
            ++it;
        }
    }
    return events;
}

int sdk_timeout(Route route, Content type) {
    if (route == Route::verify && type == Content::binary) return 10;
    if (route == Route::sign_in && type == Content::form) return 0;
    if (route == Route::form && type == Content::form) return 12;
    return -1;
}

Outcome outcome(Transfer result, int status) {
    if (result == Transfer::timeout) return Outcome::timeout;
    if (result == Transfer::failed) return Outcome::transport;
    return status >= 200 && status < 300 ? Outcome::success : Outcome::http_error;
}

std::string LocalChannel::wrap(std::string_view utf8) {
    if (utf8.size() > limit) return {};
    std::string result;
    for (unsigned i = 0; i < 4; ++i) result.push_back(static_cast<char>(utf8.size() >> (i * 8)));
    return result.append(utf8);
}

std::vector<std::string> LocalChannel::consume(std::string_view chunk) {
    if (rejected_) return {};
    std::vector<std::string> result;
    pending_.append(chunk);
    std::size_t start = 0;
    while (pending_.size() - start >= 4) {
        std::uint32_t size = 0;
        for (unsigned i = 0; i < 4; ++i) {
            size |= static_cast<std::uint32_t>(static_cast<unsigned char>(pending_[start+i])) << (8 * i);
        }
        if (size < 2 || size > limit) {
            reject();
            return {};
        }
        if (pending_.size() - start - 4 < size) break;
        result.push_back(pending_.substr(start + 4, size));
        start += size + 4;
    }
    pending_.erase(0, start);
    return result;
}
} // namespace ktmcore::network
