#include <ktmcore/session/sdk.hpp>
#include "../protocol/fields.hpp"
namespace ktmcore::session {
using namespace serialization;
namespace {
Bytes unwrap(const Receiver& receiver,const Bytes& body) {
    if (!receiver.inflate || !Receiver::zlib_header(body)) return body;
    auto result=receiver.inflate(body,Receiver::inflate_limit);
    if (!result || result->size()>Receiver::inflate_limit) return {};
    return std::move(*result);
}
std::vector<Server> summaries(const Object& data,int tag) {
    std::vector<Server> out;
    auto value=protocol::detail::field(data,tag);
    auto list=value?std::get_if<List>(&value->data):nullptr;
    if (list) for (auto& entry:*list) if (auto row=std::get_if<Object>(&entry.data)) {
        state::Entity e(*row);
        out.push_back({e.number(2),e.text(5),e.number(7),e.text(13),e.text(8),e.number(9)});
    }
    return out;
}
} // namespace
Bytes SdkLogin::form(std::string_view user,std::string_view secret,std::string_view digest) {
    std::string body="UserName=";
    body.append(user).append("&Password=").append(secret).append("&LoginType=").append(digest);
    return Bytes(body.begin(),body.end());
}
std::uint64_t SdkLogin::start(bool use_directory) {
    directory=Directory{};
    phase=Phase::login;
    forwarded=use_directory;
    return ++generation;
}
VerifyRequest SdkLogin::authenticate(std::uint64_t revision,const Receiver& r,const Bytes& body,bool unavailable,
                                     std::int64_t ms,const Schema& schema,const Digest& digest) {
    if (revision!=generation || phase!=Phase::login) return {AccessError::interrupted};
    phase=Phase::idle;
    if (unavailable) return {AccessError::connection};
    auto result=login(decode_fields(unwrap(r,body)).value_or(Object{}),false);
    if (result.error!=AccessError::none) return {result.error,result.message};
    auto stamp=r.pulse.timing.verification_stamp(ms);
    if (!digest) return {AccessError::invalid};
    auto hash=digest(stamp);
    if (hash.empty()) return {AccessError::invalid};
    auto request=encode_message(schema,"client_verify_siddata",{{1,{result.access}},{2,{stamp}},{3,{hash}}});
    if (!request) return {AccessError::invalid};
    phase=Phase::verify;
    return {AccessError::none,{},std::move(request)};
}
Verification SdkLogin::verified(std::uint64_t revision,const Receiver& r,const Bytes& body,bool unavailable) {
    if (revision!=generation || phase!=Phase::verify) return {AccessError::interrupted};
    phase=Phase::idle;
    if (unavailable) return {AccessError::connection};
    auto result=verify(decode_fields(unwrap(r,body)).value_or(Object{}));
    if (result.identity && forwarded) phase=Phase::servers;
    return result;
}
AccessError SdkLogin::servers(std::uint64_t revision,const Receiver& r,const Bytes& body,const Schema& schema) {
    using namespace protocol::detail;
    if (revision!=generation || phase!=Phase::servers) return AccessError::interrupted;
    phase=Phase::idle;
    if (body.empty()) return AccessError::connection;
    auto data=decode_message(schema,"buff_server_list_data_ex",unwrap(r,body));
    if (!data) return AccessError::maintenance;
    auto featured=summaries(*data,2);
    if (featured.empty()) return AccessError::maintenance;
    auto v=field(*data,3);
    auto recent=v?std::get_if<Object>(&v->data):nullptr;
    auto id=recent?number(*recent,2):nullptr;
    directory.load(summaries(*data,1),featured,id?*id:-1);
    return AccessError::none;
}
} // namespace ktmcore::session
