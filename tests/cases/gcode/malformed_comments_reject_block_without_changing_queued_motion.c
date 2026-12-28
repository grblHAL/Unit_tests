#include "support/gcode_comment_host.h"

int main(void)
{
    prepare_gcode_comments();
    char first[] = "G1X1F100";
    CHECK(gc_execute_block(first) == Status_OK);
    plan_block_t *queued = plan_get_current_block();
    uint_fast16_t available = plan_get_block_buffer_available();
    const char *invalid[] = {"G20G91X2 (nested(comment))", "G20G91X2 )", "G20G91X2 (unclosed"};
    for(unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        char block[64];
        strcpy(block, invalid[i]);
        CHECK(gc_execute_block(block) == Status_GCodeBadComment);
        CHECK(!gc_state.modal.units_imperial && !gc_state.modal.distance_incremental);
        CHECK(gc_state.position[X_AXIS] == 1 && plan_get_current_block() == queued);
        CHECK(plan_get_block_buffer_available() == available);
        CHECK(!plain_comment_calls && !process_comment_calls && !message_output_calls);
    }
    char next[] = "G1X2";
    CHECK(gc_execute_block(next) == Status_OK && gc_state.position[X_AXIS] == 2);
    return EXIT_SUCCESS;
}
