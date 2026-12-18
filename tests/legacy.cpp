#include <ktmcore/serialization/legacy.hpp>
#include "test_support.hpp"
#include <iostream>
#include <string>

using namespace ktmcore::serialization;

int main(int argc, char**) {
    const std::string table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/.";
    const EnvelopeSpec spec{table,"sample","0123456789abcdef"};
    constexpr auto symbols = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_/.";
    std::string valid = table;
    valid[26] = '_';
    const EnvelopeSpec profile{valid,spec.salt,spec.vector};
    require(!configured(spec,symbols) && configured(profile,symbols), "missing prefix symbol");
    const auto prefix = make_prefix(profile,symbols,Bytes{0,26,36,38});
    require(prefix == Bytes{4,0,52,26,64}, "map sampled symbol indices to table");
    require(!make_prefix(profile,symbols,Bytes{0,0,0}) &&
            !make_prefix(profile,symbols,Bytes{0,0,0,39}), "invalid samples");
    require(!valid_plain({},*prefix,profile,symbols),"empty plaintext");
    if (argc == 1) return 0;
    for (int which : {0,1,2,3,4}) {
        EnvelopeSpec candidate = profile;
        if (which == 1) candidate.table = table;
        if (which == 2) candidate.salt = "";
        if (which == 3) candidate.vector = "invalid";
        if (which == 4) candidate.table.remove_suffix(1);
        for (const auto& sample : std::vector<Bytes>{{},{4,1,2,3},{4,1,2,3,64},{4,1,2,3,65},
                                                      {7,1,2,3,4,5,6,7},{8,1,2,3,4,5,6,7,8}}) {
            for (int size : {0,1,16,17}) {
                std::cout << configured(candidate,symbols) << ' '
                          << valid_plain(Bytes(size,65),sample,candidate,symbols) << '\n';
            }
        }
    }
}
