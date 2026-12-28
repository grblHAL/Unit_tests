#include "support/boot_square_homing_host.h"
int main(void)
{
    check_square_homing(true, "$H\n");
    return EXIT_SUCCESS;
}
