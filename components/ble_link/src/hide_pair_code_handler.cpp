#include "ble_link/hide_pair_code_handler.hpp"

#include <variant>

#include "companion_protocol/ack.hpp"
#include "companion_protocol/hide_pair_code.hpp"

namespace ble_link {

HidePairCodeHandler::HidePairCodeHandler(CompanionMessageReplySender& reply_sender)
    : reply_sender_(reply_sender)
{
}

bool HidePairCodeHandler::try_handle(const companion_protocol::Message& request)
{
    if (std::get_if<companion_protocol::HidePairCode>(&request.body) == nullptr) {
        return false;
    }

    reply_sender_.send_reply(
        request.header.request_id,
        companion_protocol::MessageBody{companion_protocol::Ack{.status = companion_protocol::Status::Ok}});
    return true;
}

}  // namespace ble_link
