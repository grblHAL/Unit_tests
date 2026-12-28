#include "support/passthru_host.h"
#include "state_machine.h"
#include "report.h"
static unsigned driver_entries;
static bool usb_connected(void) { return true; }
void stream_passthru_enter(void) { driver_entries++; }
int main(void)
{
    prepare_passthru();
    hal.stream.is_connected = usb_connected;
    report_init_fns();
    report_init();
    stream_passthru_init(1, 115200, false);
    state_set(STATE_IDLE);
    char command[] = "$PTRGH=1";
    CHECK(system_execute_line(command, hal.stream.write) == Status_OK);
    CHECK(driver_entries == 1 && !hal.stream.state.passthru);
    CHECK(engine_ticks == 100);
    return EXIT_SUCCESS;
}
