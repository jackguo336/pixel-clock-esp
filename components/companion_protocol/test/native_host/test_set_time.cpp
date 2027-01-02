#include <array>
#include <cstdint>
#include <span>
#include <variant>

#include "companion_protocol/message_decoder.hpp"
#include "companion_protocol/message_encoder.hpp"
#include "gtest/gtest.h"
#include "utils.hpp"

using companion_protocol_test::expect_body_rejected;
using companion_protocol_test::expect_same_bytes;
using companion_protocol_test::expect_unwritten;
using companion_protocol_test::kUnwrittenByte;
using companion_protocol_test::make_message;

namespace {

using companion_protocol::Message;
using companion_protocol::MessageType;
using companion_protocol::SetTime;
using companion_protocol::Status;
using companion_protocol::TimeSource;
using companion_protocol::decode_message;
using companion_protocol::encode_message;
using companion_protocol::kFlagsNone;
using companion_protocol::kHeaderBytes;
using companion_protocol::kMaxMessageBytes;
using companion_protocol::kMessageTypeOffset;
using companion_protocol::kProtocolVersion;
using companion_protocol::kSetTimeBodyBytes;

constexpr uint16_t kExampleRequestId = 0x1234;
constexpr uint16_t kTorontoYear = 2026;
constexpr uint8_t kTorontoMonth = 12;
constexpr uint8_t kTorontoDay = 30;
constexpr uint8_t kExampleHour = 18;
constexpr uint8_t kExampleMinute = 45;
constexpr uint8_t kExampleSecond = 7;
constexpr int16_t kTorontoUtcOffsetMinutes = -300;
constexpr int16_t kTorontoDstOffsetMinutes = 60;
constexpr uint8_t kTorontoDstStartMonth = 3;
constexpr uint8_t kTorontoDstStartWeek = 2;
constexpr uint8_t kTorontoDstStartWeekday = 0;
constexpr uint8_t kTorontoDstStartHour = 2;
constexpr uint8_t kTorontoDstEndMonth = 11;
constexpr uint8_t kTorontoDstEndWeek = 1;
constexpr uint8_t kTorontoDstEndWeekday = 0;
constexpr uint8_t kTorontoDstEndHour = 2;

[[nodiscard]] SetTime toronto_set_time(TimeSource time_source, uint8_t hour, uint8_t minute, uint8_t second)
{
    SetTime set_time{};
    set_time.time_source = time_source;
    set_time.year = kTorontoYear;
    set_time.month = kTorontoMonth;
    set_time.day = kTorontoDay;
    set_time.hour = hour;
    set_time.minute = minute;
    set_time.second = second;
    set_time.utc_offset_minutes = kTorontoUtcOffsetMinutes;
    set_time.dst_offset_minutes = kTorontoDstOffsetMinutes;
    set_time.dst_start_month = kTorontoDstStartMonth;
    set_time.dst_start_week = kTorontoDstStartWeek;
    set_time.dst_start_weekday = kTorontoDstStartWeekday;
    set_time.dst_start_hour = kTorontoDstStartHour;
    set_time.dst_end_month = kTorontoDstEndMonth;
    set_time.dst_end_week = kTorontoDstEndWeek;
    set_time.dst_end_weekday = kTorontoDstEndWeekday;
    set_time.dst_end_hour = kTorontoDstEndHour;
    return set_time;
}

[[nodiscard]] SetTime unused_dst_set_time(TimeSource time_source)
{
    SetTime set_time = toronto_set_time(time_source, kExampleHour, kExampleMinute, kExampleSecond);
    set_time.dst_offset_minutes = 0;
    set_time.dst_start_month = 0;
    set_time.dst_start_week = 0;
    set_time.dst_start_weekday = 0;
    set_time.dst_start_hour = 0;
    set_time.dst_end_month = 0;
    set_time.dst_end_week = 0;
    set_time.dst_end_weekday = 0;
    set_time.dst_end_hour = 0;
    return set_time;
}

void expect_same_set_time(const SetTime& actual, const SetTime& expected)
{
    EXPECT_EQ(actual.time_source, expected.time_source);
    EXPECT_EQ(actual.year, expected.year);
    EXPECT_EQ(actual.month, expected.month);
    EXPECT_EQ(actual.day, expected.day);
    EXPECT_EQ(actual.hour, expected.hour);
    EXPECT_EQ(actual.minute, expected.minute);
    EXPECT_EQ(actual.second, expected.second);
    EXPECT_EQ(actual.utc_offset_minutes, expected.utc_offset_minutes);
    EXPECT_EQ(actual.dst_offset_minutes, expected.dst_offset_minutes);
    EXPECT_EQ(actual.dst_start_month, expected.dst_start_month);
    EXPECT_EQ(actual.dst_start_week, expected.dst_start_week);
    EXPECT_EQ(actual.dst_start_weekday, expected.dst_start_weekday);
    EXPECT_EQ(actual.dst_start_hour, expected.dst_start_hour);
    EXPECT_EQ(actual.dst_end_month, expected.dst_end_month);
    EXPECT_EQ(actual.dst_end_week, expected.dst_end_week);
    EXPECT_EQ(actual.dst_end_weekday, expected.dst_end_weekday);
    EXPECT_EQ(actual.dst_end_hour, expected.dst_end_hour);
}

[[nodiscard]] bool round_trip_set_time(const SetTime& original, uint16_t request_id, SetTime& decoded)
{
    std::array<uint8_t, kMaxMessageBytes> buffer{};
    const std::size_t length = encode_message(make_message(request_id, original), buffer);
    if (length == 0) {
        ADD_FAILURE() << "encode_message failed";
        return false;
    }

    Message message{};
    if (decode_message(std::span<const uint8_t>(buffer.data(), length), message) != Status::Ok) {
        ADD_FAILURE() << "decode_message failed";
        return false;
    }
    EXPECT_EQ(message.header.version, kProtocolVersion);
    EXPECT_EQ(message.header.flags, kFlagsNone);
    EXPECT_EQ(message.header.request_id, request_id);
    EXPECT_EQ(message.header.message_type, MessageType::SetTime);
    EXPECT_EQ(message.header.body_length, kSetTimeBodyBytes);

    const SetTime* body = std::get_if<SetTime>(&message.body);
    if (body == nullptr) {
        ADD_FAILURE() << "decoded body is not SetTime";
        return false;
    }
    decoded = *body;
    return true;
}

void expect_round_trip(const SetTime& original)
{
    SetTime decoded{};
    ASSERT_TRUE(round_trip_set_time(original, kExampleRequestId, decoded));
    expect_same_set_time(decoded, original);
}

void expect_encode_writes_nothing(const SetTime& set_time)
{
    std::array<uint8_t, kMaxMessageBytes> buffer{};
    buffer.fill(kUnwrittenByte);
    EXPECT_EQ(encode_message(make_message(kExampleRequestId, set_time), buffer), 0u);
    expect_unwritten(buffer);
}

}  // namespace

TEST(SetTime, RoundTripEachSourceAndBoundaryTimes)
{
    const TimeSource sources[] = {
        TimeSource::SetManually,
        TimeSource::SyncOverBluetooth,
        TimeSource::SyncOverWifi,
    };
    const uint16_t years[] = {1970, 2100, 65535};
    const uint8_t hours[] = {0, 23};
    const uint8_t minutes[] = {0, 59};
    const uint8_t seconds[] = {0, 59};

    for (const TimeSource source : sources) {
        for (const uint16_t year : years) {
            for (const uint8_t hour : hours) {
                for (const uint8_t minute : minutes) {
                    for (const uint8_t second : seconds) {
                        SetTime used_dst = toronto_set_time(source, hour, minute, second);
                        used_dst.year = year;
                        used_dst.month = 1;
                        used_dst.day = 1;
                        expect_round_trip(used_dst);

                        SetTime unused_dst = unused_dst_set_time(source);
                        unused_dst.year = year;
                        unused_dst.month = 1;
                        unused_dst.day = 1;
                        unused_dst.hour = hour;
                        unused_dst.minute = minute;
                        unused_dst.second = second;
                        expect_round_trip(unused_dst);
                    }
                }
            }
        }
    }
}

TEST(SetTime, DocumentedExamplesMatchEncoder)
{
    const auto set_manually = std::to_array<uint8_t>({
        0x01, 0x03, 0x00, 0x34, 0x12, 0x14, 0x00, 0x00, 0xEA, 0x07, 0x0C, 0x1E, 0x12, 0x2D,
        0x07, 0xD4, 0xFE, 0x3C, 0x00, 0x03, 0x02, 0x00, 0x02, 0x0B, 0x01, 0x00, 0x02,
    });
    const SetTime manual = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    std::array<uint8_t, set_manually.size()> encoded_manual{};
    ASSERT_EQ(encode_message(make_message(kExampleRequestId, manual), encoded_manual), set_manually.size());
    expect_same_bytes(encoded_manual, set_manually);

    Message decoded_manual_message{};
    ASSERT_EQ(decode_message(set_manually, decoded_manual_message), Status::Ok);
    EXPECT_EQ(decoded_manual_message.header.message_type, MessageType::SetTime);
    const SetTime* decoded_manual = std::get_if<SetTime>(&decoded_manual_message.body);
    ASSERT_NE(decoded_manual, nullptr);
    expect_same_set_time(*decoded_manual, manual);

    const auto sync_bluetooth = std::to_array<uint8_t>({
        0x01, 0x03, 0x00, 0x34, 0x12, 0x14, 0x00, 0x01, 0xEA, 0x07, 0x0C, 0x1E, 0x12, 0x2D,
        0x07, 0xD4, 0xFE, 0x3C, 0x00, 0x03, 0x02, 0x00, 0x02, 0x0B, 0x01, 0x00, 0x02,
    });
    const SetTime bluetooth =
        toronto_set_time(TimeSource::SyncOverBluetooth, kExampleHour, kExampleMinute, kExampleSecond);
    std::array<uint8_t, sync_bluetooth.size()> encoded_bluetooth{};
    ASSERT_EQ(encode_message(make_message(kExampleRequestId, bluetooth), encoded_bluetooth), sync_bluetooth.size());
    expect_same_bytes(encoded_bluetooth, sync_bluetooth);

    Message decoded_bluetooth_message{};
    ASSERT_EQ(decode_message(sync_bluetooth, decoded_bluetooth_message), Status::Ok);
    const SetTime* decoded_bluetooth = std::get_if<SetTime>(&decoded_bluetooth_message.body);
    ASSERT_NE(decoded_bluetooth, nullptr);
    expect_same_set_time(*decoded_bluetooth, bluetooth);

    const auto sync_wifi = std::to_array<uint8_t>({
        0x01, 0x03, 0x00, 0x34, 0x12, 0x14, 0x00, 0x02, 0xEA, 0x07, 0x0C, 0x1E, 0x00, 0x00,
        0x00, 0xD4, 0xFE, 0x3C, 0x00, 0x03, 0x02, 0x00, 0x02, 0x0B, 0x01, 0x00, 0x02,
    });
    const SetTime wifi = toronto_set_time(TimeSource::SyncOverWifi, 0, 0, 0);
    std::array<uint8_t, sync_wifi.size()> encoded_wifi{};
    ASSERT_EQ(encode_message(make_message(kExampleRequestId, wifi), encoded_wifi), sync_wifi.size());
    expect_same_bytes(encoded_wifi, sync_wifi);

    Message decoded_wifi_message{};
    ASSERT_EQ(decode_message(sync_wifi, decoded_wifi_message), Status::Ok);
    const SetTime* decoded_wifi = std::get_if<SetTime>(&decoded_wifi_message.body);
    ASSERT_NE(decoded_wifi, nullptr);
    expect_same_set_time(*decoded_wifi, wifi);
}

TEST(SetTime, LeapDayAndInvalidCalendarDates)
{
    SetTime leap_day = unused_dst_set_time(TimeSource::SetManually);
    leap_day.year = 2024;
    leap_day.month = 2;
    leap_day.day = 29;
    expect_round_trip(leap_day);

    SetTime kept = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);

    auto body_for = [](const SetTime& set_time) {
        std::array<uint8_t, kSetTimeBodyBytes> body{};
        EXPECT_TRUE(set_time.encode(body));
        return body;
    };

    SetTime valid_non_leap = unused_dst_set_time(TimeSource::SetManually);
    valid_non_leap.year = 2025;
    valid_non_leap.month = 2;
    valid_non_leap.day = 28;
    auto non_leap_body = body_for(valid_non_leap);
    non_leap_body[4] = 29;
    EXPECT_EQ(kept.decode(non_leap_body), Status::InvalidField);
    expect_same_set_time(kept, toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond));

    SetTime april = unused_dst_set_time(TimeSource::SetManually);
    april.year = 2026;
    april.month = 4;
    april.day = 30;
    auto april_body = body_for(april);
    april_body[4] = 31;
    EXPECT_EQ(kept.decode(april_body), Status::InvalidField);

    SetTime year_2100 = unused_dst_set_time(TimeSource::SetManually);
    year_2100.year = 2100;
    year_2100.month = 2;
    year_2100.day = 28;
    auto year_2100_body = body_for(year_2100);
    year_2100_body[4] = 29;
    EXPECT_EQ(kept.decode(year_2100_body), Status::InvalidField);
}

TEST(SetTime, MalformedBodyLeavesPreviousValue)
{
    SetTime kept = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    EXPECT_EQ(kept.decode({}), Status::MalformedBody);
    expect_same_set_time(kept, toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond));

    std::array<uint8_t, 19> short_body{};
    EXPECT_EQ(kept.decode(short_body), Status::MalformedBody);
    expect_same_set_time(kept, toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond));

    std::array<uint8_t, 21> long_body{};
    EXPECT_EQ(kept.decode(long_body), Status::MalformedBody);
    expect_same_set_time(kept, toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond));
}

TEST(SetTime, InvalidFields)
{
    SetTime kept = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    std::array<uint8_t, kSetTimeBodyBytes> body{};
    ASSERT_TRUE(kept.encode(body));

    auto expect_invalid = [&](std::array<uint8_t, kSetTimeBodyBytes> mutated) {
        EXPECT_EQ(kept.decode(mutated), Status::InvalidField);
        expect_same_set_time(kept, toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond));
    };

    auto source_three = body;
    source_three[0] = 3;
    expect_invalid(source_three);

    auto year_zero = body;
    year_zero[1] = 0;
    year_zero[2] = 0;
    expect_invalid(year_zero);

    auto year_1969 = body;
    year_1969[1] = 0xB1;
    year_1969[2] = 0x07;
    expect_invalid(year_1969);

    auto month_zero = body;
    month_zero[3] = 0;
    expect_invalid(month_zero);

    auto month_thirteen = body;
    month_thirteen[3] = 13;
    expect_invalid(month_thirteen);

    auto day_zero = body;
    day_zero[4] = 0;
    expect_invalid(day_zero);

    auto hour_twenty_four = body;
    hour_twenty_four[5] = 24;
    expect_invalid(hour_twenty_four);

    auto minute_sixty = body;
    minute_sixty[6] = 60;
    expect_invalid(minute_sixty);

    auto second_sixty = body;
    second_sixty[7] = 60;
    expect_invalid(second_sixty);

    auto utc_too_low = body;
    utc_too_low[8] = 0x2F;
    utc_too_low[9] = 0xFD;
    expect_invalid(utc_too_low);

    auto utc_too_high = body;
    utc_too_high[8] = 0x49;
    utc_too_high[9] = 0x03;
    expect_invalid(utc_too_high);

    auto dst_too_low = body;
    dst_too_low[10] = 0x87;
    dst_too_low[11] = 0xFF;
    expect_invalid(dst_too_low);

    auto dst_too_high = body;
    dst_too_high[10] = 0x79;
    dst_too_high[11] = 0x00;
    expect_invalid(dst_too_high);

    SetTime unused = unused_dst_set_time(TimeSource::SetManually);
    std::array<uint8_t, kSetTimeBodyBytes> unused_body{};
    ASSERT_TRUE(unused.encode(unused_body));
    unused_body[12] = 3;
    EXPECT_EQ(kept.decode(unused_body), Status::InvalidField);

    auto week_zero = body;
    week_zero[13] = 0;
    expect_invalid(week_zero);

    auto week_six = body;
    week_six[13] = 6;
    expect_invalid(week_six);

    auto weekday_seven = body;
    weekday_seven[14] = 7;
    expect_invalid(weekday_seven);

    auto start_equals_end = body;
    start_equals_end[16] = start_equals_end[12];
    start_equals_end[17] = start_equals_end[13];
    start_equals_end[18] = start_equals_end[14];
    start_equals_end[19] = start_equals_end[15];
    expect_invalid(start_equals_end);
}

TEST(SetTime, EncodeRejectsOutOfRangeFields)
{
    SetTime source_three = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    source_three.time_source = static_cast<TimeSource>(3);
    expect_encode_writes_nothing(source_three);

    SetTime hour_twenty_four = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    hour_twenty_four.hour = 24;
    expect_encode_writes_nothing(hour_twenty_four);

    SetTime year_zero = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    year_zero.year = 0;
    expect_encode_writes_nothing(year_zero);

    SetTime year_1969 = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    year_1969.year = 1969;
    expect_encode_writes_nothing(year_1969);

    SetTime unused_with_window = unused_dst_set_time(TimeSource::SetManually);
    unused_with_window.dst_start_month = 3;
    expect_encode_writes_nothing(unused_with_window);
}

TEST(SetTime, EncodeUsesBodyMessageType)
{
    const SetTime set_time = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    const Message message{
        .header = {
            .message_type = MessageType::Rejected,
            .request_id = kExampleRequestId,
        },
        .body = set_time,
    };
    std::array<uint8_t, kMaxMessageBytes> buffer{};
    const std::size_t length = encode_message(message, buffer);
    ASSERT_EQ(length, kHeaderBytes + kSetTimeBodyBytes);
    EXPECT_EQ(buffer[kMessageTypeOffset], static_cast<uint8_t>(MessageType::SetTime));
}

TEST(SetTime, ShortBufferWritesNothing)
{
    const SetTime set_time = toronto_set_time(TimeSource::SetManually, kExampleHour, kExampleMinute, kExampleSecond);
    std::array<uint8_t, kMaxMessageBytes> full{};
    const std::size_t length = encode_message(make_message(kExampleRequestId, set_time), full);
    ASSERT_EQ(length, kHeaderBytes + kSetTimeBodyBytes);

    std::array<uint8_t, kMaxMessageBytes> storage{};
    storage.fill(kUnwrittenByte);
    EXPECT_EQ(encode_message(make_message(kExampleRequestId, set_time), std::span<uint8_t>(storage.data(), length - 1)),
              0u);
    expect_unwritten(storage);
}

TEST(SetTime, DecoderRejectsKeepHeaderAndClearBody)
{
    auto malformed = std::to_array<uint8_t>({
        0x01, 0x03, 0x00, 0x34, 0x12, 0x00, 0x00,
    });
    expect_body_rejected(malformed, Status::MalformedBody, MessageType::SetTime, kExampleRequestId);

    auto invalid_source = std::to_array<uint8_t>({
        0x01, 0x03, 0x00, 0x34, 0x12, 0x14, 0x00, 0x03, 0xEA, 0x07, 0x0C, 0x1E, 0x12, 0x2D,
        0x07, 0xD4, 0xFE, 0x3C, 0x00, 0x03, 0x02, 0x00, 0x02, 0x0B, 0x01, 0x00, 0x02,
    });
    expect_body_rejected(invalid_source, Status::InvalidField, MessageType::SetTime, kExampleRequestId);
}
