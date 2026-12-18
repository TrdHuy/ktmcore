#pragma once
#include <ktmcore/session/access.hpp>
#include <ktmcore/session/batch.hpp>
namespace ktmcore::session {
struct VerifyRequest {
    AccessError error;
    std::string message={};
    std::optional<serialization::Bytes> request={};
};
// Network IO, percent encoding and digests stay on the host. No password or
// digest is retained. Pass the generation returned by start to each response.
class SdkLogin {
    enum class Phase { idle,login,verify,servers };
    Phase phase=Phase::idle;
    std::uint64_t generation=0;
    bool forwarded=false;
public:
    Directory directory;
    using Digest=std::function<std::string(std::int64_t)>;
    static serialization::Bytes form(std::string_view encoded_user,std::string_view encoded_secret,
                                     std::string_view digest);
    [[nodiscard]] std::uint64_t start(bool use_directory);
    [[nodiscard]] VerifyRequest authenticate(std::uint64_t,const Receiver&,const serialization::Bytes&,
        bool unavailable,std::int64_t protocol_ms,const serialization::Schema&,const Digest&);
    [[nodiscard]] Verification verified(std::uint64_t,const Receiver&,const serialization::Bytes&,bool unavailable);
    [[nodiscard]] AccessError servers(std::uint64_t,const Receiver&,const serialization::Bytes&,const serialization::Schema&);
};
} // namespace ktmcore::session
