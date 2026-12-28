#include "flex_host.h"

int main(void)
{
    flex_start();
    unsigned before = sends;
    flex_exception = 15;
    bank.digital_out(0, true);
    bank.digital_out(1, true);
    bank.digital_out(0, false);
    CHECK(sends == before);
    flex_exception = 0;
    flex_run();
    CHECK(sends == before + 1 && last_size == 4 && last_packet[2] == 0x40);
    flex_run();
    CHECK(sends == before + 1);
    bank.digital_out(1, false);
    CHECK(sends == before + 2 && last_packet[2] == 0);
    return 0;
}
