#include "ble_link/display_pair_code_handler.hpp"

#include <variant>

#include "companion_protocol/ack.hpp"
#include "companion_protocol/display_pair_code.hpp"

namespace ble_link {

DisplayPairCodeHandler::DisplayPairCodeHandler(CompanionMessageReplySender& reply_sender)
    : reply_sender_(reply_sender)
{
}

bool DisplayPairCodeHandler::try_handle(const companion_protocol::Message& request)
{
    if (std::get_if<companion_protocol::DisplayPairCode>(&request.body) == nullptr) {
        return false;
    }

    reply_sender_.send_reply(
        request.header.request_id,
        companion_protocol::MessageBody{companion_protocol::Ack{.status = companion_protocol::Status::Ok}});
    return true;
}

}  // namespace ble_link
