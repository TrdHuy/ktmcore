#pragma once

#include <ktmcore/serialization/envelope.hpp>

namespace ktmcore::serialization {
// Login compatibility policy. Local provisioning and entropy stay in the host.
// The host passes ASCII profile values and independently sampled alphabet indices.
[[nodiscard]] bool configured(EnvelopeSpec spec, std::string_view alphabet);
[[nodiscard]] std::optional<Bytes> make_prefix(EnvelopeSpec spec, std::string_view alphabet,
                                                std::span<const std::uint8_t> samples);
[[nodiscard]] bool valid_plain(std::span<const std::uint8_t> plain, std::span<const std::uint8_t> prefix,
                               EnvelopeSpec spec, std::string_view alphabet);

template<class Platform>
struct LoginEnvelope {
    static std::optional<Bytes> encrypt(std::span<const std::uint8_t> plain,
                                        std::span<const std::uint8_t> prefix,
                                        EnvelopeSpec spec, std::string_view alphabet) {
        if (!valid_plain(plain,prefix,spec,alphabet)) return {};
        return LegacyEnvelope<Platform>::encrypt(plain,prefix,spec);
    }

    static std::optional<Bytes> decrypt(std::span<const std::uint8_t> frame,
                                        EnvelopeSpec spec, std::string_view alphabet) {
        if (!configured(spec,alphabet)) return {};
        return LegacyEnvelope<Platform>::decrypt(frame,spec);
    }
};
} // namespace ktmcore::serialization
