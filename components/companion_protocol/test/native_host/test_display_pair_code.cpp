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

using companion_protocol::DisplayPairCode;
using companion_protocol::Message;
using companion_protocol::MessageType;
using companion_protocol::Status;
using companion_protocol::decode_message;
using companion_protocol::encode_message;
using companion_protocol::kHeaderBytes;
using companion_protocol::kMaxMessageBytes;
using companion_protocol::kMessageTypeOffset;
using companion_protocol::kPairCodeDigitCount;

constexpr uint16_t kExampleRequestId = 0x1234;

[[nodiscard]] DisplayPairCode pair_code_from(const char* digits)
{
    DisplayPairCode pair_code{};
    pair_code.digits = {
        static_cast<uint8_t>(digits[0]),
        static_cast<uint8_t>(digits[1]),
        static_cast<uint8_t>(digits[2]),
        static_cast<uint8_t>(digits[3]),
    };
    return pair_code;
}

void expect_round_trip(const DisplayPairCode& original)
{
    std::array<uint8_t, kMaxMessageBytes> buffer{};
    const std::size_t length = encode_message(make_message(kExampleRequestId, original), buffer);
    ASSERT_EQ(length, companion_protocol::kHeaderBytes + kPairCodeDigitCount);

    Message message{};
    ASSERT_EQ(decode_message(std::span<const uint8_t>(buffer.data(), length), message), Status::Ok);
    EXPECT_EQ(message.header.message_type, MessageType::DisplayPairCode);
    const DisplayPairCode* decoded = std::get_if<DisplayPairCode>(&message.body);
    ASSERT_NE(decoded, nullptr);
    expect_same_bytes(decoded->digits, original.digits);
}

}  // namespace

TEST(DisplayPairCode, RoundTripKeepsLeadingZeros)
{
    expect_round_trip(pair_code_from("0000"));
    expect_round_trip(pair_code_from("0427"));
    expect_round_trip(pair_code_from("9999"));
}

TEST(DisplayPairCode, DocumentedExampleMatchesEncoder)
{
    const auto example = std::to_array<uint8_t>({
        0x01, 0x04, 0x00, 0x34, 0x12, 0x04, 0x00, 0x30, 0x34, 0x32, 0x37,
    });
    const DisplayPairCode pair_code = pair_code_from("0427");
    std::array<uint8_t, example.size()> encoded{};
    ASSERT_EQ(encode_message(make_message(kExampleRequestId, pair_code), encoded), example.size());
    expect_same_bytes(encoded, example);

    Message message{};
    ASSERT_EQ(decode_message(example, message), Status::Ok);
    EXPECT_EQ(message.header.message_type, MessageType::DisplayPairCode);
    const DisplayPairCode* decoded = std::get_if<DisplayPairCode>(&message.body);
    ASSERT_NE(decoded, nullptr);
    expect_same_bytes(decoded->digits, pair_code.digits);
}

TEST(DisplayPairCode, MalformedBody)
{
    DisplayPairCode pair_code = pair_code_from("0427");
    EXPECT_EQ(pair_code.decode({}), Status::MalformedBody);
    EXPECT_EQ(pair_code.decode(std::array<uint8_t, 3>{'0', '4', '2'}), Status::MalformedBody);
    EXPECT_EQ(pair_code.decode(std::array<uint8_t, 5>{'0', '4', '2', '7', '0'}), Status::MalformedBody);
    expect_same_bytes(pair_code.digits, pair_code_from("0427").digits);

    const auto empty_body = std::to_array<uint8_t>({
        0x01, 0x04, 0x00, 0x34, 0x12, 0x00, 0x00,
    });
    expect_body_rejected(empty_body, Status::MalformedBody, MessageType::DisplayPairCode, kExampleRequestId);
}

TEST(DisplayPairCode, InvalidDigits)
{
    DisplayPairCode pair_code = pair_code_from("0427");
    EXPECT_EQ(pair_code.decode(std::array<uint8_t, 4>{'/', '4', '2', '7'}), Status::InvalidField);
    EXPECT_EQ(pair_code.decode(std::array<uint8_t, 4>{'0', ':', '2', '7'}), Status::InvalidField);
    EXPECT_EQ(pair_code.decode(std::array<uint8_t, 4>{'0', '4', '2', 0x00}), Status::InvalidField);
    expect_same_bytes(pair_code.digits, pair_code_from("0427").digits);

    const auto slash = std::to_array<uint8_t>({
        0x01, 0x04, 0x00, 0x34, 0x12, 0x04, 0x00, 0x2F, 0x34, 0x32, 0x37,
    });
    expect_body_rejected(slash, Status::InvalidField, MessageType::DisplayPairCode, kExampleRequestId);
}

TEST(DisplayPairCode, EncodeUsesBodyMessageType)
{
    const DisplayPairCode pair_code = pair_code_from("0427");
    const Message message{
        .header = {
            .message_type = MessageType::Rejected,
            .request_id = kExampleRequestId,
        },
        .body = pair_code,
    };
    std::array<uint8_t, kMaxMessageBytes> buffer{};
    const std::size_t length = encode_message(message, buffer);
    ASSERT_EQ(length, kHeaderBytes + kPairCodeDigitCount);
    EXPECT_EQ(buffer[kMessageTypeOffset], static_cast<uint8_t>(MessageType::DisplayPairCode));
}

TEST(DisplayPairCode, ShortBufferWritesNothing)
{
    const DisplayPairCode pair_code = pair_code_from("0427");
    std::array<uint8_t, kMaxMessageBytes> full{};
    const std::size_t length = encode_message(make_message(kExampleRequestId, pair_code), full);
    ASSERT_EQ(length, kHeaderBytes + kPairCodeDigitCount);

    std::array<uint8_t, kMaxMessageBytes> storage{};
    storage.fill(kUnwrittenByte);
    EXPECT_EQ(encode_message(make_message(kExampleRequestId, pair_code), std::span<uint8_t>(storage.data(), length - 1)),
              0u);
    expect_unwritten(storage);
}

TEST(DisplayPairCode, EncodeRejectsNonDigit)
{
    DisplayPairCode pair_code = pair_code_from("0427");
    pair_code.digits[0] = '/';
    std::array<uint8_t, kMaxMessageBytes> buffer{};
    buffer.fill(kUnwrittenByte);
    EXPECT_EQ(encode_message(make_message(kExampleRequestId, pair_code), buffer), 0u);
    expect_unwritten(buffer);
}
