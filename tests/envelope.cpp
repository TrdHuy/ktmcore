#include <ktmcore/serialization/envelope.hpp>
#include <algorithm>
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
    ResourceBlock reader;
    const Bytes key(128, 0x32);
    require(!reader.open(Bytes(135), key), "undersized header");
    require(!reader.open(Bytes(140), Bytes(127)), "invalid mask size");
    require(reader.step(1) == BlockStep::invalid, "uninitialized reader");
    for (std::size_t count = 0; count < 300; ++count) {
        Bytes source(count + 136);
        for (std::size_t i = 0; i < source.size(); ++i) source[i] = static_cast<std::uint8_t>(i);
        require(reader.open(source, key) && reader.encode(), "encode resource");
        const auto cipher = reader.bytes();
        require(std::equal(source.begin(), source.begin() + 136, cipher.begin()), "header changed");
        require(reader.open(cipher, key), "decode resource");
        require(reader.step(0) == BlockStep::invalid, "zero operation budget");
        require(reader.operations() == 0, "fresh block must reset the cursor");
        std::size_t slices = 1;
        while (reader.step(5) == BlockStep::busy) {
            require(reader.operations() == 5 * slices, "busy step must consume its budget");
            ++slices;
        }
        const auto width = (count + 3) / 4;
        const auto total = width + (count > 3 * width ? count - 3 * width : 0) + count;
        require(slices == (total ? (total + 4) / 5 : 1), "slice accounting");
        require(reader.operations() == total, "last step counts only actual operations");
        require(reader.bytes() == source, "inverse transform");
    }
}
