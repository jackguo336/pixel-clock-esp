#include <array>
#include <cstdint>
#include <variant>

#include "companion_protocol/message_decoder.hpp"
#include "companion_protocol/message_encoder.hpp"
#include "gtest/gtest.h"
#include "utils.hpp"

using companion_protocol_test::expect_body_rejected;
using companion_protocol_test::expect_same_bytes;
using companion_protocol_test::make_message;

namespace {

using companion_protocol::HidePairCode;
using companion_protocol::Message;
using companion_protocol::MessageType;
using companion_protocol::Status;
using companion_protocol::decode_message;
using companion_protocol::encode_message;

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
    EXPECT_TRUE(std::holds_alternative<HidePairCode>(message.body));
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
