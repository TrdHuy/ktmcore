#include <ktmcore/session/accounts.hpp>
#include <utility>
namespace ktmcore::session {
using namespace serialization;
std::pair<std::string,std::string> device_fields(std::string_view platform,std::string model) {
    if(platform=="Android") return {model,model};
    if(platform=="iOS") return {model,model=="iPhone10,2" || model=="iPhone10,5"?"iPhone8Plus":"-1"};
    return {"Unknow","-1"};
}
Bytes visit_packet(std::int64_t stamp,int server,std::string user,std::string digest) {
    static const Schema schema{{"visit",{{"long","text","int","text"},{{2,{std::string{}}}}}}};
    for(auto& c:digest) if(c>='a' && c<='f') c=char(c-'a'+'A');
    auto data=encode_message(schema,"visit",{{1,{stamp}},{2,{std::move(digest)}},{3,{std::int64_t(server)}},
                                             {4,{std::move(user)}}});
    return data?std::move(*data):Bytes{};
}
AccountPost AccountRequests::prepare(AccountAction action,const AccountValues& values) {
    using enum AccountAction;
    AccountPost post{++generation};
    pending=cancel;
    if(action==cancel || action==registration || action==recover) ticket.reset();
    if(action==cancel) return post;
    network::Query query{{"UserName",values.user}};
    if(action==registration) {
        query.emplace_back("Password",values.password);
        query.emplace_back("Email",values.email);
        query.emplace_back("PhoneNumber",values.phone);
    } else if(action==recover) {
        query.emplace_back("Email",values.email);
        query.emplace_back("Step","1");
    } else {
        if (!ticket) {
            post.immediate.account.emplace().code=403;
            return post;
        }
        query.emplace_back("Token",*ticket);
        if(action==email) {
            query.emplace_back("Step","2");
            query.emplace_back("Email",values.email);
            query.emplace_back("Answer",values.answer);
        } else {
            query.emplace_back("Step","3");
            query.emplace_back("Pass",values.password);
        }
    }
    pending=action;
    post.query=std::move(query);
    return post;
}
AccountResponse AccountRequests::complete(std::uint64_t revision,const Object& row,bool unavailable) {
    using enum AccountAction;
    if (generation!=revision || pending==cancel) return {};
    auto action=std::exchange(pending,cancel);
    AccountResponse result;
    if (row.empty()) {
        if (action==registration) {
            result.account.emplace().code=-1;
            result.network=unavailable;
        }
        return result;
    }
    result.account=decode_account(action==registration?AccountKind::registration:AccountKind::change,row);
    if (!result.account || result.account->code!=200 || action==replace) ticket.reset();
    else if (action==recover) ticket=std::move(result.account->ticket);
    if (result.account) result.account->ticket.reset();
    return result;
}
} // namespace ktmcore::session
