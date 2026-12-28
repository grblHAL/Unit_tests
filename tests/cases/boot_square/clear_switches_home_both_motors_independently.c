#include "support/boot_square_homing_host.h"
int main(void)
{
    check_square_homing(false, "$H\n");
    return EXIT_SUCCESS;
}
