#include <cstdint>
#include <utility>
#include <vector>

#include "ble_link/display_pair_code_handler.hpp"
#include "companion_protocol/message_decoder.hpp"
#include "fake_message_transport.hpp"
#include "gtest/gtest.h"

namespace {

constexpr uint16_t kExampleRequestId = 0x1234;

const std::vector<uint8_t> kDisplayPairCodeExample{
    0x01, 0x04, 0x00, 0x34, 0x12, 0x04, 0x00, 0x30, 0x34, 0x32, 0x37,
};

const std::vector<uint8_t> kAckOkExample{0x01, 0x80, 0x00, 0x34, 0x12, 0x01, 0x00, 0x00};

template <typename Body>
companion_protocol::Message request_with(Body body, uint16_t request_id)
{
    companion_protocol::Message request{};
    request.header.request_id = request_id;
    request.body = std::move(body);
    return request;
}

}  // namespace

TEST(DisplayPairCodeHandler, Digits0427AckOk)
{
    FakeMessageTransport transport;
    ble_link::CompanionMessageReplySender reply_sender(transport);
    ble_link::DisplayPairCodeHandler handler(reply_sender);

    companion_protocol::Message request{};
    ASSERT_EQ(companion_protocol::decode_message(kDisplayPairCodeExample, request), companion_protocol::Status::Ok);
    EXPECT_TRUE(handler.try_handle(request));
    EXPECT_EQ(transport.send_count, 1);
    EXPECT_EQ(transport.sent, kAckOkExample);
}

TEST(DisplayPairCodeHandler, IgnoresOtherBodies)
{
    FakeMessageTransport transport;
    ble_link::CompanionMessageReplySender reply_sender(transport);
    ble_link::DisplayPairCodeHandler handler(reply_sender);

    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::GetDeviceInfo{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::SetWifiCredentials{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::SetTime{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::HidePairCode{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::Ack{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::DeviceInfo{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::Rejected{}, kExampleRequestId)));
    EXPECT_EQ(transport.send_count, 0);
}
