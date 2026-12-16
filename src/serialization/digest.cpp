#include <ktmcore/serialization/digest.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>

namespace ktmcore::serialization {
namespace {
using Word = std::uint32_t;
using State = std::array<Word, 4>;
constexpr std::array<unsigned, 16> shifts{7,12,17,22, 5,9,14,20, 4,11,16,23, 6,10,15,21};
// Integer part of 2^32 * abs(sin(i + 1)), independent of the host math library.
constexpr std::array<Word, 64> constants{
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
    0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
    0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
    0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
    0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
    0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
    0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
};

void transform(State& state, const unsigned char* block) {
    std::array<Word, 16> words{};
    for (unsigned i = 0; i < 64; ++i) {
        words[i / 4] |= Word{block[i]} << (8 * (i % 4));
    }
    auto [a,b,c,d] = state;
    for (unsigned i = 0; i < 64; ++i) {
        Word f;
        unsigned index;
        if (i < 16) {
            f = (b & c) | (~b & d);
            index = i;
        } else if (i < 32) {
            f = (d & b) | (~d & c);
            index = (5 * i + 1) % 16;
        } else if (i < 48) {
            f = b ^ c ^ d;
            index = (3 * i + 5) % 16;
        } else {
            f = c ^ (b | ~d);
            index = (7 * i) % 16;
        }
        const auto next = b + std::rotl(a + f + constants[i] + words[index], shifts[4 * (i / 16) + i % 4]);
        a = d;
        d = c;
        c = b;
        b = next;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}
} // namespace

std::string legacy_md5(std::string_view bytes) {
    State state{0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    const auto bits = static_cast<std::uint64_t>(bytes.size()) * 8;
    while (bytes.size() >= 64) {
        transform(state, reinterpret_cast<const unsigned char*>(bytes.data()));
        bytes.remove_prefix(64);
    }
    std::array<unsigned char, 128> tail{};
    std::copy(bytes.begin(), bytes.end(), tail.begin());
    tail[bytes.size()] = 0x80;
    const unsigned length = bytes.size() < 56 ? 64 : 128;
    for (unsigned i = 0; i < 8; ++i) {
        tail[length - 8 + i] = static_cast<unsigned char>(bits >> (8 * i));
    }
    for (unsigned i = 0; i < length; i += 64) transform(state, tail.data() + i);

    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(32);
    for (Word word : state) {
        for (unsigned i = 0; i < 4; ++i, word >>= 8) {
            result += hex[(word >> 4) & 15];
            result += hex[word & 15];
        }
    }
    return result;
}
} // namespace ktmcore::serialization
