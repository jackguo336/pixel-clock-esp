#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "companion_protocol/message_header.hpp"

namespace companion_protocol {

inline constexpr std::size_t kPairCodeDigitCount = 4;
inline constexpr uint8_t kAsciiZero = '0';
inline constexpr uint8_t kAsciiNine = '9';

// Keep PROTOCOL.md in sync with this message.
struct DisplayPairCode {
    static constexpr MessageType kMessageType = MessageType::DisplayPairCode;

    std::array<uint8_t, kPairCodeDigitCount> digits{};

    // nullopt when a digit is not ASCII '0'..'9'.
    [[nodiscard]] std::optional<std::size_t> encoded_body_size() const;

    [[nodiscard]] bool encode(std::span<uint8_t> out) const;

    [[nodiscard]] Status decode(std::span<const uint8_t> bytes);
};

}  // namespace companion_protocol
