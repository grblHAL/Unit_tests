#include "support/can_host.h"

int main(void)
{
    prepare_can();
    canbus_message_t request = {.id = 0x12345, .remote = true, .len = 2};
    canbus_message_t data = {.id = 0x123, .len = 2, .data = {42, 99}};
    CHECK(canbus_queue_tx(request, true) && canbus_queue_tx(data, false));
    tx_ready = false;
    poll_can();
    CHECK(tx_calls == 1 && tx_sent == 0 && tx_frame.remote);
    tx_ready = true;
    poll_can();
    CHECK(tx_calls == 3 && tx_sent == 2);
    CHECK(tx_frames[0].remote && tx_frames[0].id == request.id && tx_frames[0].len == 2 && tx_extended_frames[0]);
    CHECK(!tx_frames[1].remote && tx_frames[1].id == data.id && !tx_extended_frames[1]);
    CHECK(tx_frames[1].len == 2 && tx_frames[1].data[0] == 42 && tx_frames[1].data[1] == 99);
    poll_can();
    CHECK(tx_calls == 3);
    return EXIT_SUCCESS;
}
