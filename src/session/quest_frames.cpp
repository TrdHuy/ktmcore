#include <ktmcore/session/world.hpp>
#include "../protocol/fields.hpp"
#include "../text.hpp"
namespace ktmcore::session {
using namespace serialization;
using namespace protocol;
using std::int64_t;
void World::quest(const Frame& frame,const Schema& schema,WorldEvent& out) {
    auto cmd=frame.command;
    auto& body=frame.body;
    if (cmd==139) {
        std::string text(body.begin(),body.end());
        auto fields=split_fields(text);
        if (fields.size()!=5) return;
        std::vector<std::int32_t> update;
        for (auto v:fields) {
            while (!v.empty() && static_cast<unsigned char>(v.front())<=32) v.remove_prefix(1);
            while (!v.empty() && static_cast<unsigned char>(v.back())<=32) v.remove_suffix(1);
            auto n=parse_integer(v);
            if (!n || *n<INT32_MIN || *n>INT32_MAX) return;
            update.push_back(static_cast<std::int32_t>(*n));
        }
        out.task=std::move(update);
        return;
    }
    if (cmd==125 || cmd==156) {
        auto row=decode_message(schema,"task_data",body);
        if (!row) return;
        auto id=detail::number(*row,1),value=detail::number(*row,2);
        if ((id && *id<0) || (value && *value>0)) out.task=std::move(*row);
        return;
    }
    if (cmd==50033) {
        dialog.close();
        return;
    }
    bool item=cmd==50030;
    auto row=decode_message(schema,item?"g2_c_lua_item_dialog":"g2_c_lua_npcdialog",body);
    if (!row) return;
    auto start=item?4:3;
    auto text=detail::field(*row,start);
    if (!text || !std::holds_alternative<std::string>(text->data)) return;
    auto number=[&](int tag) {
        auto n=detail::number(*row,tag);
        return n?*n:int64_t{};
    };
    DialogInput input{};
    input.identity.id=number(1);
    if (item) {
        if (!items.contains(number(2))) return;
        input.identity.item=ItemIdentity{number(2),number(3)};
    } else input.identity.npc=number(2);
    if (auto v=detail::field(*row,start+1))
        if (auto choices=std::get_if<Object>(&v->data))
            for (auto& choice:*choices) input.choices.insert(choice.first);
    if (auto v=detail::field(*row,start+2))
        if (auto rewards=std::get_if<List>(&v->data)) input.rewards=*rewards;
    if (auto v=detail::field(*row,start+3))
        if (auto enabled=std::get_if<bool>(&v->data)) input.selectable=*enabled;
    if (auto v=detail::field(*row,start+4)) input.params=*v;
    dialog.open(std::move(input));
    out.dialog_row=std::move(row);
}
std::optional<Frame> World::dialog_reply(const Schema& schema,const DialogIdentity& identity,
                                        std::optional<int64_t> choice,int64_t index) const {
    auto fields=dialog.reply(identity,choice,index);
    if (!fields) return {};
    auto body=encode_message(schema,identity.item?"c2_g_lua_item_dialog":"c2_g_lua_npcdialog",*fields);
    if (!body) return {};
    return Frame{identity.item?50031:50006,std::move(*body)};
}
} // namespace ktmcore::session
