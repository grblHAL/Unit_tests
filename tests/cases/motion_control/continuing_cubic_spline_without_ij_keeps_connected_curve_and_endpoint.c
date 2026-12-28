#include "support/spline_program_host.h"
int main(void)
{
    prepare_spline_program(1206);
    queue_motion_program("G5X10Y10I0J10P-10Q0F100");
    queue_motion_program("G5X20Y20P-5Q-2");
    /* Previous P/Q set the join tangent; at t=1/4: x=15.078125,y=11.28125 mm. */
    finish_spline_program(1600, 1600, 903);
    return EXIT_SUCCESS;
}
