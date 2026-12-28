#include "support/square_host.h"
#include "check.h"

int main(void)
{
    prepare_square();
    uint8_t paired = Y_AXIS_BIT | (1u << 3);
    CHECK(kinematics.homing_cycle_validate((axes_signals_t){.bits = Y_AXIS_BIT}).mask == paired);
    CHECK(kinematics.homing_cycle_validate((axes_signals_t){.bits = 1u << 3}).mask == paired);
    CHECK(kinematics.homing_cycle_validate((axes_signals_t){.bits = paired}).mask == paired);
    CHECK(kinematics.homing_cycle_validate((axes_signals_t){.bits = X_AXIS_BIT}).mask == X_AXIS_BIT);
    return EXIT_SUCCESS;
}
