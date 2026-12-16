#include <ktmcore/serialization/envelope.hpp>
#include "test_support.hpp"

int main() {
    using namespace ktmcore::serialization;
    const Bytes prefix{4, 2, 1, 0, 1};
    require(envelope_seed(prefix, "xyz") == Bytes{'z','y','x','y'}, "prefix mapping");
    require(!envelope_seed(prefix, "xy"), "invalid table index");
    for (const auto& bad : std::vector<Bytes>{{}, {3,0,0,0}, {4,0,0,0}, {8,0,0,0,0,0,0,0,0}}) {
        require(!envelope_seed(bad, "xyz"), "bad prefix length");
    }
    for (std::size_t n : {0, 1, 15, 16, 17, 255, 1024}) {
        const Bytes source(n, 65);
        auto block = pad_envelope(source);
        require(block.size() == (n / 16 + 1) * 16, "padding length");
        require(unpad_envelope(block) && block == source, "unpadding");
    }
    for (auto bad : std::vector<Bytes>{{}, {1,1}, Bytes(16, 0), Bytes(16, 17)}) {
        require(!unpad_envelope(bad), "malformed padding");
    }
    Bytes inconsistent(16, 8);
    inconsistent[10] = 1;
    require(!unpad_envelope(inconsistent), "inconsistent padding");
    for (auto bad : std::vector<Bytes>{{}, {4,0,1,2}, {7,0,1,2,3,4,5,6}, {8,0,0,0,0,0,0,0,0,1}}) {
        require(!split_envelope(bad), "missing or invalid encoded block");
    }
    const Bytes encoded{4,0,1,2,3,'a','b','c','d'};
    auto parts = split_envelope(encoded);
    require(parts && parts->prefix.size() == 5 && parts->encoded.size() == 4 &&
            parts->encoded[0] == 'a', "payload boundary");
}
