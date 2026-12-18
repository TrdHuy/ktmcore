#include <ktmcore/protocol/group_name.hpp>
#include "test_support.hpp"
#include <iostream>
using namespace ktmcore::protocol;
int main(int argc, char**) {
    require(has_word(U"́") && has_word(U"Đội") && has_word(U"_") && has_word(U"!?a"), "BMP word");
    require(!has_word(U"") && !has_word(U"🙂") && !has_word(U"𐐀") && !has_word(U" !!"), "outside BMP or punctuation");
    if (argc > 1) for (char32_t i = 1; i <= 0xffff; ++i)
        if (has_word(std::u32string_view(&i,1))) std::cout << static_cast<unsigned>(i) << '\n';
}
