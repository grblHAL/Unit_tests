#include "support/can_host.h"

int main(void)
{
    prepare_can();
    for(unsigned batch = 0; batch < 5; batch++) {
        for(unsigned slot = 0; slot < 7; slot++) {
            unsigned id = batch * 7 + slot;
            canbus_message_t frame = {.id = 0x100 + id, .len = 1, .data = {(uint8_t)id}};
            CHECK(canbus_queue_tx(frame, (id % 2) != 0));
        }
        poll_can();
        CHECK(tx_sent == (batch + 1) * 7);
        for(unsigned slot = 0; slot < 7; slot++) {
            unsigned id = batch * 7 + slot;
            CHECK(tx_frames[id].id == 0x100 + id);
            CHECK(tx_frames[id].len == 1 && tx_frames[id].data[0] == id);
            CHECK(tx_extended_frames[id] == ((id % 2) != 0));
        }
    }
    poll_can();
    CHECK(tx_calls == 35);
    return EXIT_SUCCESS;
}
