#include <ktmcore/serialization/digest.hpp>
#include "test_support.hpp"

#include <string>

int main() {
    using ktmcore::serialization::legacy_md5;
    require(legacy_md5("") == "d41d8cd98f00b204e9800998ecf8427e", "empty input");
    require(legacy_md5("abc") == "900150983cd24fb0d6963f7d28e17f72", "three bytes");
    require(legacy_md5(std::string(1000000, 'a')) == "7707d6ae4e027c70eea2a935c2296f21",
            "multiple blocks");
    require(legacy_md5(std::string(55, 'x')) == "04364420e25c512fd958a70738aa8f72", "55 bytes");
    require(legacy_md5(std::string(56, 'x')) == "668a72d5ba17f08e62dabcafad6db14b", "56 bytes");
    require(legacy_md5(std::string(63, 'x')) == "7dc2ca208106a2f703567bdff99d8981", "63 bytes");
    require(legacy_md5(std::string(64, 'x')) == "c1bb4f81d892b2d57947682aeb252456", "64 bytes");
    require(legacy_md5(std::string(65, 'x')) == "1bc932052302d074bdec39795fe00cf6", "65 bytes");
}
