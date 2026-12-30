#include <cstdint>
#include <utility>
#include <vector>

#include "ble_link/set_time_handler.hpp"
#include "companion_protocol/message_decoder.hpp"
#include "fake_message_transport.hpp"
#include "gtest/gtest.h"

namespace {

constexpr uint16_t kExampleRequestId = 0x1234;

const std::vector<uint8_t> kSetTimeManualExample{
    0x01, 0x03, 0x00, 0x34, 0x12, 0x14, 0x00, 0x00, 0xEA, 0x07, 0x0C, 0x1E, 0x12, 0x2D,
    0x07, 0xD4, 0xFE, 0x3C, 0x00, 0x03, 0x02, 0x00, 0x02, 0x0B, 0x01, 0x00, 0x02,
};

const std::vector<uint8_t> kSetTimeBluetoothExample{
    0x01, 0x03, 0x00, 0x34, 0x12, 0x14, 0x00, 0x01, 0xEA, 0x07, 0x0C, 0x1E, 0x12, 0x2D,
    0x07, 0xD4, 0xFE, 0x3C, 0x00, 0x03, 0x02, 0x00, 0x02, 0x0B, 0x01, 0x00, 0x02,
};

const std::vector<uint8_t> kSetTimeWifiExample{
    0x01, 0x03, 0x00, 0x34, 0x12, 0x14, 0x00, 0x02, 0xEA, 0x07, 0x0C, 0x1E, 0x00, 0x00,
    0x00, 0xD4, 0xFE, 0x3C, 0x00, 0x03, 0x02, 0x00, 0x02, 0x0B, 0x01, 0x00, 0x02,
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

void expect_acks_ok(const std::vector<uint8_t>& example)
{
    FakeMessageTransport transport;
    ble_link::CompanionMessageReplySender reply_sender(transport);
    ble_link::SetTimeHandler handler(reply_sender);

    companion_protocol::Message request{};
    ASSERT_EQ(companion_protocol::decode_message(example, request), companion_protocol::Status::Ok);
    EXPECT_TRUE(handler.try_handle(request));
    EXPECT_EQ(transport.send_count, 1);
    EXPECT_EQ(transport.sent, kAckOkExample);
}

}  // namespace

TEST(SetTimeHandler, SetManuallyAcksOk)
{
    expect_acks_ok(kSetTimeManualExample);
}

TEST(SetTimeHandler, SyncOverBluetoothAcksOk)
{
    expect_acks_ok(kSetTimeBluetoothExample);
}

TEST(SetTimeHandler, SyncOverWifiAcksOk)
{
    expect_acks_ok(kSetTimeWifiExample);
}

TEST(SetTimeHandler, IgnoresOtherBodies)
{
    FakeMessageTransport transport;
    ble_link::CompanionMessageReplySender reply_sender(transport);
    ble_link::SetTimeHandler handler(reply_sender);

    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::GetDeviceInfo{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::SetWifiCredentials{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::DisplayPairCode{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::HidePairCode{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::Ack{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::DeviceInfo{}, kExampleRequestId)));
    EXPECT_FALSE(handler.try_handle(request_with(companion_protocol::Rejected{}, kExampleRequestId)));
    EXPECT_EQ(transport.send_count, 0);
}
