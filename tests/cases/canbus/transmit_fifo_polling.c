#include "support/can_host.h"
#include "check.h"

int main(void)
{
    prepare_can();
    canbus_message_t first = {.id = 0x123, .len = 1, .data = {42}};
    canbus_message_t second = {.id = 0x456, .len = 1, .data = {99}};
    CHECK(canbus_queue_tx(first, false));
    CHECK(canbus_queue_tx(second, true));
    poll_can();
    CHECK(tx_calls == 2 && tx_sent == 2);
    CHECK(tx_frames[0].id == first.id && tx_frames[0].data[0] == 42 && !tx_extended_frames[0]);
    CHECK(tx_frames[1].id == second.id && tx_frames[1].data[0] == 99 && tx_extended_frames[1]);
    poll_can();
    CHECK(tx_calls == 2);
    return EXIT_SUCCESS;
}
