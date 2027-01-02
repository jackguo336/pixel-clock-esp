#include "companion_protocol/set_time.hpp"

#include "byte_reader.hpp"
#include "byte_writer.hpp"

namespace companion_protocol {
namespace {

constexpr uint8_t kFebruary = 2;
constexpr uint8_t kDaysInFebruary = 28;
constexpr uint8_t kDaysInLeapFebruary = 29;
constexpr uint8_t kUnusedDstField = 0;

[[nodiscard]] bool is_leap_year(uint16_t year)
{
    const bool divisible_by_four = (year % 4) == 0;
    const bool divisible_by_hundred = (year % 100) == 0;
    const bool divisible_by_four_hundred = (year % 400) == 0;
    return divisible_by_four && (!divisible_by_hundred || divisible_by_four_hundred);
}

[[nodiscard]] uint8_t days_in_month(uint16_t year, uint8_t month)
{
    switch (month) {
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 10:
    case 12:
        return 31;
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    case kFebruary:
        return is_leap_year(year) ? kDaysInLeapFebruary : kDaysInFebruary;
    default:
        return 0;
    }
}

[[nodiscard]] bool is_known_time_source(TimeSource time_source)
{
    switch (time_source) {
    case TimeSource::SetManually:
    case TimeSource::SyncOverBluetooth:
    case TimeSource::SyncOverWifi:
        return true;
    }
    return false;
}

[[nodiscard]] bool utc_date_and_time_valid(const SetTime& set_time)
{
    if (set_time.year < kMinYear) {
        return false;
    }
    if (set_time.month < kMinMonth || set_time.month > kMaxMonth) {
        return false;
    }
    if (set_time.day < kMinDay || set_time.day > days_in_month(set_time.year, set_time.month)) {
        return false;
    }
    if (set_time.hour > kMaxHour || set_time.minute > kMaxMinute || set_time.second > kMaxSecond) {
        return false;
    }
    return true;
}

[[nodiscard]] bool offsets_valid(const SetTime& set_time)
{
    if (set_time.utc_offset_minutes < kMinUtcOffsetMinutes || set_time.utc_offset_minutes > kMaxUtcOffsetMinutes) {
        return false;
    }
    if (set_time.dst_offset_minutes < kMinDstOffsetMinutes || set_time.dst_offset_minutes > kMaxDstOffsetMinutes) {
        return false;
    }
    return true;
}

[[nodiscard]] bool dst_window_unused(const SetTime& set_time)
{
    return set_time.dst_start_month == kUnusedDstField && set_time.dst_start_week == kUnusedDstField
        && set_time.dst_start_weekday == kUnusedDstField && set_time.dst_start_hour == kUnusedDstField
        && set_time.dst_end_month == kUnusedDstField && set_time.dst_end_week == kUnusedDstField
        && set_time.dst_end_weekday == kUnusedDstField && set_time.dst_end_hour == kUnusedDstField;
}

[[nodiscard]] bool dst_window_field_valid(uint8_t month, uint8_t week, uint8_t weekday, uint8_t hour)
{
    if (month < kMinMonth || month > kMaxMonth) {
        return false;
    }
    if (week < kMinDstWeek || week > kMaxDstWeek) {
        return false;
    }
    if (weekday > kMaxWeekday) {
        return false;
    }
    if (hour > kMaxHour) {
        return false;
    }
    return true;
}

[[nodiscard]] bool dst_start_equals_end(const SetTime& set_time)
{
    return set_time.dst_start_month == set_time.dst_end_month && set_time.dst_start_week == set_time.dst_end_week
        && set_time.dst_start_weekday == set_time.dst_end_weekday && set_time.dst_start_hour == set_time.dst_end_hour;
}

[[nodiscard]] bool dst_rules_valid(const SetTime& set_time)
{
    if (set_time.dst_offset_minutes == 0) {
        return dst_window_unused(set_time);
    }
    if (!dst_window_field_valid(set_time.dst_start_month, set_time.dst_start_week, set_time.dst_start_weekday,
                                set_time.dst_start_hour)
        || !dst_window_field_valid(set_time.dst_end_month, set_time.dst_end_week, set_time.dst_end_weekday,
                                   set_time.dst_end_hour)) {
        return false;
    }
    return !dst_start_equals_end(set_time);
}

[[nodiscard]] bool set_time_fields_valid(const SetTime& set_time)
{
    return is_known_time_source(set_time.time_source) && utc_date_and_time_valid(set_time) && offsets_valid(set_time)
        && dst_rules_valid(set_time);
}

[[nodiscard]] bool read_i16(ByteReader& reader, int16_t& value)
{
    uint16_t bits = 0;
    if (!reader.read_u16(bits)) {
        return false;
    }
    value = static_cast<int16_t>(bits);
    return true;
}

}  // namespace

std::optional<std::size_t> SetTime::encoded_body_size() const
{
    if (!set_time_fields_valid(*this)) {
        return std::nullopt;
    }
    return kSetTimeBodyBytes;
}

bool SetTime::encode(std::span<uint8_t> out) const
{
    const std::optional<std::size_t> body_size = encoded_body_size();
    if (!body_size.has_value() || out.size() < *body_size) {
        return false;
    }

    ByteWriter writer(out);
    return writer.write_u8(static_cast<uint8_t>(time_source)) && writer.write_u16(year) && writer.write_u8(month)
        && writer.write_u8(day) && writer.write_u8(hour) && writer.write_u8(minute) && writer.write_u8(second)
        && writer.write_u16(static_cast<uint16_t>(utc_offset_minutes))
        && writer.write_u16(static_cast<uint16_t>(dst_offset_minutes)) && writer.write_u8(dst_start_month)
        && writer.write_u8(dst_start_week) && writer.write_u8(dst_start_weekday) && writer.write_u8(dst_start_hour)
        && writer.write_u8(dst_end_month) && writer.write_u8(dst_end_week) && writer.write_u8(dst_end_weekday)
        && writer.write_u8(dst_end_hour) && writer.written() == *body_size;
}

Status SetTime::decode(std::span<const uint8_t> bytes)
{
    if (bytes.size() != kSetTimeBodyBytes) {
        return Status::MalformedBody;
    }

    ByteReader reader(bytes);
    uint8_t time_source_byte = 0;
    SetTime decoded{};
    uint16_t year = 0;
    if (!reader.read_u8(time_source_byte) || !reader.read_u16(year) || !reader.read_u8(decoded.month)
        || !reader.read_u8(decoded.day) || !reader.read_u8(decoded.hour) || !reader.read_u8(decoded.minute)
        || !reader.read_u8(decoded.second) || !read_i16(reader, decoded.utc_offset_minutes)
        || !read_i16(reader, decoded.dst_offset_minutes) || !reader.read_u8(decoded.dst_start_month)
        || !reader.read_u8(decoded.dst_start_week) || !reader.read_u8(decoded.dst_start_weekday)
        || !reader.read_u8(decoded.dst_start_hour) || !reader.read_u8(decoded.dst_end_month)
        || !reader.read_u8(decoded.dst_end_week) || !reader.read_u8(decoded.dst_end_weekday)
        || !reader.read_u8(decoded.dst_end_hour) || !reader.empty()) {
        return Status::MalformedBody;
    }

    decoded.time_source = static_cast<TimeSource>(time_source_byte);
    decoded.year = year;
    if (!set_time_fields_valid(decoded)) {
        return Status::InvalidField;
    }

    *this = decoded;
    return Status::Ok;
}

}  // namespace companion_protocol
