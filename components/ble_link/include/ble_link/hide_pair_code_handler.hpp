#pragma once

#include "ble_link/companion_message_reply_sender.hpp"
#include "ble_link/inbound_message_handler.hpp"

namespace ble_link {

class HidePairCodeHandler : public InboundMessageHandler {
public:
    explicit HidePairCodeHandler(CompanionMessageReplySender& reply_sender);

    [[nodiscard]] bool try_handle(const companion_protocol::Message& request) override;

private:
    CompanionMessageReplySender& reply_sender_;
};

}  // namespace ble_link
