#include "companion_protocol/display_pair_code.hpp"

#include "byte_reader.hpp"
#include "byte_writer.hpp"

namespace companion_protocol {
namespace {

[[nodiscard]] bool digits_are_ascii(const std::array<uint8_t, kPairCodeDigitCount>& digits)
{
    for (const uint8_t digit : digits) {
        if (digit < kAsciiZero || digit > kAsciiNine) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::optional<std::size_t> DisplayPairCode::encoded_body_size() const
{
    if (!digits_are_ascii(digits)) {
        return std::nullopt;
    }
    return kPairCodeDigitCount;
}

bool DisplayPairCode::encode(std::span<uint8_t> out) const
{
    const std::optional<std::size_t> body_size = encoded_body_size();
    if (!body_size.has_value() || out.size() < *body_size) {
        return false;
    }

    ByteWriter writer(out);
    return writer.write_bytes(digits) && writer.written() == *body_size;
}

Status DisplayPairCode::decode(std::span<const uint8_t> bytes)
{
    if (bytes.size() != kPairCodeDigitCount) {
        return Status::MalformedBody;
    }

    ByteReader reader(bytes);
    DisplayPairCode decoded{};
    if (!reader.read_bytes(decoded.digits) || !reader.empty()) {
        return Status::MalformedBody;
    }
    if (!digits_are_ascii(decoded.digits)) {
        return Status::InvalidField;
    }

    *this = decoded;
    return Status::Ok;
}

}  // namespace companion_protocol
