#include <ktmcore/serialization/framing.hpp>

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
using namespace ktmcore::serialization;

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void fragmented_server_message() {
    const Bytes input{8, 0, 0, 0, 100, 0, '1', ':', 'o', 'k', ':', '0'};
    const std::vector<Frame> expected{{100, {'1', ':', 'o', 'k', ':', '0'}}};
    for (std::size_t split = 0; split < input.size(); ++split) {
        ServerFrameReader reader;
        auto bytes = std::span(input);
        require(reader.feed(bytes.first(split)).empty(), "premature delivery");
        require(reader.feed(bytes.subspan(split)) == expected, "fragmented body");
        require(reader.feed({}).empty(), "duplicate delivery");
    }
}

void invalid_length_requires_reset() {
    for (const auto& header : std::vector<Bytes>{{0,0,0,0}, {1,0,0,0}, {0,0,2,0},
                                                {255,255,255,127}, {255,255,255,255}}) {
        ServerFrameReader reader;
        Bytes stream{2,0,0,0,100,0};
        stream.insert(stream.end(), header.begin(), header.end());
        require(reader.feed(stream) == std::vector<Frame>{{100,{}}}, "lost valid prefix");
        require(reader.failed(), "invalid size accepted");
        require(reader.feed(stream).empty(), "dispatch after malformed frame");
        reader.reset();
        require(!reader.failed(), "sticky failure across sessions");
        require(reader.feed(Bytes{4,0,0,0,99,0,1}).empty(), "truncated body");
        reader.reset();
        require(reader.feed(Bytes{3,0,0,0,106,0,49}) == std::vector<Frame>{{106,{49}}},
                "stale data across sessions");
    }
}

void shifted_and_coalesced() {
    const Bytes bytes{3,0,0,0,113,0,49, 2,0,0,0,100,0, 2,0,0,0,20,0};
    for (std::size_t size = 1; size <= bytes.size(); ++size) {
        ServerFrameReader reader;
        std::vector<Frame> frames;
        auto stream = std::span(bytes);
        while (!stream.empty()) {
            auto part = stream.first(std::min(size, stream.size()));
            auto next = reader.feed(part, 7);
            frames.insert(frames.end(), next.begin(), next.end());
            stream = stream.subspan(part.size());
        }
        require(frames == std::vector<Frame>{{106,{49}}, {100,{}}, {20,{}}},
                "offset applied outside command range or coalesced messages lost");
    }
}

void full_size_inbound() {
    Bytes bytes{255,255,1,0,106,0};
    Bytes body(131069);
    for (std::size_t i = 0; i < body.size(); ++i) body[i] = static_cast<std::uint8_t>(17 * i);
    bytes.insert(bytes.end(), body.begin(), body.end());
    ServerFrameReader reader;
    auto stream = std::span(bytes);
    while (stream.size() > 4093) {
        require(reader.feed(stream.first(4093)).empty(), "premature full-size delivery");
        stream = stream.subspan(4093);
    }
    require(reader.feed(stream) == std::vector<Frame>{{106,body}}, "maximum response size");
}

void outbound_vectors() {
    // Synthetic vectors checked independently with little-endian packing and zlib.crc32.
    require(encode_client_frame(100, {}, 500, 0, 7)
            == Bytes{7,0,0,0,100,0,223,244,1,0,0}, "empty handshake");
    const Bytes data{8,2,3,0,255,9};
    require(encode_client_frame(101, std::span(data).subspan(1,4), 0x12345678, 0xa5, 7)
            == Bytes{174,165,165,165,201,165,14,221,243,145,183,167,166,165,90},
            "shifted binary payload, timestamp, checksum and mask");
    require(encode_client_frame(20, Bytes{49}, 5, 0xff, 7)
            == Bytes{247,255,255,255,235,255,160,250,255,255,255,206},
            "unshifted command");
}

void outbound_size_limit() {
    const Bytes body(131060, 57);
    const auto frame = encode_client_frame(100, body, 500, 0);
    require(frame.size() == 131071 && frame[0] == 251 && frame[1] == 255 && frame[2] == 1,
            "maximum request length");
    require(std::equal(body.begin(), body.end(), frame.begin() + 11), "payload altered");
    for (auto count : {131061, 131072}) {
        require(encode_client_frame(100, Bytes(count), 0, 0).empty(), "oversized request");
    }
}
} // namespace

int main() {
    fragmented_server_message();
    invalid_length_requires_reset();
    shifted_and_coalesced();
    full_size_inbound();
    outbound_vectors();
    outbound_size_limit();
}
