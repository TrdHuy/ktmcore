#include <ktmcore/gameplay/conversions.hpp>
#include "../test_support.hpp"

using namespace ktmcore::gameplay;
int main() {
    using C = Conversions;
    require(C::to_octant(-1) == 7 && C::to_octant(4) == 2 && C::to_sector(7) == 14,"direction sectors");
    require(C::grid({31,-5}) == Position{1.55f,-.25f} && C::from_grid({.5f,.25f}) == Position{10,5},
            "preserve fractional coordinates");
    auto pixel = C::map_position({50,25},{100,100},{10,20});
    require(pixel == Position{5,5} && C::world_position(pixel,{100,100},{10,20}) == Position{50,25},
            "map scaling");
    constexpr auto epoch = 621355968000000000LL;
    require(C::unix_seconds(epoch-1,0) == 0 && C::unix_seconds(epoch+1,420) == -25199 &&
            C::unix_seconds(epoch+420*600000000LL,420) == 0,"truncate after applying the epoch offset");
    require(C::duration(86461,false) == "1 ngày:1:1" && C::duration(86401,true,false) == "24 giờ 1 giây",
            "omit empty units");
    require(C::signed_label(-6) == "-6" && C::signed_label(0.0) == "+0" &&
            C::signed_label(0.125) == "+0.125","attribute sign");
    require(C::decimal_label({}) == "," && C::decimal_label(-12.05) == "-12,-5" &&
            C::decimal_label(1024.03) == "1.024,3","fraction is signed and unpadded");
}
