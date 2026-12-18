#pragma once

#include <ktmcore/serialization/bytes.hpp>
#include <optional>
#include <span>
#include <string_view>

namespace ktmcore::serialization {
[[nodiscard]] std::optional<Bytes> envelope_seed(std::span<const std::uint8_t> prefix,
                                                 std::string_view table);
[[nodiscard]] Bytes pad_envelope(std::span<const std::uint8_t> data);
[[nodiscard]] bool unpad_envelope(Bytes& block);

struct EnvelopeView {
    std::span<const std::uint8_t> prefix;
    std::span<const std::uint8_t> encoded;
};
[[nodiscard]] std::optional<EnvelopeView> split_envelope(std::span<const std::uint8_t> input);

struct EnvelopeSpec {
    std::string_view table;
    std::string_view salt;
    std::string_view vector;
};

// Compatibility only. The consuming application provides the cryptographic
// primitives and random prefix. The core has no engine or platform dependency.
template<class Platform>
class LegacyEnvelope {
    static Bytes derive(std::span<const std::uint8_t> prefix, EnvelopeSpec spec) {
        if (spec.vector.size() != 16) return {};
        auto seed = envelope_seed(prefix, spec.table);
        if (!seed) return {};
        seed->insert(seed->end(), spec.salt.begin(), spec.salt.end());
        auto base = Platform::sha1(*seed);
        if (base.size() != 20) return {};
        auto key = Platform::sha1(base);
        base.insert(base.begin(), '1');
        auto tail = Platform::sha1(base);
        if (key.size() != 20 || tail.size() != 20) return {};
        key.insert(key.end(), tail.begin(), tail.begin() + 12);
        return key;
    }

public:
    static std::optional<Bytes> encrypt(std::span<const std::uint8_t> data,
                                        std::span<const std::uint8_t> prefix, EnvelopeSpec spec) {
        auto key = derive(prefix, spec);
        if (key.empty()) return std::nullopt;
        auto padded = pad_envelope(data);
        auto cipher = Platform::aes256_cbc(true, padded, key, spec.vector);
        if (cipher.size() != padded.size()) return std::nullopt;
        auto encoded = Platform::to_base64(cipher);
        if (encoded.empty()) return std::nullopt;
        Bytes result(prefix.begin(), prefix.end());
        result.insert(result.end(), encoded.begin(), encoded.end());
        return result;
    }

    static std::optional<Bytes> decrypt(std::span<const std::uint8_t> data, EnvelopeSpec spec) {
        auto parts = split_envelope(data);
        if (!parts) return std::nullopt;
        auto key = derive(parts->prefix, spec);
        if (key.empty()) return std::nullopt;
        auto cipher = Platform::from_base64(parts->encoded);
        if (cipher.empty() || cipher.size() % 16) return std::nullopt;
        auto block = Platform::aes256_cbc(false, cipher, key, spec.vector);
        if (block.size() != cipher.size() || !unpad_envelope(block)) return std::nullopt;
        return block;
    }
};

enum class BlockStep { invalid, busy, complete };

class ResourceBlock {
public:
    [[nodiscard]] bool open(Bytes data, std::span<const std::uint8_t> mask);
    [[nodiscard]] bool encode();
    [[nodiscard]] BlockStep step(std::size_t budget);
    [[nodiscard]] std::size_t operations() const noexcept { return cursor_; }
    [[nodiscard]] const Bytes& bytes() const noexcept { return data_; }

private:
    Bytes data_, mask_;
    std::size_t width_ = 0, tail_ = 0, cursor_ = 0;
};
} // namespace ktmcore::serialization
