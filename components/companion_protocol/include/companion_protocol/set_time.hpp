#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "companion_protocol/message_header.hpp"

namespace companion_protocol {

enum class TimeSource : uint8_t {
    SetManually = 0,
    SyncOverBluetooth = 1,
    SyncOverWifi = 2,
};

inline constexpr uint16_t kMinYear = 1970;
inline constexpr uint8_t kMinMonth = 1;
inline constexpr uint8_t kMaxMonth = 12;
inline constexpr uint8_t kMinDay = 1;
inline constexpr uint8_t kMaxHour = 23;
inline constexpr uint8_t kMaxMinute = 59;
inline constexpr uint8_t kMaxSecond = 59;
inline constexpr int16_t kMinUtcOffsetMinutes = -720;
inline constexpr int16_t kMaxUtcOffsetMinutes = 840;
inline constexpr int16_t kMinDstOffsetMinutes = -120;
inline constexpr int16_t kMaxDstOffsetMinutes = 120;
inline constexpr uint8_t kMinDstWeek = 1;
inline constexpr uint8_t kMaxDstWeek = 5;
inline constexpr uint8_t kMaxWeekday = 6;
inline constexpr std::size_t kSetTimeBodyBytes = 20;

// Keep PROTOCOL.md in sync with this message.
struct SetTime {
    static constexpr MessageType kMessageType = MessageType::SetTime;

    TimeSource time_source{TimeSource::SetManually};
    uint16_t year{kMinYear};
    uint8_t month{kMinMonth};
    uint8_t day{kMinDay};
    uint8_t hour{0};
    uint8_t minute{0};
    uint8_t second{0};
    int16_t utc_offset_minutes{0};
    int16_t dst_offset_minutes{0};
    uint8_t dst_start_month{0};
    uint8_t dst_start_week{0};
    uint8_t dst_start_weekday{0};
    uint8_t dst_start_hour{0};
    uint8_t dst_end_month{0};
    uint8_t dst_end_week{0};
    uint8_t dst_end_weekday{0};
    uint8_t dst_end_hour{0};

    // nullopt when a field is out of range or the DST unused/used rules fail.
    [[nodiscard]] std::optional<std::size_t> encoded_body_size() const;

    [[nodiscard]] bool encode(std::span<uint8_t> out) const;

    [[nodiscard]] Status decode(std::span<const uint8_t> bytes);
};

}  // namespace companion_protocol
