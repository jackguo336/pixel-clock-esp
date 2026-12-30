#pragma once

#include <variant>

#include "companion_protocol/ack.hpp"
#include "companion_protocol/device_info.hpp"
#include "companion_protocol/display_pair_code.hpp"
#include "companion_protocol/get_device_info.hpp"
#include "companion_protocol/hide_pair_code.hpp"
#include "companion_protocol/message_header.hpp"
#include "companion_protocol/rejected.hpp"
#include "companion_protocol/set_time.hpp"
#include "companion_protocol/set_wifi_credentials.hpp"

namespace companion_protocol {

using MessageBody = std::variant<std::monostate, GetDeviceInfo, SetWifiCredentials, SetTime, DisplayPairCode,
                                 HidePairCode, Ack, DeviceInfo, Rejected>;

struct Message {
    MessageHeader header{};
    MessageBody body{};
};

}  // namespace companion_protocol
