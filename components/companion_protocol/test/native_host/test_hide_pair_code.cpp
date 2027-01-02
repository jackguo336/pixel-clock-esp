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

using companion_protocol::HidePairCode;
using companion_protocol::Message;
using companion_protocol::MessageType;
using companion_protocol::Status;
using companion_protocol::decode_message;
using companion_protocol::encode_message;
using companion_protocol::kHeaderBytes;
using companion_protocol::kMaxMessageBytes;
using companion_protocol::kMessageTypeOffset;

constexpr uint16_t kExampleRequestId = 0x1234;

}  // namespace

TEST(HidePairCode, DocumentedExampleMatchesEncoder)
{
    const auto example = std::to_array<uint8_t>({
        0x01, 0x05, 0x00, 0x34, 0x12, 0x00, 0x00,
    });
    std::array<uint8_t, example.size()> encoded{};
    ASSERT_EQ(encode_message(make_message(kExampleRequestId, HidePairCode{}), encoded), example.size());
    expect_same_bytes(encoded, example);

    Message message{};
    ASSERT_EQ(decode_message(example, message), Status::Ok);
    EXPECT_EQ(message.header.request_id, kExampleRequestId);
    EXPECT_EQ(message.header.message_type, MessageType::HidePairCode);
    EXPECT_TRUE(std::holds_alternative<HidePairCode>(message.body));
}

TEST(HidePairCode, EncodeUsesBodyMessageType)
{
    const Message message{
        .header = {
            .message_type = MessageType::Rejected,
            .request_id = kExampleRequestId,
        },
        .body = HidePairCode{},
    };
    std::array<uint8_t, kMaxMessageBytes> buffer{};
    const std::size_t length = encode_message(message, buffer);
    ASSERT_EQ(length, kHeaderBytes);
    EXPECT_EQ(buffer[kMessageTypeOffset], static_cast<uint8_t>(MessageType::HidePairCode));
}

TEST(HidePairCode, ShortBufferWritesNothing)
{
    std::array<uint8_t, kMaxMessageBytes> full{};
    const std::size_t length = encode_message(make_message(kExampleRequestId, HidePairCode{}), full);
    ASSERT_EQ(length, kHeaderBytes);

    std::array<uint8_t, kMaxMessageBytes> storage{};
    storage.fill(kUnwrittenByte);
    EXPECT_EQ(
        encode_message(make_message(kExampleRequestId, HidePairCode{}), std::span<uint8_t>(storage.data(), length - 1)),
        0u);
    expect_unwritten(storage);
}

TEST(HidePairCode, RejectsNonEmptyBody)
{
    EXPECT_EQ(HidePairCode{}.decode({}), Status::Ok);
    EXPECT_EQ(HidePairCode{}.decode(std::array<uint8_t, 1>{0xFF}), Status::MalformedBody);

    const auto message_bytes = std::to_array<uint8_t>({
        0x01, 0x05, 0x00, 0x34, 0x12, 0x01, 0x00, 0xFF,
    });
    expect_body_rejected(message_bytes, Status::MalformedBody, MessageType::HidePairCode, kExampleRequestId);
}
